#include "api.h"
#include "config.h"
#include "settings.h"

#include <Arduino.h>
#include <HTTPClient.h>
#include <WiFi.h>
#include <ArduinoJson.h>
#include <esp_heap_caps.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/task.h>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <functional>
#include <utility>

namespace {

struct PsramAllocator {
  void *allocate(size_t size) {
    return heap_caps_malloc(size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  }
  void deallocate(void *ptr) { free(ptr); }
  void *reallocate(void *ptr, size_t new_size) {
    return heap_caps_realloc(ptr, new_size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  }
};

struct LocationRec {
  int id = 0;
  std::string name;
  std::string path;
  int parent_id = 0;
  int max_spools = 0;
};

struct SpoolRec {
  int id = 0;
  int location_id = 0;
  uint32_t rgb = 0x808080;
  std::string material;
  std::string color_name;
  std::string brand;
};

SemaphoreHandle_t s_mutex = nullptr;
std::vector<ShelfPage> s_shelves;
bool s_loaded = false;
bool s_ok = false;
std::string s_error;
uint32_t s_generation = 0;

static bool swatchesEqual(const std::vector<ShelfSwatch> &a, const std::vector<ShelfSwatch> &b) {
  if (a.size() != b.size()) return false;
  for (size_t i = 0; i < a.size(); i++) {
    if (a[i].spool_id != b[i].spool_id || a[i].rgb != b[i].rgb ||
        a[i].material != b[i].material || a[i].color_name != b[i].color_name ||
        a[i].brand != b[i].brand)
      return false;
  }
  return true;
}

static bool shelvesEqual(const std::vector<ShelfPage> &a, const std::vector<ShelfPage> &b) {
  if (a.size() != b.size()) return false;
  for (size_t i = 0; i < a.size(); i++) {
    const ShelfPage &x = a[i];
    const ShelfPage &y = b[i];
    if (x.location_id != y.location_id || x.name != y.name || x.path != y.path ||
        x.slots.size() != y.slots.size())
      return false;
    for (size_t j = 0; j < x.slots.size(); j++) {
      const ShelfSlot &sx = x.slots[j];
      const ShelfSlot &sy = y.slots[j];
      if (sx.location_id != sy.location_id || sx.name != sy.name || sx.path != sy.path ||
          sx.max_spools != sy.max_spools || !swatchesEqual(sx.swatches, sy.swatches))
        return false;
    }
  }
  return true;
}

static int naturalCompare(const std::string &a, const std::string &b) {
  size_t i = 0, j = 0;
  while (i < a.size() && j < b.size()) {
    const unsigned char ca = static_cast<unsigned char>(a[i]);
    const unsigned char cb = static_cast<unsigned char>(b[j]);
    if (std::isdigit(ca) && std::isdigit(cb)) {
      size_t ia = i, jb = j;
      while (ia < a.size() && std::isdigit(static_cast<unsigned char>(a[ia]))) ia++;
      while (jb < b.size() && std::isdigit(static_cast<unsigned char>(b[jb]))) jb++;
      size_t za = i, zb = j;
      while (za + 1 < ia && a[za] == '0') za++;
      while (zb + 1 < jb && b[zb] == '0') zb++;
      const size_t la = ia - za, lb = jb - zb;
      if (la != lb) return la < lb ? -1 : 1;
      const int cmp = a.compare(za, la, b, zb, lb);
      if (cmp != 0) return cmp < 0 ? -1 : 1;
      i = ia;
      j = jb;
      continue;
    }
    const int la = std::tolower(ca);
    const int lb = std::tolower(cb);
    if (la != lb) return la < lb ? -1 : 1;
    i++;
    j++;
  }
  if (i == a.size() && j == b.size()) return 0;
  return i == a.size() ? -1 : 1;
}

static uint32_t parseHexColor(const std::string &raw) {
  size_t start = 0;
  if (!raw.empty() && raw[0] == '#') start = 1;
  if (raw.size() < start + 6) return 0x808080;
  uint32_t value = 0;
  for (size_t i = 0; i < 6; i++) {
    const char c = raw[start + i];
    int v;
    if (c >= '0' && c <= '9')
      v = c - '0';
    else if (c >= 'a' && c <= 'f')
      v = c - 'a' + 10;
    else if (c >= 'A' && c <= 'F')
      v = c - 'A' + 10;
    else
      return 0x808080;
    value = (value << 4) | static_cast<uint32_t>(v);
  }
  return value;
}

static bool httpGet(const std::string &path, std::string &out, std::string &error) {
  const ShelfSettings cfg = settingsGet();
  std::string base = cfg.bambuddy_url;
  while (!base.empty() && base.back() == '/') base.pop_back();
  HTTPClient http;
  const String url = String((base + path).c_str());
  http.setTimeout(8000);
  http.setReuse(false);
  if (!http.begin(url)) {
    error = "HTTP begin failed";
    return false;
  }
  http.addHeader("Accept", "application/json");
  if (!cfg.bambuddy_api_key.empty()) {
    http.addHeader("X-API-Key", String(cfg.bambuddy_api_key.c_str()));
  }
  const int code = http.GET();
  if (code != HTTP_CODE_OK) {
    error = "HTTP " + std::to_string(code) + " " + path;
    http.end();
    return false;
  }
  const String body = http.getString();
  out.assign(body.c_str(), body.length());
  http.end();
  return true;
}

static void setError(const std::string &error) {
  if (s_mutex != nullptr) xSemaphoreTake(s_mutex, portMAX_DELAY);
  const bool changed = s_ok || s_error != error || !s_loaded;
  s_ok = false;
  s_error = error;
  if (changed) s_generation++;
  if (s_mutex != nullptr) xSemaphoreGive(s_mutex);
  Serial.printf("[api] fetch failed: %s\n", error.c_str());
}

static bool parseLocations(const std::string &body, std::vector<LocationRec> &out, std::string &error) {
  ArduinoJson::BasicJsonDocument<PsramAllocator> doc(32768);
  const DeserializationError jerr = deserializeJson(doc, body.c_str());
  if (jerr || !doc.is<JsonArray>()) {
    error = jerr ? std::string("locations JSON: ") + jerr.c_str() : "locations: not an array";
    return false;
  }
  for (JsonObject obj : doc.as<JsonArray>()) {
    LocationRec loc;
    loc.id = obj["id"] | 0;
    if (loc.id <= 0) continue;
    loc.name = obj["name"] | "";
    loc.path = obj["path"] | "";
    if (loc.path.empty()) loc.path = loc.name;
    loc.parent_id = obj["parent_id"] | 0;
    loc.max_spools = obj["max_spools"] | 0;
    out.push_back(std::move(loc));
  }
  return true;
}

static bool parseSpools(const std::string &body, std::vector<SpoolRec> &out, std::string &error) {
  ArduinoJson::BasicJsonDocument<PsramAllocator> doc(98304);
  const DeserializationError jerr = deserializeJson(doc, body.c_str());
  if (jerr || !doc.is<JsonArray>()) {
    error = jerr ? std::string("spools JSON: ") + jerr.c_str() : "spools: not an array";
    return false;
  }
  for (JsonObject obj : doc.as<JsonArray>()) {
    SpoolRec sp;
    sp.id = obj["id"] | 0;
    sp.location_id = obj["location_id"] | 0;
    if (sp.id <= 0 || sp.location_id <= 0) continue;
    std::string color;
    if (obj["rgba"].is<const char *>()) color = obj["rgba"].as<const char *>();
    if (color.empty() && obj["color_hex"].is<const char *>())
      color = obj["color_hex"].as<const char *>();
    sp.rgb = parseHexColor(color);
    sp.material = obj["material"] | "";
    sp.color_name = obj["color_name"] | "";
    sp.brand = obj["brand"] | "";
    out.push_back(std::move(sp));
  }
  return true;
}

static void buildShelves(const std::vector<LocationRec> &locations,
                         const std::vector<SpoolRec> &spools,
                         std::vector<ShelfPage> &out) {
  auto findLocation = [&](int id) -> const LocationRec * {
    for (const auto &loc : locations) {
      if (loc.id == id) return &loc;
    }
    return nullptr;
  };
  auto hasChildren = [&](int id) {
    for (const auto &loc : locations) {
      if (loc.parent_id == id) return true;
    }
    return false;
  };
  auto hasSpools = [&](int id) {
    for (const auto &sp : spools) {
      if (sp.location_id == id) return true;
    }
    return false;
  };

  std::vector<ShelfPage> shelves;
  for (const auto &root : locations) {
    if (root.parent_id > 0 && findLocation(root.parent_id) != nullptr) continue;
    ShelfPage shelf;
    shelf.location_id = root.id;
    shelf.name = root.name;
    shelf.path = root.path;

    std::vector<int> slot_ids;
    std::function<void(int)> walk = [&](int id) {
      const bool leaf = !hasChildren(id);
      const bool direct_spools = hasSpools(id);
      if (leaf || direct_spools) slot_ids.push_back(id);
      for (const auto &loc : locations) {
        if (loc.parent_id == id) walk(loc.id);
      }
    };
    walk(root.id);

    std::vector<ShelfSlot> slots;
    for (int id : slot_ids) {
      const LocationRec *loc = findLocation(id);
      if (loc == nullptr) continue;
      ShelfSlot slot;
      slot.location_id = loc->id;
      slot.name = loc->name;
      slot.path = loc->path;
      slot.max_spools = loc->max_spools;
      for (const auto &sp : spools) {
        if (sp.location_id != loc->id) continue;
        ShelfSwatch sw;
        sw.spool_id = sp.id;
        sw.rgb = sp.rgb;
        sw.material = sp.material;
        sw.color_name = sp.color_name;
        sw.brand = sp.brand;
        slot.swatches.push_back(std::move(sw));
      }
      slots.push_back(std::move(slot));
    }
    std::sort(slots.begin(), slots.end(), [](const ShelfSlot &a, const ShelfSlot &b) {
      return naturalCompare(a.path, b.path) < 0;
    });
    shelf.slots = std::move(slots);
    shelves.push_back(std::move(shelf));
  }
  std::sort(shelves.begin(), shelves.end(), [](const ShelfPage &a, const ShelfPage &b) {
    return naturalCompare(a.path, b.path) < 0;
  });
  out = std::move(shelves);
}

static bool refresh() {
  std::string loc_body, spool_body, error;
  if (!httpGet("/api/v1/inventory/locations", loc_body, error)) {
    setError(error);
    return false;
  }
  if (!httpGet("/api/v1/inventory/spools", spool_body, error)) {
    setError(error);
    return false;
  }
  std::vector<LocationRec> locations;
  std::vector<SpoolRec> spools;
  if (!parseLocations(loc_body, locations, error)) {
    setError(error);
    return false;
  }
  if (!parseSpools(spool_body, spools, error)) {
    setError(error);
    return false;
  }
  std::vector<ShelfPage> shelves;
  buildShelves(locations, spools, shelves);

  size_t shelf_count = shelves.size();
  size_t slot_count = 0;
  for (const auto &sh : shelves) slot_count += sh.slots.size();

  if (s_mutex != nullptr) xSemaphoreTake(s_mutex, portMAX_DELAY);
  const bool changed = !s_loaded || !s_ok || !shelvesEqual(s_shelves, shelves);
  if (changed) {
    s_shelves = std::move(shelves);
    s_generation++;
  }
  s_loaded = true;
  s_ok = true;
  s_error.clear();
  if (s_mutex != nullptr) xSemaphoreGive(s_mutex);

  if (changed) {
    Serial.printf("[api] loaded %u shelf/shelves, %u storage location(s)\n",
                  (unsigned) shelf_count, (unsigned) slot_count);
  }
  return true;
}

static void shelfTask(void *param) {
  (void) param;
  for (;;) {
    bool ok = false;
    if (WiFi.status() == WL_CONNECTED) {
      ok = refresh();
    }
    vTaskDelay(pdMS_TO_TICKS(ok ? SHELF_REFRESH_INTERVAL_MS : SHELF_RETRY_INTERVAL_MS));
  }
}

}  // namespace

void shelfApiBegin() {
  if (s_mutex == nullptr) s_mutex = xSemaphoreCreateMutex();
  const BaseType_t ok = xTaskCreatePinnedToCore(shelfTask, "shelf_fetch", 12288, nullptr, 1, nullptr, 0);
  if (ok != pdPASS) Serial.println("[api] could not start shelf fetch task");
}

ShelfState shelfApiSnapshot() {
  ShelfState state;
  if (s_mutex != nullptr) xSemaphoreTake(s_mutex, portMAX_DELAY);
  state.shelves = s_shelves;
  state.loaded = s_loaded;
  state.ok = s_ok;
  state.error = s_error;
  state.generation = s_generation;
  if (s_mutex != nullptr) xSemaphoreGive(s_mutex);
  return state;
}

ShelfStatus shelfApiStatus() {
  ShelfStatus status;
  if (s_mutex == nullptr) return status;
  xSemaphoreTake(s_mutex, portMAX_DELAY);
  status.loaded = s_loaded;
  status.ok = s_ok;
  status.error = !s_error.empty();
  status.generation = s_generation;
  xSemaphoreGive(s_mutex);
  return status;
}

uint32_t shelfApiGeneration() {
  if (s_mutex == nullptr) return 0;
  xSemaphoreTake(s_mutex, portMAX_DELAY);
  const uint32_t gen = s_generation;
  xSemaphoreGive(s_mutex);
  return gen;
}

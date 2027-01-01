#include "api.h"
#include "audio.h"
#include "config.h"
#include "settings.h"

#include <Arduino.h>
#include <HTTPClient.h>
#include <WiFi.h>
#include <ArduinoJson.h>
#include <esp_heap_caps.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/semphr.h>
#include <freertos/task.h>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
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
  int fill_pct = -1;
  bool in_printer = false;
  std::string material;
  std::string color_name;
  std::string brand;
};

enum class ApiCmdType : uint8_t { ScanTag, AssignLocation, WledClear };

struct ApiCommand {
  ApiCmdType type = ApiCmdType::ScanTag;
  char uid[40] = {0};
  int location_id = 0;
};

SemaphoreHandle_t s_mutex = nullptr;
QueueHandle_t s_cmd_queue = nullptr;
std::vector<ShelfPage> s_shelves;
bool s_loaded = false;
bool s_ok = false;
std::string s_error;
uint32_t s_generation = 0;
ShelfScanState s_scan;
std::string s_wled_payload;
uint32_t s_wled_last_post_ms = 0;

static bool swatchesEqual(const std::vector<ShelfSwatch> &a, const std::vector<ShelfSwatch> &b) {
  if (a.size() != b.size()) return false;
  for (size_t i = 0; i < a.size(); i++) {
    if (a[i].spool_id != b[i].spool_id || a[i].rgb != b[i].rgb ||
        a[i].fill_pct != b[i].fill_pct || a[i].in_printer != b[i].in_printer ||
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

static std::string trimSpaces(const std::string &src) {
  size_t a = 0, b = src.size();
  while (a < b && std::isspace(static_cast<unsigned char>(src[a]))) a++;
  while (b > a && std::isspace(static_cast<unsigned char>(src[b - 1]))) b--;
  return src.substr(a, b - a);
}

static bool equalsIgnoreCase(const std::string &a, const std::string &b) {
  if (a.size() != b.size()) return false;
  for (size_t i = 0; i < a.size(); i++) {
    if (std::tolower(static_cast<unsigned char>(a[i])) !=
        std::tolower(static_cast<unsigned char>(b[i])))
      return false;
  }
  return true;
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

static std::string buddyBaseUrl(const ShelfSettings &cfg) {
  std::string base = cfg.bambuddy_url;
  while (!base.empty() && base.back() == '/') base.pop_back();
  return base;
}

static bool httpGet(const std::string &path, std::string &out, std::string &error,
                    int *status_out = nullptr) {
  const ShelfSettings cfg = settingsGet();
  const std::string base = buddyBaseUrl(cfg);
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
  if (status_out != nullptr) *status_out = code;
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

static bool httpPatch(const std::string &path, const std::string &payload,
                      std::string &out, std::string &error, int *status_out = nullptr) {
  const ShelfSettings cfg = settingsGet();
  const std::string base = buddyBaseUrl(cfg);
  HTTPClient http;
  const String url = String((base + path).c_str());
  http.setTimeout(8000);
  http.setReuse(false);
  if (!http.begin(url)) {
    error = "HTTP begin failed";
    return false;
  }
  http.addHeader("Accept", "application/json");
  http.addHeader("Content-Type", "application/json");
  if (!cfg.bambuddy_api_key.empty()) {
    http.addHeader("X-API-Key", String(cfg.bambuddy_api_key.c_str()));
  }
  const int code = http.PATCH(String(payload.c_str()));
  if (status_out != nullptr) *status_out = code;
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

static bool buddyPostJson(const std::string &path, const std::string &payload,
                          std::string &out, std::string &error, int *status_out = nullptr) {
  const ShelfSettings cfg = settingsGet();
  const std::string base = buddyBaseUrl(cfg);
  HTTPClient http;
  const String url = String((base + path).c_str());
  http.setTimeout(8000);
  http.setReuse(false);
  if (!http.begin(url)) {
    error = "HTTP begin failed";
    return false;
  }
  http.addHeader("Accept", "application/json");
  http.addHeader("Content-Type", "application/json");
  if (!cfg.bambuddy_api_key.empty()) {
    http.addHeader("X-API-Key", String(cfg.bambuddy_api_key.c_str()));
  }
  const int code = http.POST(String(payload.c_str()));
  if (status_out != nullptr) *status_out = code;
  if (code < 200 || code >= 300) {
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
    const double label_weight = obj["label_weight"] | 0.0;
    const double weight_used = obj["weight_used"] | 0.0;
    if (label_weight > 0.0) {
      double remaining_pct = (label_weight - weight_used) * 100.0 / label_weight;
      if (remaining_pct < 0.0) remaining_pct = 0.0;
      if (remaining_pct > 100.0) remaining_pct = 100.0;
      sp.fill_pct = static_cast<int>(remaining_pct + 0.5);
    }
    out.push_back(std::move(sp));
  }
  return true;
}

static bool parseAssignments(const std::string &body, std::vector<int> &out, std::string &error) {
  // The assignments endpoint embeds the full spool object in each row; use
  // PSRAM for the large document and keep only the spool IDs.
  ArduinoJson::BasicJsonDocument<PsramAllocator> doc(131072);
  const DeserializationError jerr = deserializeJson(doc, body.c_str());
  if (jerr || !doc.is<JsonArray>()) {
    error = jerr ? std::string("assignments JSON: ") + jerr.c_str()
                 : "assignments: not an array";
    return false;
  }
  for (JsonObject obj : doc.as<JsonArray>()) {
    const int spool_id = obj["spool_id"] | 0;
    if (spool_id > 0) out.push_back(spool_id);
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
        sw.fill_pct = sp.fill_pct;
        sw.in_printer = sp.in_printer;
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

// All free locations of the first shelf with free slots, starting at the
// configured shelf and wrapping around to the following shelves.
static std::vector<int> collectFreeLocationsForShelf(const std::string &configured,
                                                     bool &shelf_found) {
  std::vector<int> out;
  shelf_found = false;
  if (s_mutex == nullptr) return out;
  const std::string want = trimSpaces(configured);
  xSemaphoreTake(s_mutex, portMAX_DELAY);
  int start = -1;
  if (!s_shelves.empty()) {
    if (want.empty()) {
      start = 0;
    } else {
      for (int i = 0; i < (int) s_shelves.size(); i++) {
        if (equalsIgnoreCase(trimSpaces(s_shelves[i].name), want) ||
            equalsIgnoreCase(trimSpaces(s_shelves[i].path), want)) {
          start = i;
          break;
        }
      }
    }
  }
  if (start >= 0) {
    shelf_found = true;
    const int n = (int) s_shelves.size();
    for (int off = 0; off < n; off++) {
      const ShelfPage &sh = s_shelves[(start + off) % n];
      std::vector<int> free_ids;
      for (const auto &slot : sh.slots) {
        const int capacity = slot.max_spools;
        const bool free = capacity > 0 ? ((int) slot.swatches.size() < capacity)
                                       : slot.swatches.empty();
        if (free && slot.location_id > 0) free_ids.push_back(slot.location_id);
      }
      if (!free_ids.empty()) {
        out = std::move(free_ids);
        break;
      }
    }
  }
  xSemaphoreGive(s_mutex);
  return out;
}

// Forward a highlight to Bambuddy's WLED search endpoint. Bambuddy applies the
// per-location wled_config (url/segment/first_led/led_count) of the locations
// referenced in the payload.
static void sendWledHighlightPayload(const std::string &payload) {
  const std::string path = "/api/v1/inventory/wled-search/highlight";
  std::string resp, error;
  if (buddyPostJson(path, payload, resp, error)) {
    s_wled_payload = payload;
    s_wled_last_post_ms = millis();
    Serial.printf("[wled] highlight updated (%s)\n", resp.c_str());
  } else {
    Serial.printf("[wled] highlight failed: %s\n", error.c_str());
    s_wled_payload.clear();
  }
}

static void wledHighlightSpool(int spool_id, int location_id, uint32_t rgb) {
  char payload[192];
  snprintf(payload, sizeof(payload),
           "{\"spools\":[{\"id\":%d,\"location_id\":%d,\"rgba\":\"%02X%02X%02XFF\"}]}",
           spool_id, location_id, (unsigned) ((rgb >> 16) & 0xFF),
           (unsigned) ((rgb >> 8) & 0xFF), (unsigned) (rgb & 0xFF));
  sendWledHighlightPayload(payload);
}

static void wledHighlightLocations(const std::vector<int> &locations) {
  if (locations.empty()) {
    sendWledHighlightPayload("{\"spools\":[]}");
    return;
  }
  std::string payload = "{\"spools\":[";
  char item[96];
  for (size_t i = 0; i < locations.size(); i++) {
    if (i > 0) payload += ",";
    // Dummy positive IDs; Bambuddy uses the provided location_id/rgba directly.
    snprintf(item, sizeof(item), "{\"id\":%d,\"location_id\":%d,\"rgba\":null}",
             900000000 + static_cast<int>(i), locations[i]);
    payload += item;
  }
  payload += "]}";
  sendWledHighlightPayload(payload);
}

static void wledClearHighlight() { sendWledHighlightPayload("{\"spools\":[]}"); }

static void publishScanState(const ShelfScanState &next) {
  if (s_mutex != nullptr) xSemaphoreTake(s_mutex, portMAX_DELAY);
  ShelfScanState copy = next;
  copy.revision = s_scan.revision + 1;
  copy.updated_ms = millis();
  s_scan = std::move(copy);
  if (s_mutex != nullptr) xSemaphoreGive(s_mutex);
}

static void handleTagScan(const std::string &uid) {
  ShelfScanState st;
  st.tag_uid = uid;
  st.has_tag = true;
  st.rgb = 0x808080;

  std::string body, error;
  int status = 0;
  const std::string path = "/api/v1/inventory/spools/by-tag?tag_uid=" + uid;
  const bool ok = httpGet(path, body, error, &status);

  if (ok) {
    ArduinoJson::BasicJsonDocument<PsramAllocator> doc(12288);
    const DeserializationError jerr = deserializeJson(doc, body.c_str());
    if (jerr || !doc.is<JsonObject>()) {
      st.found = false;
      st.error = "lookup JSON error";
      st.message = "Lookup failed";
    } else {
      JsonObject obj = doc.as<JsonObject>();
      st.spool_id = obj["id"] | 0;
      st.location_id = obj["location_id"] | 0;
      std::string color;
      if (obj["rgba"].is<const char *>()) color = obj["rgba"].as<const char *>();
      if (color.empty() && obj["color_hex"].is<const char *>())
        color = obj["color_hex"].as<const char *>();
      st.rgb = parseHexColor(color);
      st.material = obj["material"] | "";
      st.color_name = obj["color_name"] | "";
      st.brand = obj["brand"] | "";
      if (st.spool_id > 0) {
        st.found = true;
        st.message = st.location_id > 0 ? "Spool located" : "No location - tap free slot";
      } else {
        st.found = false;
        st.error = "invalid spool";
        st.message = "Lookup failed";
      }
    }
  } else if (status == HTTP_CODE_NOT_FOUND) {
    st.found = false;
    st.message = "Unknown tag";
  } else {
    st.found = false;
    st.error = error.empty() ? "lookup failed" : error;
    st.message = "Lookup failed";
  }

  if (st.found) audioPlaySuccess();

  // WLED feedback via Bambuddy's location config:
  //  - spool has a location: highlight that single location
  //  - spool has no location: highlight all empty locations of the shelf
  //  - no matching spool / lookup error: clear the highlight
  if (st.found && st.location_id > 0) {
    wledHighlightSpool(st.spool_id, st.location_id, st.rgb);
  } else if (st.found) {
    const ShelfSettings cfg = settingsGet();
    bool shelf_found = false;
    std::vector<int> free_locs = collectFreeLocationsForShelf(cfg.shelf_name, shelf_found);
    if (!free_locs.empty()) {
      wledHighlightLocations(free_locs);
      // Automatically assign the first free slot of the corresponding shelf.
      const int free_loc = free_locs.front();
      const std::string spool_path =
          "/api/v1/inventory/spools/" + std::to_string(st.spool_id);
      const std::string payload = "{\"location_id\":" + std::to_string(free_loc) + "}";
      std::string resp, assign_err;
      int assign_status = 0;
      if (httpPatch(spool_path, payload, resp, assign_err, &assign_status)) {
        st.location_id = free_loc;
        st.assigned = true;
        st.error.clear();
        st.message = "Auto-assigned";
        Serial.printf("[rfid] auto-assigned spool %d to location %d\n", st.spool_id,
                      free_loc);
      } else {
        st.error = assign_err.empty() ? "assign failed" : assign_err;
        st.message = "Assign failed";
      }
    } else {
      wledClearHighlight();
      st.message = shelf_found ? "No free slot" : "Shelf not found";
    }
  } else {
    wledClearHighlight();
  }

  Serial.printf("[rfid] tag %s -> found=%d spool=%d location=%d%s%s\n",
                uid.c_str(), st.found ? 1 : 0, st.spool_id, st.location_id,
                st.error.empty() ? "" : " error=", st.error.c_str());
  publishScanState(st);
}

static void handleAssignLocation(int location_id) {
  int spool_id = 0;
  if (s_mutex != nullptr) xSemaphoreTake(s_mutex, portMAX_DELAY);
  if (s_scan.found && s_scan.spool_id > 0 && s_scan.location_id <= 0)
    spool_id = s_scan.spool_id;
  if (s_mutex != nullptr) xSemaphoreGive(s_mutex);

  if (spool_id <= 0) {
    if (s_mutex != nullptr) xSemaphoreTake(s_mutex, portMAX_DELAY);
    s_scan.assigning = false;
    s_scan.pending_location_id = 0;
    s_scan.message = "No scanned spool";
    s_scan.updated_ms = millis();
    s_scan.revision++;
    if (s_mutex != nullptr) xSemaphoreGive(s_mutex);
    return;
  }

  const std::string path = "/api/v1/inventory/spools/" + std::to_string(spool_id);
  const std::string payload = "{\"location_id\":" + std::to_string(location_id) + "}";
  std::string resp, error;
  int status = 0;
  const bool ok = httpPatch(path, payload, resp, error, &status);
  Serial.printf("[rfid] assign spool %d -> location %d: %s%s\n", spool_id, location_id,
                ok ? "OK" : "FAILED", ok ? "" : (" " + error).c_str());

  uint32_t assigned_rgb = 0x808080;
  bool assigned_ok = false;
  if (s_mutex != nullptr) xSemaphoreTake(s_mutex, portMAX_DELAY);
  // Only update if the same spool is still the active scan result.
  if (s_scan.spool_id == spool_id) {
    s_scan.assigning = false;
    s_scan.pending_location_id = 0;
    if (ok) {
      s_scan.location_id = location_id;
      s_scan.assigned = true;
      s_scan.message = "Location assigned";
      s_scan.error.clear();
      assigned_rgb = s_scan.rgb;
      assigned_ok = true;
    } else {
      s_scan.message = "Assign failed";
      s_scan.error = error.empty() ? "assign failed" : error;
    }
    s_scan.updated_ms = millis();
    s_scan.revision++;
  }
  if (s_mutex != nullptr) xSemaphoreGive(s_mutex);
  if (assigned_ok) wledHighlightSpool(spool_id, location_id, assigned_rgb);
}

static void processCommand(const ApiCommand &cmd) {
  if (cmd.type == ApiCmdType::ScanTag) {
    handleTagScan(std::string(cmd.uid));
  } else if (cmd.type == ApiCmdType::AssignLocation) {
    handleAssignLocation(cmd.location_id);
  } else if (cmd.type == ApiCmdType::WledClear) {
    wledClearHighlight();
  }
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
  // A spool that still has a storage location but is assigned to a printer
  // slot (AMS or external spool) gets a printer icon in ShelfBuddy.
  std::string assign_body, assign_error;
  if (httpGet("/api/v1/inventory/assignments", assign_body, assign_error)) {
    std::vector<int> assigned_spools;
    if (parseAssignments(assign_body, assigned_spools, assign_error)) {
      for (auto &sp : spools) {
        sp.in_printer = std::find(assigned_spools.begin(), assigned_spools.end(), sp.id) !=
                        assigned_spools.end();
      }
    } else {
      Serial.printf("[api] assignments ignored: %s\n", assign_error.c_str());
    }
  } else {
    Serial.printf("[api] assignments fetch failed: %s\n", assign_error.c_str());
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
  TickType_t next_refresh = xTaskGetTickCount();
  for (;;) {
    // Bambuddy expires the WLED highlight after 2 minutes; refresh long
    // timeouts every 50 s while a highlight is active.
    if (!s_wled_payload.empty() && WiFi.status() == WL_CONNECTED &&
        millis() - s_wled_last_post_ms >= 50000) {
      std::string resp, err;
      if (buddyPostJson("/api/v1/inventory/wled-search/highlight", s_wled_payload, resp, err))
        s_wled_last_post_ms = millis();
    }
    const TickType_t now = xTaskGetTickCount();
    TickType_t wait = 0;
    if ((int32_t) (next_refresh - now) > 0) wait = next_refresh - now;

    ApiCommand cmd;
    const bool got_cmd =
        s_cmd_queue != nullptr && xQueueReceive(s_cmd_queue, &cmd, wait) == pdTRUE;
    if (got_cmd) {
      processCommand(cmd);
      while (s_cmd_queue != nullptr && xQueueReceive(s_cmd_queue, &cmd, 0) == pdTRUE)
        processCommand(cmd);
      // Refresh right away so the display/locations reflect scanned/assigned data.
      if (WiFi.status() == WL_CONNECTED) refresh();
      next_refresh = xTaskGetTickCount() + pdMS_TO_TICKS(SHELF_REFRESH_INTERVAL_MS);
      continue;
    }

    if (WiFi.status() == WL_CONNECTED) {
      const bool ok = refresh();
      next_refresh = xTaskGetTickCount() +
                     pdMS_TO_TICKS(ok ? SHELF_REFRESH_INTERVAL_MS : SHELF_RETRY_INTERVAL_MS);
    } else {
      next_refresh = xTaskGetTickCount() + pdMS_TO_TICKS(SHELF_RETRY_INTERVAL_MS);
    }
  }
}

}  // namespace

void shelfApiBegin() {
  if (s_mutex == nullptr) s_mutex = xSemaphoreCreateMutex();
  if (s_cmd_queue == nullptr) s_cmd_queue = xQueueCreate(8, sizeof(ApiCommand));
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

void shelfApiScanTag(const std::string &uid) {
  if (s_cmd_queue == nullptr || uid.empty()) return;
  ApiCommand cmd;
  cmd.type = ApiCmdType::ScanTag;
  const size_t n = std::min(uid.size(), sizeof(cmd.uid) - 1);
  memcpy(cmd.uid, uid.data(), n);
  cmd.uid[n] = 0;
  if (xQueueSend(s_cmd_queue, &cmd, 0) != pdTRUE) {
    Serial.println("[rfid] lookup queue full, scan dropped");
  }
}

bool shelfApiAssignLocation(int location_id) {
  if (location_id <= 0 || s_cmd_queue == nullptr) return false;
  bool accepted = false;
  if (s_mutex != nullptr) xSemaphoreTake(s_mutex, portMAX_DELAY);
  if (s_scan.found && s_scan.spool_id > 0 && s_scan.location_id <= 0 && !s_scan.assigning) {
    s_scan.assigning = true;
    s_scan.pending_location_id = location_id;
    s_scan.assigned = false;
    s_scan.message = "Assigning...";
    s_scan.updated_ms = millis();
    s_scan.revision++;
    accepted = true;
  }
  if (s_mutex != nullptr) xSemaphoreGive(s_mutex);
  if (!accepted) return false;

  ApiCommand cmd;
  cmd.type = ApiCmdType::AssignLocation;
  cmd.location_id = location_id;
  if (xQueueSend(s_cmd_queue, &cmd, 0) != pdTRUE) {
    if (s_mutex != nullptr) xSemaphoreTake(s_mutex, portMAX_DELAY);
    s_scan.assigning = false;
    s_scan.pending_location_id = 0;
    s_scan.message = "Queue full";
    s_scan.revision++;
    if (s_mutex != nullptr) xSemaphoreGive(s_mutex);
    return false;
  }
  return true;
}

ShelfScanState shelfApiScanState() {
  ShelfScanState state;
  if (s_mutex != nullptr) xSemaphoreTake(s_mutex, portMAX_DELAY);
  state = s_scan;
  if (s_mutex != nullptr) xSemaphoreGive(s_mutex);
  return state;
}

void shelfApiClearScan() {
  bool cleared = false;
  if (s_mutex != nullptr) xSemaphoreTake(s_mutex, portMAX_DELAY);
  if (s_scan.has_tag) {
    ShelfScanState fresh;
    fresh.revision = s_scan.revision + 1;
    fresh.updated_ms = millis();
    s_scan = std::move(fresh);
    cleared = true;
  }
  if (s_mutex != nullptr) xSemaphoreGive(s_mutex);
  if (cleared && s_cmd_queue != nullptr) {
    ApiCommand cmd;
    cmd.type = ApiCmdType::WledClear;
    if (xQueueSend(s_cmd_queue, &cmd, 0) != pdTRUE) {
      Serial.println("[wled] clear queue full");
    }
  }
}

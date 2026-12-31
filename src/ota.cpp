#include "ota.h"
#include "config.h"

#include <Arduino.h>
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <Update.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <ctype.h>
#include <esp_ota_ops.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/task.h>
#include <mbedtls/sha256.h>
#include <stdio.h>
#include <string.h>

namespace {

// GitHub serves the assets of the latest published release under these stable
// redirect URLs. This avoids the GitHub API JSON and its unauthenticated rate
// limit.
constexpr const char* kManifestUrl =
    "https://github.com/VID-PRO/BambuTagger-ShelfBuddy/releases/latest/download/firmware.json";
constexpr const char* kFirmwareUrl =
    "https://github.com/VID-PRO/BambuTagger-ShelfBuddy/releases/latest/download/firmware.bin";
constexpr const char* kReleaseUrl =
    "https://github.com/VID-PRO/BambuTagger-ShelfBuddy/releases/latest";
constexpr const char* kUserAgent = "BambuTagger-ShelfBuddy/" SHELFBUDDY_VERSION;
// partitions.csv provides 0x400000 byte OTA app slots.
constexpr size_t kMaxFirmwareSize = 0x400000;
constexpr uint32_t kOtaTaskStack = 14336;
constexpr uint32_t kStallTimeoutMs = 30000;

enum OtaJob : uintptr_t {
  OTA_JOB_CHECK = 1,
  OTA_JOB_UPDATE = 2,
};

SemaphoreHandle_t s_mutex = nullptr;
OtaState s_state;

char s_latest_version[32] = {0};
char s_sha256[65] = {0};
size_t s_firmware_size = 0;

void copyText(char* dst, size_t dstSize, const char* src) {
  if (!dst || dstSize == 0) return;
  if (!src) src = "";
  strncpy(dst, src, dstSize - 1);
  dst[dstSize - 1] = '\0';
}

void lockState() {
  if (s_mutex != nullptr) xSemaphoreTake(s_mutex, portMAX_DELAY);
}

void unlockState() {
  if (s_mutex != nullptr) xSemaphoreGive(s_mutex);
}

void setProgress(int percent, const char* status) {
  lockState();
  if (percent >= 0) {
    if (percent > 100) percent = 100;
    s_state.percent = percent;
  }
  if (status != nullptr) s_state.status = status;
  unlockState();
}

bool validVersion(const char* v) {
  if (!v) return false;
  const size_t n = strlen(v);
  if (n == 0 || n > 31) return false;
  for (size_t i = 0; i < n; ++i) {
    const unsigned char c = static_cast<unsigned char>(v[i]);
    if (!isalnum(c) && c != '.' && c != '-' && c != '_' && c != '+') return false;
  }
  return true;
}

bool validSha256(const char* s) {
  if (!s || strlen(s) != 64) return false;
  for (int i = 0; i < 64; ++i) {
    if (!isxdigit(static_cast<unsigned char>(s[i]))) return false;
  }
  return true;
}

void lowerCopy(char* dst, size_t dstSize, const char* src) {
  size_t i = 0;
  if (dstSize == 0) return;
  for (; src && src[i] && i + 1 < dstSize; ++i)
    dst[i] = static_cast<char>(tolower(static_cast<unsigned char>(src[i])));
  dst[i] = '\0';
}

void parseVersionNumbers(const char* v, int& major, int& minor, int& patch, bool& suffix) {
  major = minor = patch = 0;
  suffix = false;
  if (!v) return;
  int n = sscanf(v, "%d.%d.%d", &major, &minor, &patch);
  (void) n;
  suffix = strchr(v, '-') != nullptr || strchr(v, '+') != nullptr;
}

// True if the release version `latest` should be installed over `current`.
bool isUpdateNewer(const char* latest, const char* current) {
  if (!latest || !current) return false;
  if (strcmp(latest, current) == 0) return false;
  int lmaj, lmin, lpat, cmaj, cmin, cpat;
  bool lsuf = false, csuf = false;
  parseVersionNumbers(latest, lmaj, lmin, lpat, lsuf);
  parseVersionNumbers(current, cmaj, cmin, cpat, csuf);
  if (lmaj != cmaj) return lmaj > cmaj;
  if (lmin != cmin) return lmin > cmin;
  if (lpat != cpat) return lpat > cpat;
  return csuf && !lsuf;
}

bool fetchText(const char* url, String& out, char* err, size_t errLen) {
  for (int attempt = 1; attempt <= 3; ++attempt) {
    bool retry = false;
    {
      WiFiClientSecure client;
      client.setInsecure();  // Integrity is verified via the SHA-256 manifest.
      HTTPClient http;
      http.setTimeout(20000);
      http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
      http.setRedirectLimit(5);
      http.setUserAgent(kUserAgent);
      http.addHeader("Accept", "application/octet-stream, application/json");
      if (!http.begin(client, url)) {
        copyText(err, errLen, "HTTPS connection failed");
        retry = true;
      } else {
        const int code = http.GET();
        if (code == HTTP_CODE_NOT_FOUND) {
          copyText(err, errLen, "No GitHub release or firmware.json found (HTTP 404)");
        } else if (code != HTTP_CODE_OK) {
          char msg[96];
          snprintf(msg, sizeof(msg), "Download failed (HTTP %d)", code);
          copyText(err, errLen, msg);
          retry = (code < 0 || code >= 500 || code == 429);
        } else if (http.getSize() > 65536) {
          copyText(err, errLen, "Server response is unexpectedly large");
        } else {
          out = http.getString();
          if (out.length() > 0) {
            http.end();
            client.stop();
            return true;
          }
          copyText(err, errLen, "Server response is empty");
          retry = true;
        }
        http.end();
      }
      client.stop();
    }
    if (!retry) return false;
    if (attempt < 3) vTaskDelay(pdMS_TO_TICKS(800));
  }
  return false;
}

bool fetchLatest(char* err, size_t errLen) {
  setProgress(-1, "Checking latest GitHub release...");
  String manifestText;
  if (!fetchText(kManifestUrl, manifestText, err, errLen)) return false;

  StaticJsonDocument<768> m;
  const DeserializationError je = deserializeJson(m, manifestText);
  if (je) {
    char msg[96];
    snprintf(msg, sizeof(msg), "firmware.json invalid (%s)", je.c_str());
    copyText(err, errLen, msg);
    return false;
  }
  const char* ver = m["version"] | "";
  const char* sha = m["sha256"] | "";
  const size_t size = m["size"] | 0;
  const char* file = m["file"] | "firmware.bin";
  if (!validVersion(ver)) {
    copyText(err, errLen, "firmware.json has no valid version");
    return false;
  }
  if (!validSha256(sha)) {
    copyText(err, errLen, "firmware.json has no valid SHA-256 checksum");
    return false;
  }
  if (size < 65536 || size > kMaxFirmwareSize) {
    copyText(err, errLen, "Firmware size in firmware.json is implausible");
    return false;
  }
  if (strcmp(file, "firmware.bin") != 0) {
    copyText(err, errLen, "firmware.json references an unknown file");
    return false;
  }
  copyText(s_latest_version, sizeof(s_latest_version), ver);
  lowerCopy(s_sha256, sizeof(s_sha256), sha);
  s_firmware_size = size;
  return true;
}

bool runCheck(char* err, size_t errLen) {
  if (WiFi.status() != WL_CONNECTED) {
    copyText(err, errLen, "WiFi not connected");
    return false;
  }
  if (!fetchLatest(err, errLen)) return false;
  const bool available = isUpdateNewer(s_latest_version, SHELFBUDDY_VERSION);
  char status[192];
  if (available) {
    snprintf(status, sizeof(status), "Update available: v%s (installed: v%s)", s_latest_version,
             SHELFBUDDY_VERSION);
  } else {
    snprintf(status, sizeof(status), "Firmware is up to date (v%s)", SHELFBUDDY_VERSION);
  }
  lockState();
  s_state.checked = true;
  s_state.update_available = available;
  s_state.percent = 0;
  s_state.latest_version = s_latest_version;
  s_state.release_url = kReleaseUrl;
  s_state.status = status;
  unlockState();
  Serial.printf("[ota] %s\n", status);
  return true;
}

bool downloadOnce(const char* status, char* err, size_t errLen) {
  char detail[160] = {0};
  bool ok = false;
  bool updateStarted = false;
  bool shaInit = false;
  mbedtls_sha256_context shaCtx;
  memset(&shaCtx, 0, sizeof(shaCtx));

  {
    WiFiClientSecure client;
    client.setInsecure();
    HTTPClient http;
    http.setTimeout(30000);
    http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
    http.setRedirectLimit(6);
    http.setUserAgent(kUserAgent);
    http.addHeader("Accept", "application/octet-stream");
    if (!http.begin(client, kFirmwareUrl)) {
      copyText(detail, sizeof(detail), "Download could not be started");
    } else {
      const int code = http.GET();
      if (code != HTTP_CODE_OK) {
        snprintf(detail, sizeof(detail), "Download failed (HTTP %d)", code);
      } else {
        const int contentLength = http.getSize();
        if (contentLength > 0 && static_cast<size_t>(contentLength) != s_firmware_size) {
          copyText(detail, sizeof(detail), "File size differs from firmware.json");
        } else if (!Update.begin(s_firmware_size)) {
          snprintf(detail, sizeof(detail), "Flash prepare failed: %s", Update.errorString());
        } else {
          updateStarted = true;
          mbedtls_sha256_init(&shaCtx);
          shaInit = true;
          mbedtls_sha256_starts_ret(&shaCtx, 0);
          WiFiClient* stream = http.getStreamPtr();
          uint8_t buf[2048];
          size_t total = 0;
          uint32_t lastUi = 0;
          uint32_t lastData = millis();
          ok = true;
          while (total < s_firmware_size) {
            const size_t avail = stream ? stream->available() : 0;
            if (avail == 0) {
              if (!http.connected()) {
                snprintf(detail, sizeof(detail), "Connection lost during download (%u of %u bytes)",
                         static_cast<unsigned>(total), static_cast<unsigned>(s_firmware_size));
                ok = false;
                break;
              }
              if (millis() - lastData > kStallTimeoutMs) {
                snprintf(detail, sizeof(detail), "Download stalled for 30 s (%u of %u bytes)",
                         static_cast<unsigned>(total), static_cast<unsigned>(s_firmware_size));
                ok = false;
                break;
              }
              vTaskDelay(pdMS_TO_TICKS(2));
              continue;
            }
            const size_t want = (avail < sizeof(buf)) ? avail : sizeof(buf);
            const size_t remaining = s_firmware_size - total;
            const size_t take = (want < remaining) ? want : remaining;
            const int n = stream->readBytes(buf, take);
            if (n <= 0) {
              if (!http.connected()) {
                snprintf(detail, sizeof(detail), "Download ended early (%u of %u bytes)",
                         static_cast<unsigned>(total), static_cast<unsigned>(s_firmware_size));
                ok = false;
                break;
              }
              if (millis() - lastData > kStallTimeoutMs) {
                snprintf(detail, sizeof(detail), "Download stalled for 30 s (%u of %u bytes)",
                         static_cast<unsigned>(total), static_cast<unsigned>(s_firmware_size));
                ok = false;
                break;
              }
              vTaskDelay(pdMS_TO_TICKS(2));
              continue;
            }
            lastData = millis();
            if (Update.write(buf, static_cast<size_t>(n)) != static_cast<size_t>(n)) {
              snprintf(detail, sizeof(detail), "Flash write failed: %s", Update.errorString());
              ok = false;
              break;
            }
            mbedtls_sha256_update_ret(&shaCtx, buf, static_cast<size_t>(n));
            total += static_cast<size_t>(n);
            const uint32_t now = millis();
            if (now - lastUi >= 250 || total == s_firmware_size) {
              lastUi = now;
              const int pct =
                  1 + static_cast<int>((static_cast<uint64_t>(total) * 97ULL) / s_firmware_size);
              setProgress(pct, status);
            }
          }

          if (ok) {
            unsigned char digest[32];
            mbedtls_sha256_finish_ret(&shaCtx, digest);
            mbedtls_sha256_free(&shaCtx);
            shaInit = false;
            if (total != s_firmware_size) {
              snprintf(detail, sizeof(detail), "Download incomplete (%u of %u bytes)",
                       static_cast<unsigned>(total), static_cast<unsigned>(s_firmware_size));
              ok = false;
            } else {
              char hex[65];
              for (int i = 0; i < 32; ++i) snprintf(hex + i * 2, 3, "%02x", digest[i]);
              hex[64] = '\0';
              if (strcmp(hex, s_sha256) != 0) {
                copyText(detail, sizeof(detail), "SHA-256 checksum does not match firmware.json");
                ok = false;
              }
            }
          }
        }
      }
      http.end();
      client.stop();
    }
  }

  if (shaInit) mbedtls_sha256_free(&shaCtx);
  if (!ok) {
    if (updateStarted) Update.abort();
    copyText(err, errLen, detail[0] ? detail : "Unknown OTA error");
    return false;
  }
  return true;
}

bool runUpdate(char* err, size_t errLen) {
  if (WiFi.status() != WL_CONNECTED) {
    copyText(err, errLen, "WiFi not connected");
    return false;
  }
  if (!fetchLatest(err, errLen)) return false;

  lockState();
  s_state.checked = true;
  s_state.latest_version = s_latest_version;
  s_state.release_url = kReleaseUrl;
  const bool alreadyCurrent = !isUpdateNewer(s_latest_version, SHELFBUDDY_VERSION);
  s_state.update_available = !alreadyCurrent;
  unlockState();

  if (alreadyCurrent) {
    char status[160];
    snprintf(status, sizeof(status), "Firmware is up to date (v%s)", SHELFBUDDY_VERSION);
    setProgress(0, status);
    Serial.printf("[ota] %s\n", status);
    return true;
  }

  char status[160];
  snprintf(status, sizeof(status), "Downloading firmware.bin v%s (%u kB)...", s_latest_version,
           static_cast<unsigned>((s_firmware_size + 1023) / 1024));
  setProgress(1, status);
  Serial.printf("[ota] %s (heap %u bytes)\n", status, static_cast<unsigned>(ESP.getFreeHeap()));

  bool ok = false;
  for (int attempt = 1; attempt <= 3; ++attempt) {
    char derr[160] = {0};
    if (downloadOnce(status, derr, sizeof(derr))) {
      ok = true;
      break;
    }
    copyText(err, errLen, derr);
    if (attempt < 3) {
      Serial.printf("[ota] download attempt %d failed (%s), retrying...\n", attempt, derr);
      vTaskDelay(pdMS_TO_TICKS(1000));
    }
  }
  if (!ok) return false;

  setProgress(99, "Checksum OK - installing update...");
  const esp_partition_t* nextPart = esp_ota_get_next_update_partition(nullptr);
  if (!Update.end(true) || Update.hasError()) {
    char updErr[96];
    snprintf(updErr, sizeof(updErr), "%s", Update.errorString());
    Serial.printf("[ota] Update.end error: %s\n", updErr);
    Update.abort();
    // Retry activation directly in case esp_ota_set_boot_partition reported a
    // transient error although the image was written and verified.
    bool activated = false;
    if (nextPart != nullptr) {
      for (int attempt = 1; attempt <= 3 && !activated; ++attempt) {
        const esp_err_t setErr = esp_ota_set_boot_partition(nextPart);
        if (setErr == ESP_OK) {
          activated = true;
          break;
        }
        if (attempt < 3) vTaskDelay(pdMS_TO_TICKS(400));
      }
    }
    if (!activated) {
      char msg[160];
      snprintf(msg, sizeof(msg), "Finalising update failed: %s", updErr);
      copyText(err, errLen, msg);
      return false;
    }
  }

  Serial.printf("[ota] successful: v%s installed (%u bytes), restarting...\n", s_latest_version,
                static_cast<unsigned>(s_firmware_size));
  lockState();
  s_state.percent = 100;
  s_state.update_available = false;
  {
    char finalStatus[160];
    snprintf(finalStatus, sizeof(finalStatus), "Installed v%s - restarting...", s_latest_version);
    s_state.status = finalStatus;
  }
  unlockState();

  vTaskDelay(pdMS_TO_TICKS(1500));
  Serial.flush();
  ESP.restart();
  return true;
}

void otaTaskEntry(void* arg) {
  const OtaJob job = static_cast<OtaJob>(reinterpret_cast<uintptr_t>(arg));
  char err[160] = {0};
  const bool ok =
      (job == OTA_JOB_UPDATE) ? runUpdate(err, sizeof(err)) : runCheck(err, sizeof(err));
  if (!ok) {
    lockState();
    s_state.busy = false;
    s_state.percent = 0;
    if (job == OTA_JOB_CHECK) s_state.checked = true;
    s_state.status = std::string("Error: ") + (err[0] ? err : "unknown error");
    unlockState();
    Serial.printf("[ota] failed: %s\n", err[0] ? err : "unknown error");
  } else {
    lockState();
    s_state.busy = false;
    unlockState();
  }
  vTaskDelete(nullptr);
}

bool startJob(OtaJob job) {
  if (s_mutex == nullptr) otaBegin();
  lockState();
  if (s_state.busy) {
    unlockState();
    return false;
  }
  s_state.busy = true;
  s_state.percent = 0;
  if (job == OTA_JOB_CHECK) {
    s_state.update_available = false;
    s_state.status = "Checking latest GitHub release...";
  } else {
    s_state.status = "Preparing update...";
  }
  unlockState();

  const BaseType_t created = xTaskCreatePinnedToCore(
      otaTaskEntry, "ota", kOtaTaskStack,
      reinterpret_cast<void*>(static_cast<uintptr_t>(job)), 2, nullptr, 0);
  if (created != pdPASS) {
    lockState();
    s_state.busy = false;
    s_state.status = "Error: OTA task could not be started";
    unlockState();
    return false;
  }
  return true;
}

}  // namespace

void otaBegin() {
  if (s_mutex == nullptr) s_mutex = xSemaphoreCreateMutex();
  lockState();
  if (s_state.current_version.empty()) s_state.current_version = SHELFBUDDY_VERSION;
  if (s_state.status.empty()) s_state.status = "Not checked yet";
  s_state.release_url = kReleaseUrl;
  unlockState();
}

bool otaStartCheck() { return startJob(OTA_JOB_CHECK); }

bool otaStartUpdate() { return startJob(OTA_JOB_UPDATE); }

OtaState otaSnapshot() {
  OtaState out;
  if (s_mutex == nullptr) {
    out.current_version = SHELFBUDDY_VERSION;
    out.release_url = kReleaseUrl;
    out.status = "Not checked yet";
    return out;
  }
  lockState();
  out = s_state;
  unlockState();
  if (out.current_version.empty()) out.current_version = SHELFBUDDY_VERSION;
  return out;
}

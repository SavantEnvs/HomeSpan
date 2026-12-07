// Definitions for the host stand-ins declared in mayhem/shim (globals and an in-memory NVS).
#include "Arduino.h"
#include <map>
#include <string>
#include <vector>

uint64_t hs_now_ms = 1000;
wl_status_t hs_wifi_status = WL_CONNECTED;
NetworkClient *hs_pending_client = nullptr;
NetworkManager Network;
WiFiSTAClass WiFi;
ETHClass ETH;
MDNSResponder MDNS;
EspClass ESP;
ArduinoOTAClass ArduinoOTA;
UpdateClass Update;
extern "C" bool verifyRollbackLater() { return false; }

static const esp_partition_t runningPart = {"app0", 0x10000, 0x140000, nullptr, 0, 0x10};
static const esp_partition_t nextPart = {"app1", 0x150000, 0x140000, nullptr, 0, 0x11};
const esp_partition_t *esp_ota_get_running_partition() { return &runningPart; }
const esp_partition_t *esp_ota_get_next_update_partition(const esp_partition_t *) { return &nextPart; }

#define ESP_ERR_NVS_NOT_FOUND 0x1102
#define ESP_ERR_NVS_INVALID_LENGTH 0x110c
// function-local statics: HomeSpan's global Span constructor uses NVS during static init
static std::vector<std::string> &names() { static std::vector<std::string> v; return v; }
typedef std::map<std::pair<uint32_t, std::string>, std::vector<uint8_t>> NvsMap;
static NvsMap &data() { static NvsMap m; return m; }
#define nvsNames names()
#define nvsData data()

void hs_nvs_reset() { nvsData.clear(); }

esp_err_t nvs_open(const char *ns, nvs_open_mode_t, nvs_handle_t *h) {
  for (size_t i = 0; i < nvsNames.size(); i++)
    if (nvsNames[i] == ns) { *h = (nvs_handle_t)i + 1; return ESP_OK; }
  nvsNames.push_back(ns);
  *h = (nvs_handle_t)nvsNames.size();
  return ESP_OK;
}
static esp_err_t getRaw(nvs_handle_t h, const char *k, void *v, size_t *len) {
  auto it = nvsData.find({h, k});
  if (it == nvsData.end()) return ESP_ERR_NVS_NOT_FOUND;
  if (v) {
    if (*len < it->second.size()) return ESP_ERR_NVS_INVALID_LENGTH;
    memcpy(v, it->second.data(), it->second.size());
  }
  *len = it->second.size();
  return ESP_OK;
}
static esp_err_t setRaw(nvs_handle_t h, const char *k, const void *v, size_t len) {
  nvsData[{h, k}] = std::vector<uint8_t>((const uint8_t *)v, (const uint8_t *)v + len);
  return ESP_OK;
}
esp_err_t nvs_get_blob(nvs_handle_t h, const char *k, void *v, size_t *len) { return getRaw(h, k, v, len); }
esp_err_t nvs_set_blob(nvs_handle_t h, const char *k, const void *v, size_t len) { return setRaw(h, k, v, len); }
esp_err_t nvs_get_str(nvs_handle_t h, const char *k, char *v, size_t *len) { return getRaw(h, k, v, len); }
esp_err_t nvs_set_str(nvs_handle_t h, const char *k, const char *v) { return setRaw(h, k, v, strlen(v) + 1); }
esp_err_t nvs_get_u8(nvs_handle_t h, const char *k, uint8_t *v) { size_t n = 1; return getRaw(h, k, v, &n); }
esp_err_t nvs_set_u8(nvs_handle_t h, const char *k, uint8_t v) { return setRaw(h, k, &v, 1); }
esp_err_t nvs_get_u64(nvs_handle_t h, const char *k, uint64_t *v) { size_t n = 8; return getRaw(h, k, v, &n); }
esp_err_t nvs_set_u64(nvs_handle_t h, const char *k, uint64_t v) { return setRaw(h, k, &v, 8); }
esp_err_t nvs_erase_key(nvs_handle_t h, const char *k) { return nvsData.erase({h, k}) ? ESP_OK : ESP_ERR_NVS_NOT_FOUND; }
esp_err_t nvs_erase_all(nvs_handle_t h) {
  for (auto it = nvsData.begin(); it != nvsData.end();) it = it->first.first == h ? nvsData.erase(it) : std::next(it);
  return ESP_OK;
}
esp_err_t nvs_flash_erase() { nvsData.clear(); return ESP_OK; }

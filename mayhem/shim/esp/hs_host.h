// Host stand-ins for the Arduino-ESP32 / ESP-IDF APIs HomeSpan's headers name. Types and no-op
// functions only; nothing here talks to hardware.
#pragma once
#include <Arduino.h>
#include <cstdint>
#include <cstddef>
typedef int esp_err_t;
#define ESP_OK 0
#define ESP_FAIL -1
#define ESP_ARDUINO_VERSION_VAL(major, minor, patch) ((major << 16) | (minor << 8) | (patch))
#define ESP_ARDUINO_VERSION_MAJOR 3
#define ESP_ARDUINO_VERSION_MINOR 3
#define ESP_ARDUINO_VERSION_PATCH 0
#define ESP_ARDUINO_VERSION ESP_ARDUINO_VERSION_VAL(3, 3, 0)
// FreeRTOS
typedef void *TaskHandle_t;
typedef void *QueueHandle_t;
typedef void *SemaphoreHandle_t;
typedef uint32_t TickType_t;
typedef int BaseType_t;
typedef unsigned UBaseType_t;
#define pdTRUE 1
#define pdFALSE 0
#define pdPASS 1
#define portMAX_DELAY 0xffffffffu
#define pdMS_TO_TICKS(x) (x)
// LEDC
typedef enum { LEDC_LOW_SPEED_MODE, LEDC_SPEED_MODE_MAX } ledc_mode_t;
typedef enum { LEDC_CHANNEL_0, LEDC_CHANNEL_MAX = 8 } ledc_channel_t;
typedef enum { LEDC_TIMER_0, LEDC_TIMER_MAX = 4 } ledc_timer_t;
typedef enum { LEDC_TIMER_1_BIT = 1, LEDC_TIMER_BIT_MAX = 20 } ledc_timer_bit_t;
typedef struct { int gpio_num; ledc_mode_t speed_mode; ledc_channel_t channel; int intr_type; ledc_timer_t timer_sel; uint32_t duty; int hpoint; struct { unsigned output_invert : 1; } flags; } ledc_channel_config_t;
typedef struct { ledc_mode_t speed_mode; ledc_timer_bit_t duty_resolution; ledc_timer_t timer_num; uint32_t freq_hz; int clk_cfg; } ledc_timer_config_t;
typedef struct { int event; uint32_t speed_mode; uint32_t channel; uint32_t duty; } ledc_cb_param_t;
// RMT
typedef void *rmt_channel_handle_t;
typedef void *rmt_encoder_handle_t;
typedef struct { int loop_count; struct { uint32_t eot_level : 1; uint32_t queue_nonblocking : 1; } flags; } rmt_transmit_config_t;
typedef union { struct { uint16_t duration0 : 15; uint16_t level0 : 1; uint16_t duration1 : 15; uint16_t level1 : 1; }; uint32_t val; } rmt_symbol_word_t;
typedef size_t (*rmt_encode_simple_cb_t)(const void *, size_t, size_t, size_t, rmt_symbol_word_t *, bool *, void *);
// SPI
typedef enum { SPI1_HOST = 0, SPI2_HOST = 1, SPI3_HOST = 2 } spi_host_device_t;
typedef struct { int mosi_io_num, miso_io_num, sclk_io_num, quadwp_io_num, quadhd_io_num, max_transfer_sz; } spi_bus_config_t;
typedef struct { int mode, clock_speed_hz, spics_io_num, queue_size; uint32_t flags; } spi_device_interface_config_t;
typedef struct { uint32_t flags; size_t length; const void *tx_buffer; void *rx_buffer; } spi_transaction_t;
typedef void *spi_device_handle_t;
// task WDT
typedef void *esp_task_wdt_user_handle_t;
#define IRAM_ATTR
typedef struct { uint64_t pin_bit_mask; int mode, pull_up_en, pull_down_en, intr_type; } gpio_config_t;
#include <functional>
#include <vector>
#include <map>
#include <string>
#define ESP_IDF_VERSION_VAL(major, minor, patch) ((major << 16) | (minor << 8) | (patch))
#define ESP_IDF_VERSION_MAJOR 5
#define ESP_IDF_VERSION_MINOR 5
#define ESP_IDF_VERSION_PATCH 0
#define ESP_IDF_VERSION ESP_IDF_VERSION_VAL(5, 5, 0)
#define CONFIG_ESP_TASK_WDT_TIMEOUT_S 5
#define CONFIG_FREERTOS_NUMBER_OF_CORES 1
#define CONFIG_LWIP_IPV6_NUM_ADDRESSES 3
#define ESP_LOGE(tag, ...) do {} while (0)
#define ESP_LOGI(tag, ...) do {} while (0)
#define MALLOC_CAP_DEFAULT 1
#define MALLOC_CAP_INTERNAL 2
#define MALLOC_CAP_SPIRAM 4
inline void *heap_caps_malloc(size_t n, uint32_t) { return malloc(n); }
inline size_t heap_caps_get_free_size(uint32_t) { return 100000; }
typedef struct { size_t total_free_bytes, total_allocated_bytes, largest_free_block, minimum_free_bytes, allocated_blocks, free_blocks, total_blocks; } multi_heap_info_t;
inline void heap_caps_get_info(multi_heap_info_t *i, uint32_t) { memset(i, 0, sizeof(*i)); }
inline int64_t esp_timer_get_time() { return (int64_t)hs_now_ms * 1000; }
typedef enum { ESP_RST_UNKNOWN, ESP_RST_POWERON, ESP_RST_EXT, ESP_RST_SW, ESP_RST_PANIC, ESP_RST_INT_WDT, ESP_RST_TASK_WDT, ESP_RST_WDT, ESP_RST_DEEPSLEEP, ESP_RST_BROWNOUT, ESP_RST_SDIO, ESP_RST_USB, ESP_RST_JTAG, ESP_RST_EFUSE, ESP_RST_PWR_GLITCH, ESP_RST_CPU_LOCKUP } esp_reset_reason_t;
inline esp_reset_reason_t esp_reset_reason() { return ESP_RST_POWERON; }
// FreeRTOS: no tasks or queues run on the host; creation fails cleanly / queues stay empty
typedef void (*TaskFunction_t)(void *);
inline BaseType_t xTaskCreateUniversal(TaskFunction_t, const char *, uint32_t, void *, UBaseType_t, TaskHandle_t *h, BaseType_t) { if (h) *h = nullptr; return pdPASS; }
inline BaseType_t xTaskCreate(TaskFunction_t, const char *, uint32_t, void *, UBaseType_t, TaskHandle_t *h) { if (h) *h = nullptr; return pdPASS; }
inline void vTaskDelete(TaskHandle_t) {}
inline void vTaskDelay(TickType_t t) { hs_now_ms += t; }
inline BaseType_t xTaskGetCoreID(TaskHandle_t) { return 0; }
inline TaskHandle_t xTaskGetCurrentTaskHandle() { return nullptr; }
inline TaskHandle_t xTaskGetIdleTaskHandleForCore(int) { return nullptr; }
inline UBaseType_t uxTaskPriorityGet(TaskHandle_t) { return 1; }
inline UBaseType_t uxTaskGetStackHighWaterMark(TaskHandle_t) { return 1000; }
inline const char *pcTaskGetName(TaskHandle_t) { return "host"; }
inline QueueHandle_t xQueueCreate(UBaseType_t, UBaseType_t) { return (QueueHandle_t)1; }
inline BaseType_t xQueueSend(QueueHandle_t, const void *, TickType_t) { return pdTRUE; }
inline BaseType_t xQueueOverwrite(QueueHandle_t, const void *) { return pdTRUE; }
inline BaseType_t xQueueReceive(QueueHandle_t, void *, TickType_t) { return pdFALSE; }
inline UBaseType_t uxQueueSpacesAvailable(QueueHandle_t) { return 1; }
// task WDT
typedef struct { uint32_t timeout_ms; uint32_t idle_core_mask; bool trigger_panic; } esp_task_wdt_config_t;
inline esp_err_t esp_task_wdt_add_user(const char *, esp_task_wdt_user_handle_t *h) { if (h) *h = nullptr; return ESP_OK; }
inline esp_err_t esp_task_wdt_delete_user(esp_task_wdt_user_handle_t) { return ESP_OK; }
inline esp_err_t esp_task_wdt_reset_user(esp_task_wdt_user_handle_t) { return ESP_OK; }
inline esp_err_t esp_task_wdt_reconfigure(const esp_task_wdt_config_t *) { return ESP_OK; }
inline esp_err_t esp_task_wdt_status(TaskHandle_t) { return ESP_FAIL; }
inline esp_err_t esp_task_wdt_add(TaskHandle_t) { return ESP_OK; }
inline esp_err_t esp_task_wdt_delete(TaskHandle_t) { return ESP_OK; }
// NVS: an in-memory store (hs_nvs.cpp)
typedef uint32_t nvs_handle_t;
typedef nvs_handle_t nvs_handle;
typedef enum { NVS_READONLY, NVS_READWRITE } nvs_open_mode_t;
typedef nvs_open_mode_t nvs_open_mode;
typedef struct { size_t used_entries, free_entries, available_entries, total_entries, namespace_count; } nvs_stats_t;
esp_err_t nvs_open(const char *ns, nvs_open_mode_t, nvs_handle_t *h);
esp_err_t nvs_get_blob(nvs_handle_t, const char *k, void *v, size_t *len);
esp_err_t nvs_set_blob(nvs_handle_t, const char *k, const void *v, size_t len);
esp_err_t nvs_get_str(nvs_handle_t, const char *k, char *v, size_t *len);
esp_err_t nvs_set_str(nvs_handle_t, const char *k, const char *v);
esp_err_t nvs_erase_key(nvs_handle_t, const char *k);
esp_err_t nvs_erase_all(nvs_handle_t);
inline esp_err_t nvs_commit(nvs_handle_t) { return ESP_OK; }
esp_err_t nvs_flash_erase();
inline esp_err_t nvs_flash_init() { return ESP_OK; }
inline esp_err_t nvs_get_stats(const char *, nvs_stats_t *s) { memset(s, 0, sizeof(*s)); s->total_entries = 1000; s->free_entries = 900; return ESP_OK; }
void hs_nvs_reset();
esp_err_t nvs_get_u8(nvs_handle_t, const char *k, uint8_t *v);
esp_err_t nvs_set_u8(nvs_handle_t, const char *k, uint8_t v);
esp_err_t nvs_get_u64(nvs_handle_t, const char *k, uint64_t *v);
esp_err_t nvs_set_u64(nvs_handle_t, const char *k, uint64_t v);
// time
#include <ctime>
inline bool getLocalTime(struct tm *t, uint32_t = 5000) { memset(t, 0, sizeof(*t)); return false; }
// IP / network
enum IPType { IPv4, IPv6 };
class IPAddress {
 public:
  uint8_t b[16] = {0};
  IPType type = IPv4;
  IPAddress() {}
  IPAddress(uint8_t a, uint8_t b1, uint8_t c, uint8_t d) { b[0] = a; b[1] = b1; b[2] = c; b[3] = d; }
  IPAddress(IPType t) : type(t) {}
  IPAddress(IPType t, const uint8_t *a, uint8_t = 0) : type(t) { if (a) memcpy(b, a, t == IPv6 ? 16 : 4); }
  String toString(bool = false) const {
    char s[64];
    if (type == IPv4) snprintf(s, sizeof(s), "%u.%u.%u.%u", b[0], b[1], b[2], b[3]);
    else snprintf(s, sizeof(s), "::");
    return String(s);
  }
  operator uint32_t() const { uint32_t v; memcpy(&v, b, 4); return v; }
};
typedef struct { uint32_t addr[4]; uint8_t zone; } esp_ip6_addr_t;
typedef enum { ESP_IP6_ADDR_IS_UNKNOWN, ESP_IP6_ADDR_IS_GLOBAL, ESP_IP6_ADDR_IS_LINK_LOCAL, ESP_IP6_ADDR_IS_SITE_LOCAL, ESP_IP6_ADDR_IS_UNIQUE_LOCAL, ESP_IP6_ADDR_IS_IPV4_MAPPED_IPV6 } esp_ip6_addr_type_t;
typedef void esp_netif_t;
inline int esp_netif_get_all_ip6(esp_netif_t *, esp_ip6_addr_t *) { return 0; }
inline esp_ip6_addr_type_t esp_netif_ip6_get_addr_type(esp_ip6_addr_t *) { return ESP_IP6_ADDR_IS_UNKNOWN; }
class NetworkInterface {
 public:
  esp_netif_t *netif() { return nullptr; }
  IPAddress localIP() { return IPAddress(192, 168, 1, 50); }
  IPAddress gatewayIP() { return IPAddress(192, 168, 1, 1); }
};
typedef enum {
  ARDUINO_EVENT_NONE, ARDUINO_EVENT_ETH_START, ARDUINO_EVENT_ETH_CONNECTED, ARDUINO_EVENT_ETH_DISCONNECTED, ARDUINO_EVENT_ETH_GOT_IP, ARDUINO_EVENT_ETH_GOT_IP6,
  ARDUINO_EVENT_WIFI_SCAN_DONE, ARDUINO_EVENT_WIFI_STA_CONNECTED, ARDUINO_EVENT_WIFI_STA_DISCONNECTED, ARDUINO_EVENT_WIFI_STA_GOT_IP, ARDUINO_EVENT_WIFI_STA_GOT_IP6
} arduino_event_id_t;
typedef struct { struct { struct { uint32_t addr; } ip, netmask, gw; } ip_info; } hs_got_ip_t;
typedef struct { struct { esp_ip6_addr_t ip; } ip6_info; } hs_got_ip6_t;
typedef struct { uint8_t ssid[33]; uint8_t ssid_len; uint8_t bssid[6]; uint8_t channel; uint8_t authmode; } hs_sta_connected_t;
typedef struct { uint8_t ssid[33]; uint8_t ssid_len; uint8_t bssid[6]; uint8_t reason; int8_t rssi; } hs_sta_disconnected_t;
typedef union { hs_got_ip_t got_ip; hs_got_ip6_t got_ip6; hs_sta_connected_t wifi_sta_connected; hs_sta_disconnected_t wifi_sta_disconnected; } arduino_event_info_t;
typedef struct { arduino_event_id_t event_id; arduino_event_info_t event_info; } arduino_event_t;
struct NetworkManager {
  int onEvent(std::function<void(arduino_event_t *)>) { return 0; }
  int onEvent(std::function<void(arduino_event_id_t)>, arduino_event_id_t) { return 0; }
  String macAddress() { return String("02:00:00:00:00:01"); }
  const char *eventName(arduino_event_id_t) { return "event"; }
};
extern NetworkManager Network;
typedef enum { WIFI_OFF = 0, WIFI_STA = 1, WIFI_AP = 2, WIFI_AP_STA = 3 } wifi_mode_t;
typedef enum { WL_IDLE_STATUS = 0, WL_NO_SSID_AVAIL, WL_SCAN_COMPLETED, WL_CONNECTED, WL_CONNECT_FAILED, WL_CONNECTION_LOST, WL_DISCONNECTED } wl_status_t;
typedef enum { WIFI_IF_STA = 0, WIFI_IF_AP = 1 } wifi_interface_t;
typedef enum { WIFI_SECOND_CHAN_NONE = 0 } wifi_second_chan_t;
typedef enum { WIFI_AUTH_OPEN, WIFI_AUTH_WEP, WIFI_AUTH_WPA_PSK, WIFI_AUTH_WPA2_PSK, WIFI_AUTH_WPA_WPA2_PSK, WIFI_AUTH_WPA2_ENTERPRISE, WIFI_AUTH_WPA3_PSK, WIFI_AUTH_WPA2_WPA3_PSK, WIFI_AUTH_WAPI_PSK } wifi_auth_mode_t;
typedef enum { WIFI_FAST_SCAN, WIFI_ALL_CHANNEL_SCAN } wifi_scan_method_t;
typedef enum { WIFI_CONNECT_AP_BY_SIGNAL, WIFI_CONNECT_AP_BY_SECURITY } wifi_sort_method_t;
typedef union { struct { uint8_t ssid[32]; uint8_t password[64]; uint8_t ssid_len; uint8_t channel; int authmode; uint8_t ssid_hidden; uint8_t max_connection; } ap; } wifi_config_t;
inline esp_err_t esp_wifi_get_config(wifi_interface_t, wifi_config_t *c) { memset(c, 0, sizeof(*c)); return ESP_OK; }
inline esp_err_t esp_wifi_set_config(wifi_interface_t, wifi_config_t *) { return ESP_OK; }
inline esp_err_t esp_wifi_get_channel(uint8_t *p, wifi_second_chan_t *s) { *p = 1; *s = WIFI_SECOND_CHAN_NONE; return ESP_OK; }
inline esp_err_t esp_wifi_set_channel(uint8_t, wifi_second_chan_t) { return ESP_OK; }
// what WiFi.status() reports; WL_CONNECTED unless a harness sets it (ap_portal does, per input)
extern wl_status_t hs_wifi_status;
class WiFiSTAClass : public NetworkInterface {
 public:
  NetworkInterface STA;
  wl_status_t begin(const char *, const char * = nullptr) { return WL_DISCONNECTED; }
  bool mode(wifi_mode_t) { return true; }
  wifi_mode_t getMode() { return WIFI_STA; }
  wl_status_t status() { return hs_wifi_status; }
  bool disconnect(bool = false, bool = false) { return true; }
  String SSID() { return String("host"); }
  String SSID(int) { return String("host"); }
  int32_t RSSI() { return -40; }
  int32_t RSSI(int) { return -40; }
  String BSSIDstr() { return String("02:00:00:00:00:02"); }
  String BSSIDstr(int) { return String("02:00:00:00:00:02"); }
  String macAddress() { return String("02:00:00:00:00:01"); }
  String softAPmacAddress() { return String("02:00:00:00:00:03"); }
  bool softAP(const char *, const char * = nullptr, int = 1, int = 0, int = 4) { return true; }
  bool softAPdisconnect(bool = false) { return true; }
  template <class... A> int16_t scanNetworks(A...) { return 0; }
  int16_t scanComplete() { return 0; }
  void scanDelete() {}
  wifi_auth_mode_t encryptionType(int) { return WIFI_AUTH_OPEN; }
  void setAutoReconnect(bool) {}
  void persistent(bool) {}
  void setScanMethod(wifi_scan_method_t) {}
  void setSortMethod(wifi_sort_method_t) {}
  int getBand() { return 1; }
};
extern WiFiSTAClass WiFi;
class ETHClass : public NetworkInterface {};
extern ETHClass ETH;
struct MDNSResponder {
  bool begin(const char *) { return true; }
  void end() {}
  void setInstanceName(const char *) {}
  bool addService(const char *, const char *, uint16_t) { return true; }
};
extern MDNSResponder MDNS;
inline esp_err_t mdns_service_txt_item_set(const char *, const char *, const char *, const char *) { return ESP_OK; }
// TCP client: reads come from an in-memory buffer the harness fills; writes are kept for inspection
class NetworkClient {
 public:
  std::shared_ptr<std::string> rx = std::make_shared<std::string>();
  std::shared_ptr<size_t> rxPos = std::make_shared<size_t>(0);
  std::shared_ptr<std::string> tx = std::make_shared<std::string>();
  std::shared_ptr<bool> open = std::make_shared<bool>(false);
  int available() { return (int)(rx->size() - *rxPos); }
  int read() { return available() > 0 ? (uint8_t)(*rx)[(*rxPos)++] : -1; }
  int read(uint8_t *b, size_t n) {
    size_t k = std::min(n, (size_t)std::max(0, available()));
    memcpy(b, rx->data() + *rxPos, k);
    *rxPos += k;
    return (int)k;
  }
  size_t write(const uint8_t *b, size_t n) { tx->append((const char *)b, n); return n; }
  size_t write(uint8_t c) { tx->push_back((char)c); return 1; }
  size_t write(const char *b, size_t n) { tx->append(b, n); return n; }
  NetworkClient &operator=(int) { *this = NetworkClient(); return *this; }
  NetworkClient() {}
  NetworkClient(const NetworkClient &) = default;
  NetworkClient &operator=(const NetworkClient &) = default;
  template <class T> size_t print(const T &v) { std::string s = hs_to_str(v); tx->append(s); return s.size(); }
  template <class T> size_t println(const T &v) { size_t n = print(v); tx->append("\r\n"); return n + 2; }
  void stop() { *open = false; }
  uint8_t connected() { return *open; }
  explicit operator bool() const { return *open; }
  int fd() const { return 3; }
  IPAddress remoteIP() const { return IPAddress(192, 168, 1, 2); }
  uint16_t remotePort() const { return 5000; }
  void setNoDelay(bool) {}
  void setTimeout(uint32_t) {}
};
typedef NetworkClient WiFiClient;
// the next connection NetworkServer::accept() hands to HomeSpan (set by the harness)
extern NetworkClient *hs_pending_client;
class NetworkServer {
 public:
  NetworkServer(uint16_t = 80, uint8_t = 4) {}
  void begin(uint16_t = 0) {}
  NetworkClient accept() {
    NetworkClient c;
    if (hs_pending_client) { c = *hs_pending_client; hs_pending_client = nullptr; }
    return c;
  }
  bool hasClient() { return hs_pending_client != nullptr; }
  NetworkClient available() { return NetworkClient(); }
  void setNoDelay(bool) {}
  void end() {}
};
typedef NetworkServer WiFiServer;
class DNSServer {
 public:
  bool start(uint16_t, const char *, const IPAddress &) { return true; }
  void processNextRequest() {}
  void stop() {}
};
// ESP
struct EspClass {
  [[noreturn]] void restart() { fprintf(stderr, "ESP.restart() called\n"); abort(); }
  const char *getChipModel() { return "host"; }
  uint8_t getChipRevision() { return 0; }
  uint8_t getChipCores() { return 1; }
  uint32_t getFlashChipSize() { return 4 << 20; }
  uint32_t getFreeHeap() { return 100000; }
};
extern EspClass ESP;
// OTA
typedef enum { OTA_AUTH_ERROR, OTA_BEGIN_ERROR, OTA_CONNECT_ERROR, OTA_RECEIVE_ERROR, OTA_END_ERROR } ota_error_t;
#define U_FLASH 0
struct ArduinoOTAClass {
  typedef std::function<void(void)> THandlerFunction;
  ArduinoOTAClass &setHostname(const char *) { return *this; }
  ArduinoOTAClass &setPasswordHash(const char *) { return *this; }
  ArduinoOTAClass &onStart(THandlerFunction) { return *this; }
  ArduinoOTAClass &onEnd(THandlerFunction) { return *this; }
  ArduinoOTAClass &onProgress(std::function<void(unsigned int, unsigned int)>) { return *this; }
  ArduinoOTAClass &onError(std::function<void(ota_error_t)>) { return *this; }
  void begin() {}
  void handle() {}
  int getCommand() { return U_FLASH; }
};
extern ArduinoOTAClass ArduinoOTA;
class MD5Builder {
  std::string data;
 public:
  void begin() { data.clear(); }
  void add(const char *s) { data += s; }
  void add(const String &s) { data += s; }
  void calculate() {}
  void getChars(char *out) { snprintf(out, 33, "%032x", (unsigned)std::hash<std::string>{}(data)); }
};
typedef struct { char label[17]; uint32_t address, size; void *flash_chip; int type, subtype; } esp_partition_t;
typedef void *esp_partition_iterator_t;
typedef enum { ESP_PARTITION_TYPE_ANY = 0xff } esp_partition_type_t;
typedef enum { ESP_PARTITION_SUBTYPE_ANY = 0xff } esp_partition_subtype_t;
typedef enum { ESP_OTA_IMG_NEW, ESP_OTA_IMG_PENDING_VERIFY, ESP_OTA_IMG_VALID, ESP_OTA_IMG_INVALID, ESP_OTA_IMG_ABORTED, ESP_OTA_IMG_UNDEFINED } esp_ota_img_states_t;
const esp_partition_t *esp_ota_get_running_partition();
const esp_partition_t *esp_ota_get_next_update_partition(const esp_partition_t *);
inline esp_err_t esp_ota_get_state_partition(const esp_partition_t *, esp_ota_img_states_t *s) { *s = ESP_OTA_IMG_VALID; return ESP_OK; }
inline esp_err_t esp_ota_mark_app_valid_cancel_rollback() { return ESP_OK; }
inline esp_err_t esp_ota_mark_app_invalid_rollback_and_reboot() { abort(); }
inline esp_partition_iterator_t esp_partition_find(int, int, const char *) { return nullptr; }
inline const esp_partition_t *esp_partition_get(esp_partition_iterator_t) { return nullptr; }
inline esp_partition_iterator_t esp_partition_next(esp_partition_iterator_t) { return nullptr; }
inline void esp_partition_iterator_release(esp_partition_iterator_t) {}
inline esp_err_t esp_partition_read(const esp_partition_t *, size_t, void *d, size_t n) { memset(d, 0, n); return ESP_OK; }
inline esp_err_t esp_flash_get_physical_size(void *, uint32_t *s) { *s = 4 << 20; return ESP_OK; }
typedef struct { uint8_t magic; uint8_t pad[23]; } esp_image_header_t;
typedef struct { uint32_t load_addr, data_len; } esp_image_segment_header_t;
typedef struct { uint32_t magic_word; uint32_t secure_version; uint32_t reserv1[2]; char version[32]; char project_name[32]; char time[16]; char date[16]; char idf_ver[32]; uint8_t app_elf_sha256[32]; uint32_t reserv2[20]; } esp_app_desc_t;
// ESP-NOW
#define ESP_NOW_ETH_ALEN 6
#define ESP_NOW_KEY_LEN 16
typedef struct { uint8_t peer_addr[6]; uint8_t lmk[16]; uint8_t channel; wifi_interface_t ifidx; bool encrypt; void *priv; } esp_now_peer_info_t;
typedef struct { uint8_t *src_addr; uint8_t *des_addr; void *rx_ctrl; } esp_now_recv_info_t;
typedef esp_now_recv_info_t esp_now_recv_info;
typedef struct { uint8_t *src_addr; uint8_t *des_addr; } esp_now_send_info_t;
typedef enum { ESP_NOW_SEND_SUCCESS = 0, ESP_NOW_SEND_FAIL } esp_now_send_status_t;
inline esp_err_t esp_now_init() { return ESP_OK; }
inline esp_err_t esp_now_set_pmk(const uint8_t *) { return ESP_OK; }
template <class F> esp_err_t esp_now_register_recv_cb(F) { return ESP_OK; }
template <class F> esp_err_t esp_now_register_send_cb(F) { return ESP_OK; }
inline esp_err_t esp_now_add_peer(const esp_now_peer_info_t *) { return ESP_OK; }
inline bool esp_now_is_peer_exist(const uint8_t *) { return true; }
inline esp_err_t esp_now_send(const uint8_t *, const uint8_t *, size_t) { return ESP_OK; }
#define LWIP_SOCKET_OFFSET 3
#define SOC_RMT_TX_CANDIDATES_PER_GROUP 4
#define SOC_RMT_MEM_WORDS_PER_CHANNEL 64
inline void configTzTime(const char *, const char *, const char * = nullptr, const char * = nullptr) {}
struct UpdateClass { bool abort() { return true; } };
extern UpdateClass Update;

#ifdef MINICONSOLE_TFT114
#include "RomUpload.h"
#include "Cartridge.h"
#if defined(MINICONSOLE_ENABLE_SNES) && !defined(MINICONSOLE_LEGACY_DOOM)
#include "SnesCartridge.h"
#endif
#include <esp_event.h>
#include <esp_heap_caps.h>
#include <esp_http_server.h>
#include <esp_mac.h>
#include <esp_netif.h>
#include <esp_random.h>
#include <esp_wifi.h>
#include <stdio.h>

namespace RomUpload {
namespace {
httpd_handle_t server;
esp_netif_t *accessPoint;
bool wifiInitialized, snesMode;
char ssid[23], pass[11];

// The browser decompresses the upload UI, keeping it out of controller RAM.
#include "UploadPage.h"

esp_err_t indexPage(httpd_req_t *request) {
  httpd_resp_set_type(request, "text/html; charset=utf-8");
  httpd_resp_set_hdr(request, "Cache-Control", "no-store");
  if (snesMode && !strchr(request->uri, '?')) {
    httpd_resp_set_status(request, "302 Found");
    httpd_resp_set_hdr(request, "Location", "/?snes");
    return httpd_resp_send(request, nullptr, 0);
  }
  httpd_resp_set_hdr(request, "Content-Encoding", "gzip");
  return httpd_resp_send(request, reinterpret_cast<const char *>(Page), sizeof(Page));
}
esp_err_t reply(httpd_req_t *request, const char *code, const char *message) {
  httpd_resp_set_status(request, code);
  httpd_resp_set_type(request, "text/plain; charset=utf-8");
  return httpd_resp_sendstr(request, message);
}
esp_err_t acceptRom(httpd_req_t *request) {
  char upload[2];
  if (httpd_req_get_hdr_value_str(request, "X-ROM-Upload", upload, sizeof(upload)) != ESP_OK ||
      upload[0] != '1') return reply(request, "403 Forbidden", "Use the console upload page.");
  size_t bytes = request->content_len;
#if defined(MINICONSOLE_ENABLE_SNES) && !defined(MINICONSOLE_LEGACY_DOOM)
  if (snesMode) {
    const char *error = SnesCartridge::install(bytes, [](void *context, uint8_t *out, size_t count) {
      return httpd_req_recv(static_cast<httpd_req_t *>(context), reinterpret_cast<char *>(out), count);
    }, request);
    return error ? reply(request, "400 Bad Request", error) :
      reply(request, "200 OK", "SNES ROM installed. Press B on the console, then choose Play.");
  }
#endif
  if (bytes < 32768 || bytes > Cartridge::Limit)
    return reply(request, "400 Bad Request", "Choose a ROM between 32 and 512 KiB.");
  auto *data = static_cast<uint8_t *>(heap_caps_malloc(bytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
  if (!data) return reply(request, "503 Busy", "There is not enough RAM. Close and reopen the uploader.");
  size_t received = 0;
  while (received < bytes) {
    int count = httpd_req_recv(request, reinterpret_cast<char *>(data + received), bytes - received);
    if (count <= 0) {
      free(data);
      return reply(request, "408 Request Timeout", "Upload interrupted. Try again.");
    }
    received += size_t(count);
  }
  const char *error = Cartridge::install(data, bytes);
  free(data);
  return error ? reply(request, "400 Bad Request", error) :
    reply(request, "200 OK", "ROM installed. Press B on the console, then choose Play.");
}
}

const char *network() { return ssid; }
const char *password() { return pass; }

bool start(bool snes) {
  if (server) return snesMode == snes;
  snesMode = snes;
  esp_err_t error = esp_netif_init();
  if (error != ESP_OK && error != ESP_ERR_INVALID_STATE) return false;
  error = esp_event_loop_create_default();
  if (error != ESP_OK && error != ESP_ERR_INVALID_STATE) return false;
  accessPoint = esp_netif_create_default_wifi_ap();
  if (!accessPoint) return false;
  wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
  init.nvs_enable = false;
  init.static_rx_buf_num = 4;
  init.dynamic_rx_buf_num = 8;
  if (esp_wifi_init(&init) != ESP_OK) { stop(); return false; }
  wifiInitialized = true;

  uint8_t mac[6];
  esp_read_mac(mac, ESP_MAC_WIFI_SOFTAP);
  snprintf(ssid, sizeof(ssid), "PocketArcade-%02X%02X", mac[4], mac[5]);
  snprintf(pass, sizeof(pass), "%08lu", (unsigned long)(esp_random() % 100000000));
  wifi_config_t config{};
  snprintf(reinterpret_cast<char *>(config.ap.ssid), sizeof(config.ap.ssid), "%s", ssid);
  snprintf(reinterpret_cast<char *>(config.ap.password), sizeof(config.ap.password), "%s", pass);
  config.ap.channel = 6;
  config.ap.authmode = WIFI_AUTH_WPA2_PSK;
  config.ap.max_connection = 2;
  if (esp_wifi_set_storage(WIFI_STORAGE_RAM) != ESP_OK || esp_wifi_set_mode(WIFI_MODE_AP) != ESP_OK ||
      esp_wifi_set_config(WIFI_IF_AP, &config) != ESP_OK || esp_wifi_start() != ESP_OK) {
    stop();
    return false;
  }
  httpd_config_t http = HTTPD_DEFAULT_CONFIG();
  http.stack_size = 6144;
  http.recv_wait_timeout = 3;
  http.send_wait_timeout = 3;
  http.max_open_sockets = 3;
  const httpd_uri_t root{"/", HTTP_GET, indexPage, nullptr};
  const httpd_uri_t rom{"/rom", HTTP_POST, acceptRom, nullptr};
  if (httpd_start(&server, &http) != ESP_OK ||
      httpd_register_uri_handler(server, &root) != ESP_OK ||
      httpd_register_uri_handler(server, &rom) != ESP_OK) {
    stop();
    return false;
  }
  return true;
}

void stop() {
  if (server) { httpd_stop(server); server = nullptr; }
  if (wifiInitialized) { esp_wifi_stop(); esp_wifi_deinit(); wifiInitialized = false; }
  if (accessPoint) { esp_netif_destroy_default_wifi(accessPoint); accessPoint = nullptr; }
}
}
#endif

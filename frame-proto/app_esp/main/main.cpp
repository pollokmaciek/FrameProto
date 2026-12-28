#include "app.hpp"
#include "credentials.hpp"
#include "tcp_server.hpp"
#include "wifi.hpp"

#include <cstdio>
#include <nvs_flash.h>

static mp::Wifi s_wifi;
static mp::TcpServer s_tcp;
static mp::App s_app;

static int init_nvs() {
  esp_err_t ret = nvs_flash_init();
  if (ret == ESP_ERR_NVS_NO_FREE_PAGES ||
      ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
    nvs_flash_erase();
    ret = nvs_flash_init();
  }
  if (ret != ESP_OK) {
    return -1;
  }
  return 0;
}

static int init_wifi() {
  mp::WifiConfig cfg{};
  std::snprintf(cfg.ssid.data(), cfg.ssid.size(), "%s", kWifiSsid);
  std::snprintf(cfg.password.data(), cfg.password.size(), "%s", kWifiPassword);
  cfg.on_event = &mp::App::on_wifi_event;
  cfg.user_ctx = &s_app;
  if (s_wifi.init(cfg) == mp::WifiError::Ok) {
    return 0;
  }
  return -1;
}

static int init_tcp_server() {
  mp::TcpServerConfig cfg;
  if (s_tcp.init(cfg) == mp::TcpServerError::Ok) {
    return 0;
  }
  return -1;
}

static int init_app() {
  mp::AppConfig cfg = {
      .wifi = s_wifi,
      .tcp = s_tcp,
  };
  if (s_app.init(cfg) == mp::AppError::Ok) {
    return 0;
  }
  return -1;
}

extern "C" void app_main(void) {
  if (init_nvs() || init_wifi() || init_tcp_server() || init_app()) {
    return;
  }
  if (s_app.start() != mp::AppError::Ok) {
    return;
  }
}

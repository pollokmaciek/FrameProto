#include "wifi/wifi.hpp"
#include <cstdio>

static mp::Wifi s_wifi;

static int init_wifi() {
  mp::WifiConfig cfg{};
  std::snprintf(cfg.ssid.data(), cfg.ssid.size(), "%s", "SSID");
  std::snprintf(cfg.password.data(), cfg.password.size(), "%s", "PASS");
  cfg.on_event = nullptr;
  cfg.user_ctx = nullptr;
  if (s_wifi.init(cfg) == mp::WifiError::Ok) {
    return 0;
  }
  return -1;
}


void app_main(void)
{
    int err = init_wifi();
}

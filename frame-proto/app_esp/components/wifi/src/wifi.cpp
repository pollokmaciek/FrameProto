/**
 * @file wifi.cpp
 */
#include "wifi.hpp"

namespace mp {



void Wifi::post_event(WifiEvent evt, const WifiEventData &data) const {
  if (m_cfg.on_event) {
    m_cfg.on_event(m_cfg.user_ctx, evt, data);
  }
}

void Wifi::handle_event() {
  
}

WifiError Wifi::init(const WifiConfig &cfg) {

  if (!storage) {
    return WifiError::InvalidArg;
  }
  if (cfg->ssid[0] == '\0') {
    return WifiError::InvalidArg;
  }
  
  return WifiError::Ok;
}

WifiError Wifi::deinit(){return WifiError::Ok;}

WifiError Wifi::start() {return WifiError::Ok;}

WifiError Wifi::stop() {return WifiError::Ok;}

} /* namespace mp */


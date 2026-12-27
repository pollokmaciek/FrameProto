/**
 * @file wifi.cpp
 */
#include "wifi.hpp"

namespace mp {

Wifi::~Wifi() {
  deinit();
}

void Wifi::event_handler_trampoline(void* arg,
                                    esp_event_base_t event_base,
                                    std::int32_t event_id,
                                    void* event_data) {
  auto *self = static_cast<Wifi *>(arg);
  if (!self) {
    return;
  }
  self->handle_event(event_base, event_id, event_data);
}

void Wifi::post_event(WifiEvent evt, const WifiEventData &data) const {
  if (m_cfg.on_event) {
    m_cfg.on_event(m_cfg.user_ctx, evt, data);
  }
}

void Wifi::handle_event(esp_event_base_t event_base,
                                    std::int32_t event_id,
                                    void* event_data) {
  
}


int Wifi::cleanup_initialized(bool after_init) {
  if (m_wifi_handler) {
    esp_event_handler_instance_unregister(WIFI_EVENT, ESP_EVENT_ANY_ID, m_wifi_handler);
    m_wifi_handler = nullptr;
  }
  if (m_ip_handler) {
    esp_event_handler_instance_unregister(IP_EVENT, ESP_EVENT_ANY_ID, m_ip_handler);
    m_ip_handler = nullptr;
  }
  if (after_init) {
    esp_wifi_deinit();
  }
  if (m_netif) {
    esp_netif_destroy(m_netif);
    m_netif = nullptr;
  }
  return 0;
}

WifiError Wifi::init(const WifiConfig &cfg) {

  if (is_initialized() || is_started()) {
    return WifiError::Failed;
  }

  const std::size_t ssid_len = std::strnlen(cfg.ssid.data(), cfg.ssid.size());
  const std::size_t pass_len = std::strnlen(cfg.password.data(), cfg.password.size());
  if (ssid_len == 0 || ssid_len > kWifiMaxSsidLen || pass_len > kWifiCredentialsMaxLen) {
    return WifiError::InvalidArg;
  }

  m_cfg = cfg;
  m_cfg.ssid[ssid_len] = '\0';
  m_cfg.password[pass_len] = '\0';

  m_diag = {};
  m_mask = 0;
  m_ip_str.fill('\0');


  if (esp_netif_init() != ESP_OK) {
    return WifiError::Failed;
  }
  if (esp_event_loop_create_default() != ESP_OK) {
    return WifiError::Failed;
  }

  m_netif = esp_netif_create_default_wifi_sta();
  if (!m_netif) {
    return WifiError::Failed;
  }

  wifi_init_config_t init_cfg = WIFI_INIT_CONFIG_DEFAULT();
  if (esp_wifi_init(&init_cfg) != ESP_OK) {
    cleanup_initialized(false);
    return WifiError::Failed;
  }

  if (esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID,
                                          &Wifi::event_handler_trampoline, this,
                                          &m_wifi_handler) != ESP_OK) {
    cleanup_initialized(true);
    return WifiError::Failed;
  }

  if (esp_event_handler_instance_register(IP_EVENT, ESP_EVENT_ANY_ID,
                                            &Wifi::event_handler_trampoline, this,
                                            &m_ip_handler) != ESP_OK) {
    cleanup_initialized(true);
    return WifiError::Failed;
  }

  wifi_config_t wifi_config{};
  std::memcpy(wifi_config.sta.ssid, m_cfg.ssid.data(), ssid_len);
  std::memcpy(wifi_config.sta.password, m_cfg.password.data(), pass_len);
  wifi_config.sta.threshold.authmode = WIFI_AUTH_WPA2_PSK;
  wifi_config.sta.pmf_cfg.capable = true;
  wifi_config.sta.pmf_cfg.required = false;
  if (esp_wifi_set_config(WIFI_IF_STA, &wifi_config) != ESP_OK) {
    return WifiError::Failed;
  }

  m_mask |= kWifiInitializedBit;
  m_state = WifiStateIdle::Idle;
  
  return WifiError::Ok;
}

WifiError Wifi::deinit() {
  if (is_started()) {
    stop();
  }
  if (is_initialized() || m_netif || m_wifi_handler || m_ip_handler) {
    cleanup_initialized(is_initialized());
  }

  m_cfg = {} m_diag = {};
  m_mask = 0;
  m_ip_str.fill('\0');
  m_state = WifiState::Init;

  return WifiError::Ok;
}

WifiError Wifi::start() {
  if (!is_initialized()) {
    return WifiError::Failed;
  }
  if (is_started()) {
    return WifiError::Ok;
  }

  if (esp_wifi_set_mode(kWifiMode) != ESP_OK) {
    return WifiError::Failed;
  }

  if (esp_wifi_set_ps(kWifiPsType) != ESP_OK) {
    return WifiError::Failed;
  }

  m_diag.reconnect_cnt = 0;
  m_state = WifiState::Connecting;
  m_mask |= kWifiStartedBit;

  if (esp_wifi_start() != ESP_OK) {
    m_mask &= static_cast<std::uint8_t>(~kWifiStartedBit);
    m_state = WifiState::Idle;
    return WifiError::Failed;
  }

  return WifiError::Ok;
}


WifiError Wifi::stop() {
  if (!is_started()) {
    if (m_state != WifiState::Init) {
      m_state = WifiState::Idle;
    }
    return WifiError::Ok;
  }

  m_mask &= static_cast<std::uint8_t>(~kWifiStartedBit);
  m_state = WifiState::Idle;
  m_diag.reconnect_cnt = 0;
  m_ip_str.fill('\0');

  const err = esp_wifi_stop();
  if (err != ESP_OK && err != ESP_ERR_WIFI_NOT_STARTED) {
    return WifiError::Failed;
  }
  return WifiError::Ok;
}
} /* namespace mp */


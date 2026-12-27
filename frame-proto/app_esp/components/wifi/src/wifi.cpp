/**
 * @file wifi.cpp
 */
#include "wifi.hpp"

#include <cstdio>
#include <cstring>
#include <algorithm>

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

void Wifi::emit_event(WifiEvent evt, const WifiEventData &data) const {
  if (m_cfg.on_event) {
    m_cfg.on_event(m_cfg.user_ctx, evt, data);
  }
}

void Wifi::handle_event(esp_event_base_t event_base,
                                    std::int32_t event_id,
                                    void* event_data) {

  if (event_base == WIFI_EVENT) {
    switch (event_id) {
      case WIFI_EVENT_STA_START:
        m_state = WifiState::Connecting;
        ++m_diag.connect_cnt;
        esp_wifi_connect();
        emit_event(WifiEvent::Connecting);
        WIFI_LOGI("sta start, connecting to %s", m_cfg.ssid.data());
        break;

      case WIFI_EVENT_STA_CONNECTED:
        m_retry = 0;
        m_state = WifiState::Connected;
        emit_event(WifiEvent::Connected);
        WIFI_LOGI("sta connected");
        break;

      case WIFI_EVENT_STA_DISCONNECTED: {
        m_state = WifiState::Disconnected;
        ++m_diag.disconnect_cnt;

        const auto* e = static_cast<const wifi_event_sta_disconnected_t*>(event_data);
        const WifiEventData disc_data{.ip_addr = 0, .reason = e ? e->reason : 0};
        emit_event(WifiEvent::Disconnected, disc_data);

        if (!is_started()) {
          m_state = WifiState::Idle;
          break;
        }

        WIFI_LOGW("sta disconnected, retry %u/%u", m_retry, kWifiMaxRetry);
        if (kWifiAutoReconnect && m_retry < kWifiMaxRetry) {
          ++m_retry;
          ++m_diag.reconnect_cnt;
          esp_wifi_connect();
        } else {
          m_state = WifiState::Error;
          emit_event(WifiEvent::Fail);
          WIFI_LOGE("sta fail, max retry reached");
        }
        break;
      }

      default:
        break;
    }
    return;
  }

  if (event_base == IP_EVENT) {
    switch (event_id) {
      case IP_EVENT_STA_GOT_IP: {
        const auto* event = static_cast<const ip_event_got_ip_t*>(event_data);
        if (!event) {
          break;
        }
        m_retry = 0;
        m_state = WifiState::ConnectedAndGotIp;
        ++m_diag.got_ip_cnt;
        std::snprintf(m_ip_str.data(), m_ip_str.size(), IPSTR,
                      IP2STR(&event->ip_info.ip));

        const WifiEventData ip_data{.ip_addr = event->ip_info.ip.addr, .reason = 0};
        emit_event(WifiEvent::GotIp, ip_data);
        WIFI_LOGI("got ip: %s", m_ip_str.data());
        break;
      }

      case IP_EVENT_STA_LOST_IP:
        m_state = WifiState::Disconnected;
        m_ip_str.fill('\0');
        emit_event(WifiEvent::LostIp);
        WIFI_LOGW("lost ip");
        break;

      default:
        break;
    }
  }
}


void Wifi::cleanup_initialized(bool after_init) {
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
}

WifiError Wifi::init(const WifiConfig& cfg) {
  if (is_initialized() || is_started()) {
    return WifiError::Failed;
  }

 const std::size_t ssid_len = static_cast<std::size_t>(
    std::ranges::find(cfg.ssid, '\0') - cfg.ssid.begin());
const std::size_t pass_len = static_cast<std::size_t>(
    std::ranges::find(cfg.password, '\0') - cfg.password.begin());
  if (ssid_len == 0 || ssid_len > kWifiMaxSsidLen || pass_len > kWifiMaxPasswordLen) {
    return WifiError::InvalidArg;
  }

  m_cfg = cfg;
  m_cfg.ssid[ssid_len] = '\0';
  m_cfg.password[pass_len] = '\0';

  m_diag = {};
  m_retry = 0;
  m_mask = 0;
  m_ip_str.fill('\0');

  esp_err_t err = esp_netif_init();
  if (err != ESP_OK && err != ESP_ERR_INVALID_STATE) {
    return WifiError::Failed;
  }

  err = esp_event_loop_create_default();
  if (err != ESP_OK && err != ESP_ERR_INVALID_STATE) {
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
                                          &m_wifi_handler) != ESP_OK ||
      esp_event_handler_instance_register(IP_EVENT, ESP_EVENT_ANY_ID,
                                          &Wifi::event_handler_trampoline, this,
                                          &m_ip_handler) != ESP_OK) {
    cleanup_initialized(true);
    return WifiError::Failed;
  }

  if (esp_wifi_set_mode(kWifiMode) != ESP_OK) {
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
    cleanup_initialized(true);
    return WifiError::Failed;
  }

  m_mask |= kWifiInitializedBit;
  m_state = WifiState::Idle;
  return WifiError::Ok;
}

WifiError Wifi::deinit() {
  if (is_started()) {
    stop();
  }
  if (is_initialized() || m_netif || m_wifi_handler || m_ip_handler) {
    cleanup_initialized(is_initialized());
  }

  m_cfg = {};
  m_diag = {};
  m_retry = 0;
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

  if (esp_wifi_set_ps(kWifiPsType) != ESP_OK) {
    return WifiError::Failed;
  }

  m_retry = 0;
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
  m_retry = 0;
  m_ip_str.fill('\0');

  const esp_err_t err = esp_wifi_stop();
  if (err != ESP_OK && err != ESP_ERR_WIFI_NOT_STARTED) {
    return WifiError::Failed;
  }
  return WifiError::Ok;
}
} /* namespace mp */


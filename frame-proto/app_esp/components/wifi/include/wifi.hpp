/**
 * @file wifi.hpp
 */
#pragma once

#include "wifi_config.hpp"

#include <cstdint>
#include <cstddef>
#include <array>

namespace mp {

constexpr std::uint8_t kWifiMaxRetry = 5;
constexpr bool kWifiAutoReconnect = true;
constexpr std::size_t kWifiMaxPasswordLen = 64;
constexpr std::size_t kWifiMaxSsidLen = 32;
constexpr std::size_t kWifiIpStrLen = 16;


constexpr wifi_mode_t kWifiMode = WIFI_MODE_STA;
constexpr wifi_ps_type_t kWifiPsType = WIFI_PS_NONE;

constexpr std::uint8_t kWifiInitializedBit = (1U << 0);
constexpr std::uint8_t kWifiStartedBit = (1U << 1);

enum class WifiError : std::uint8_t {
  Ok = 0,
  InvalidArg,
  Failed,
};

enum class WifiEvent : std::uint8_t {
  Connecting = 0,
  Connected,
  Disconnected,
  GotIp,
  LostIp,
  Fail,
};

struct WifiEventData {
  std::uint32_t ip_addr{0};
  int reason{0};
};

using WifiEventCb = void (*)(void* ctx, WifiEvent evt, const WifiEventData& data);

struct WifiConfig {
  std::array<char, kWifiMaxSsidLen + 1> ssid;
  std::array<char, kWifiMaxPasswordLen + 1> password;
  WifiEventCb on_event{nullptr};
  void *user_ctx;
};

enum class WifiState : std::uint8_t {
  Init = 0,
  Idle,
  Connecting,
  Connected,
  ConnectedAndGotIp,
  Disconnected,
  Error,
};

struct WifiDiag {
  std::int8_t rssi {0};
  std::uint8_t connect_cnt {0};
  std::uint8_t reconnect_cnt {0};
  std::uint8_t disconnect_cnt{0};
  std::uint8_t got_ip_cnt {0};
};

class Wifi {
public:
  Wifi() = default;
  ~Wifi();

  Wifi(const Wifi&) = delete;
  Wifi& operator=(const Wifi&) = delete;
  Wifi(Wifi&&) = delete;
  Wifi& operator=(Wifi&&) = delete;

  WifiError init(const WifiConfig &cfg);
  WifiError deinit();
  WifiError start();
  WifiError stop();

  WifiState state() const { return m_state; }
  WifiDiag diag() const { return m_diag; }
  void reset_diag() { m_diag = {}; }

private:
  static bool is_initialized() const { return (m_mask & kWifiInitializedBit); }
  static bool is_started() const { return (m_mask & kWifiStartedBit); }

  static void emit_event(WifiEvent evt, const WifiEventData &data = {}) const;
  static void handle_event(esp_event_base_t event_base, std::int32_t event_id,
                    void *event_data);
  static void event_handler_trampoline(void *arg, esp_event_base_t event_base,
                                std::int32_t event_id, void *event_data);

  static int cleanup_initialized(bool after_init);
  
  WifiState m_state{WifiState::Init};
  WifiConfig m_cfg{};
  WifiDiag m_diag{};
  std::uint8_t m_mask{0};
  std::uint8_t m_retry{0};
  std::array<char, kWifiIpStrLen> m_ip_str{};

  esp_netif_t *m_netif{nullptr};
  esp_event_handler_instance_t m_wifi_handler{nullptr};
  esp_event_handler_instance_t m_ip_handler{nullptr};
};
}
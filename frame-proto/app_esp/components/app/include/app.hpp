/**
 * @file app.hpp
 */
#pragma once

#include "app_config.hpp"
#include "frame/frame_codec.hpp"
#include "frame/frame_parser.hpp"
#include "interfaces/i_transport.hpp"
#include "tcp_server.hpp"
#include "wifi.hpp"

#include <array>
#include <cstddef>
#include <cstdint>

namespace mp {

constexpr std::size_t kAppTaskStack = (1024U * 8);
constexpr UBaseType_t kAppTaskPrio = 4;
constexpr BaseType_t kAppTaskCore = 0;

constexpr std::size_t kAppQueueLen = 8;
constexpr std::uint32_t kAppPollIntervalMs = 15;
constexpr std::size_t kAppRxChunkSize = 128;
constexpr std::size_t kAppMaxRecvPerTick = 4;

enum class AppError : std::uint8_t {
  Ok = 0,
  InvalidArg,
  InvalidState,
  Fail,
};

enum class AppEventType : std::uint8_t {
  None = 0,
  WifiGotIp,
  WifiLostIp,
  WifiDisconnected,
  WifiFail,
};

struct AppEvent {
  AppEventType type{AppEventType::None};
};

struct AppConfig {
  Wifi &wifi;
  TcpServer &tcp;
};

struct AppDiag {
  std::uint32_t rx_frames{0};
  std::uint32_t tx_frames{0};
  std::uint32_t frame_errors{0};
};

class App {
public:
  App() = default;
  ~App() = default;

  App(const App &) = delete;
  App &operator=(const App &) = delete;
  App(App &&) = delete;
  App &operator=(App &&) = delete;

  AppError init(const AppConfig &cfg);
  AppError start();

  static void on_wifi_event(void *ctx, WifiEvent evt,
                            const WifiEventData &data);

  AppDiag diag() const { return m_diag; }

private:
  static void app_task(void *arg);

  void handle_event(const AppEvent &evt);
  void drain_rx(ITransport &transport);
  void handle_message(const AnyMessage &msg, ITransport &transport);
  void send_message(const Message &msg, ITransport &transport);

  Wifi *m_wifi{nullptr};
  TcpServer *m_tcp{nullptr};

  FrameParser m_parser{};
  AnyMessage m_rx_msg{};
  std::array<std::uint8_t, kAppRxChunkSize> m_rx_buf{};
  std::array<std::uint8_t, FrameCodec::kMaxFrameSize> m_tx_buf{};
  std::uint8_t m_tx_seq{0};
  AppDiag m_diag{};

  std::array<std::uint8_t, kAppQueueLen * sizeof(AppEvent)> m_queue_storage{};
  StaticQueue_t m_queue_cb{};
  QueueHandle_t m_queue{nullptr};

  std::array<StackType_t, kAppTaskStack / sizeof(StackType_t)> m_task_stack{};
  StaticTask_t m_task_tcb{};
  TaskHandle_t task_h{nullptr};
};

} // namespace mp

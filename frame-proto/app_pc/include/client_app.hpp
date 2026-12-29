/**
 * @file client_app.hpp
 */
#pragma once

#include "frame/frame_codec.hpp"
#include "frame/frame_parser.hpp"
#include "interfaces/i_logger.hpp"
#include "interfaces/i_transport.hpp"
#include "tcp_client.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace mp {

constexpr std::size_t kClientRxChunkSize = 128;
constexpr std::size_t kClientMaxRecvPerIter = 128;
constexpr std::size_t kClientLineBufSize = 128;
constexpr int kClientPollTimeoutMs = 100;

enum class ClientAppError : std::uint8_t {
  Ok = 0,
  InvalidArg,
  InvalidState,
  Fail,
};

struct ClientAppConfig {
  TcpClient &tcp;
  ILogger *logger{nullptr};
};

struct ClientAppDiag {
  std::uint32_t frames_tx{0};
  std::uint32_t frames_rx{0};
  std::uint32_t frames_err{0};
};

enum class ClientAppState {
  Init = 0,
  Idle,
  Running,
  PendingStop,
};

class ClientApp {
public:
  ClientApp() = default;
  ~ClientApp() = default;

  ClientApp(const ClientApp &) = delete;
  ClientApp &operator=(const ClientApp &) = delete;
  ClientApp(ClientApp &&) = delete;
  ClientApp &operator=(ClientApp &&) = delete;

  ClientAppError init(const ClientAppConfig &cfg);
  ClientAppError run();
  void request_stop() { m_state = ClientAppState::PendingStop; }

  ClientAppDiag diag() const { return m_diag; }
  void reset_diag() { m_diag = {}; }

private:
  void drain_rx(ITransport &transport);
  void handle_message(const AnyMessage &msg);
  void send_message(const Message &msg, ITransport &transport);

  void handle_stdin(ITransport &transport);
  void execute_command(std::string_view line, ITransport &transport);
  void log_line(LogLevel level, std::string_view tag, std::string_view message);

  TcpClient *m_tcp{nullptr};
  ILogger *m_logger{nullptr};

  FrameParser m_parser{};
  AnyMessage m_rx_msg{};

  std::array<std::uint8_t, kClientRxChunkSize> m_rx_buf{};
  std::array<std::uint8_t, FrameCodec::kMaxFrameSize> m_tx_buf{};

  std::array<char, kClientLineBufSize> m_line_buf{};
  std::size_t m_line_len{0};

  std::uint8_t m_tx_seq{0};
  ClientAppState m_state{ClientAppState::Init};
  ClientAppDiag m_diag{};
};

} /* namespace mp */
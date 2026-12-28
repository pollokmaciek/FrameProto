/**
 * @file tcp_server.hpp
 */
#pragma once

#include "interfaces/i_transport.hpp"
#include "tcp_server_config.hpp"

#include <cstddef>
#include <cstdint>
#include <span>

namespace mp {

constexpr std::uint16_t kTcpServerPort = 7000;
constexpr std::uint16_t kTcpServerRxBuf = 1024;
constexpr std::uint32_t kTcpServerIdleTimeoutMs = 0;
constexpr std::uint16_t kTcpServerListenBacklog = 2;

enum class TcpServerError : std::uint8_t {
  Ok = 0,
  InvalidArg,
  InvalidState,
  WouldBlock,
  Fail,
};

struct TcpServerConfig {
  std::uint16_t port{kTcpServerPort};
  std::uint32_t idle_timeout_ms{kTcpServerIdleTimeoutMs};
  int listen_backlog{kTcpServerListenBacklog};
};

enum class TcpServerState : std::uint8_t {
  Init = 0,
  Idle,
  Running,
  Error,
};

struct TcpServerDiag {
  std::uint32_t client_cnt{0};
  std::uint32_t rx_bytes{0};
  std::uint32_t tx_bytes{0};
};

struct PeerConn {
  int fd{-1};
  TickType_t last_activity{0};
};

class TcpServer : public ITransport {
public:
  TcpServer() = default;
  ~TcpServer() override;

  TcpServer(const TcpServer &) = delete;
  TcpServer &operator=(const TcpServer &) = delete;
  TcpServer(TcpServer &&) = delete;
  TcpServer &operator=(TcpServer &&) = delete;

  TcpServerError init(const TcpServerConfig &cfg);
  TcpServerError deinit();
  TcpServerError start();
  TcpServerError stop();

  TcpServerError accept_client();
  void disconnect_client();

  TransportResult send(std::span<const std::uint8_t> bytes) override;
  TransportResult recv(std::span<std::uint8_t> bytes) override;

  TcpServerState state() const { return m_state; }
  TcpServerDiag diag() const { return m_diag; }
  void reset_diag() { m_diag = {}; }
  bool is_listening() const { return m_listen_fd >= 0; }
  bool is_connected() const { return m_client.fd >= 0; }

private:
  PeerConn m_client{};
  TcpServerState m_state{TcpServerState::Init};
  TcpServerDiag m_diag{};
  TcpServerConfig m_cfg{};

  int m_listen_fd{-1};
};

} /* namespace mp */

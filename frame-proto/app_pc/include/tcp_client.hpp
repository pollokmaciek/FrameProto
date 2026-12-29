/**
 * @file tcp_client.hpp
 */
#pragma once

#include "interfaces/i_transport.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

namespace mp {

constexpr std::uint16_t kTcpServerPort = 7000;
constexpr std::size_t kIpv4StrLen = 16;

enum class TcpClientError : std::uint8_t {
  Ok = 0,
  InvalidArg,
  InvalidState,
  WouldBlock,
  Fail,
};

struct TcpClientConfig {
  std::uint16_t server_port{kTcpServerPort};
  std::array<char, kIpv4StrLen> server_ip{};
  std::uint32_t connect_timeout_ms{0};
};

enum class TcpClientState : std::uint8_t {
  Init = 0,
  Idle,
  Running,
  Error,
};

struct TcpClientDiag {
  std::uint32_t rx_bytes{0};
  std::uint32_t tx_bytes{0};
};

class TcpClient : public ITransport {
public:
  TcpClient() = default;
  ~TcpClient() override;

  TcpClient(const TcpClient &) = delete;
  TcpClient &operator=(const TcpClient &) = delete;
  TcpClient(TcpClient &&) = delete;
  TcpClient &operator=(TcpClient &&) = delete;

  TcpClientError init(const TcpClientConfig &cfg);
  TcpClientError deinit();
  TcpClientError start();
  TcpClientError stop();

  TransportResult send(std::span<const std::uint8_t> bytes) override;
  TransportResult recv(std::span<std::uint8_t> bytes) override;

  TcpClientState state() const { return m_state; }
  TcpClientDiag diag() const { return m_diag; }
  void reset_diag() { m_diag = {}; }
  bool is_connected() const { return m_fd >= 0; }
  int socket_fd() const { return m_fd; }

private:
  TcpClientState m_state{TcpClientState::Init};
  TcpClientDiag m_diag{};
  TcpClientConfig m_cfg{};

  int m_fd{-1};
};

} // namespace mp
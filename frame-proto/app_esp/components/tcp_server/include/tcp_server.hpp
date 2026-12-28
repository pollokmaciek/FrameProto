/**
 * @file tcp_server.hpp
 */
#pragma once

#include "tcp_server_config.hpp"
#include "i_transport.hpp"

#include <cstdint>
#include <cstddef>
#include <span>

namespace mp {

constexpr std::uint16_t kTcpServerPort = 7000;
constexpr std::uint16_t kTcpServerRxBuf = 1024;
constexpr std::uint32_t kTcpServerIdleTimeoutMs = UINT32_MAX;
constexpr std::uint16_t kTcpServerListenBacklog = 2;

constexpr std::uint16_t kTcpServerTaskStack = (1024U * 8);
constexpr std::uint16_t kTcpServerTaskPrio = 4;
constexpr std::uint16_t kTcpServerTaskCore = 0;

enum class TcpServerError : std::uint8_t {
  Ok = 0,
  InvalidArg,
  Fail,
  WouldBlock,
};

using TcpServerCmdCb = void (*)(void *ctx);
using TcpServerAckCb = void (*)(void *ctx);

struct TcpServerConfig {
  TcpServerCmdCb on_cmd;
  void *user_ctx;
};

enum class TcpServerState : std::uint8_t {
  Init = 0,
  Idle,
  Startup,
  Running,
  PendingExit,
  Error,
};

struct TcpServerDiag {
  std::uint32_t client_cnt{0};
  std::uint32_t frame_err_cnt{0};
  std::uint32_t rx_bytes{0};
  std::uint32_t tx_bytes{0};
};

struct TcpClient {
  int fd{-1};
  TickType_t last_activity{0};
};


class TcpServer : public ITransport {
public:
  ITransError send(std::span<const std::uint8_t> bytes);
  std::size_t recv(std::span<std::uint8_t> bytes);

  ~TcpServer();
  TcpServer() = default;

  TcpServerError init(const TcpServerConfig &cfg);
  TcpServerError deinit();
  TcpServerError start();
  TcpServerError stop();

private:
  static void tcp_server_task(void *arg);
  
  TcpClient m_client{};
  TcpServerState m_state{TcpServerState::Init};
  TcpServerDiag m_diag{};
  TcpServerConfig m_cfg{};

  StackType_t m_task_stack[kTcpServerTaskStack / sizeof(StackType_t)];
  StaticTask_t m_task_tcb;
  TaskHandle_t m_task_h;

  int m_listen_fd{-1};
};

} /* namespace mp */

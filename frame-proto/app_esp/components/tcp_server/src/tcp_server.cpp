/**
 * @file tcp_server.cpp
 */
#include "tcp_server.hpp"

#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <lwip/sockets.h>
#include <unistd.h>

namespace mp {
namespace {

bool set_nonblocking(int fd) {
  const int flags = ::fcntl(fd, F_GETFL, 0);
  if (flags < 0) {
    return false;
  }
  return ::fcntl(fd, F_SETFL, flags | O_NONBLOCK) == 0;
}
bool is_disconnect_errno(int err) {
  return err == EPIPE || err == ECONNRESET || err == ENOTCONN;
}
} // namespace

TcpServer::~TcpServer() { deinit(); }

TcpServerError TcpServer::init(const TcpServerConfig &cfg) {
  if (is_listening() || is_connected() || m_state == TcpServerState::Running) {
    return TcpServerError::InvalidState;
  }
  if (cfg.port == 0 || cfg.listen_backlog <= 0) {
    return TcpServerError::InvalidArg;
  }

  m_cfg = cfg;
  m_diag = {};
  m_client = {};
  m_listen_fd = -1;
  m_state = TcpServerState::Idle;

  return TcpServerError::Ok;
}

TcpServerError TcpServer::deinit() {
  stop();
  m_cfg = {};
  m_diag = {};
  m_client = {};
  m_listen_fd = -1;
  m_state = TcpServerState::Init;
  return TcpServerError::Ok;
}

TcpServerError TcpServer::start() {
  if (m_state == TcpServerState::Init) {
    return TcpServerError::InvalidState;
  }
  if (m_state == TcpServerState::Running && is_listening()) {
    return TcpServerError::Ok;
  }

  const int listen_fd = ::socket(AF_INET, SOCK_STREAM, IPPROTO_IP);
  if (listen_fd < 0) {
    TCP_SERVER_LOGE("socket failed errno=%d", errno);
    m_state = TcpServerState::Error;
    return TcpServerError::Fail;
  }

  const int reuseaddr = 1;
  if (::setsockopt(listen_fd, SOL_SOCKET, SO_REUSEADDR, &reuseaddr,
                   sizeof(reuseaddr)) != 0) {
    TCP_SERVER_LOGW("setsockopt(SO_REUSEADDR) failed errno=%d", errno);
  }

  sockaddr_in addr{};
  addr.sin_family = AF_INET;
  addr.sin_addr.s_addr = htonl(INADDR_ANY);
  addr.sin_port = htons(m_cfg.port);

  if (::bind(listen_fd, reinterpret_cast<const struct sockaddr *>(&addr),
             sizeof(addr)) != 0) {
    TCP_SERVER_LOGE("bind on port %u failed errno=%d",
                    static_cast<unsigned>(m_cfg.port), errno);
    ::close(listen_fd);
    m_state = TcpServerState::Error;
    return TcpServerError::Fail;
  }

  if (::listen(listen_fd, m_cfg.listen_backlog) != 0) {
    TCP_SERVER_LOGE("listen on port %u failed errno=%d",
                    static_cast<unsigned>(m_cfg.port), errno);
    ::close(listen_fd);
    m_state = TcpServerState::Error;
    return TcpServerError::Fail;
  }

  if (!set_nonblocking(listen_fd)) {
    TCP_SERVER_LOGE("fcntl(O_NONBLOCK) on listen fd failed errno=%d", errno);
    ::close(listen_fd);
    m_state = TcpServerState::Error;
    return TcpServerError::Fail;
  }

  m_listen_fd = listen_fd;
  m_state = TcpServerState::Running;
  TCP_SERVER_LOGI("listening on port %u", static_cast<unsigned>(m_cfg.port));
  return TcpServerError::Ok;
}

TcpServerError TcpServer::stop() {
  disconnect_client();

  if (m_listen_fd >= 0) {
    ::close(m_listen_fd);
    m_listen_fd = -1;
  }

  if (m_state != TcpServerState::Init) {
    m_state = TcpServerState::Idle;
  }
  return TcpServerError::Ok;
}

TcpServerError TcpServer::accept_client() {
  if (m_state != TcpServerState::Running || !is_listening() || is_connected()) {
    return TcpServerError::InvalidState;
  }

  sockaddr_in client_addr{};
  socklen_t client_len = sizeof(client_addr);
  const int client_fd =
      ::accept(m_listen_fd, reinterpret_cast<struct sockaddr *>(&client_addr),
               &client_len);
  if (client_fd < 0) {
    const int err = errno;
    if (err == EAGAIN || err == EWOULDBLOCK || err == EINTR) {
      return TcpServerError::WouldBlock;
    }
    TCP_SERVER_LOGE("accept failed errno=%d", err);
    return TcpServerError::Fail;
  }

  if (!set_nonblocking(client_fd)) {
    TCP_SERVER_LOGE("fcntl(O_NONBLOCK) on client fd=%d failed errno=%d",
                    client_fd, errno);
    ::close(client_fd);
    return TcpServerError::Fail;
  }

  const int nodelay = 1;
  if (::setsockopt(client_fd, IPPROTO_TCP, TCP_NODELAY, &nodelay,
                   sizeof(nodelay)) != 0) {
    TCP_SERVER_LOGW("setsockopt(TCP_NODELAY) failed errno=%d", errno);
  }

  m_client.fd = client_fd;
  m_client.last_activity = xTaskGetTickCount();
  ++m_diag.client_cnt;

  char ip_buf[INET_ADDRSTRLEN]{};
  if (::inet_ntop(AF_INET, &client_addr.sin_addr, ip_buf, sizeof(ip_buf)) !=
      nullptr) {
    TCP_SERVER_LOGI("client connected: %s:%u (fd=%d)", ip_buf,
                    static_cast<unsigned>(ntohs(client_addr.sin_port)),
                    client_fd);
  } else {
    TCP_SERVER_LOGI("client connected (fd=%d)", client_fd);
  }

  return TcpServerError::Ok;
}

void TcpServer::disconnect_client() {
  if (m_client.fd >= 0) {
    TCP_SERVER_LOGI("client fd=%d disconnected", m_client.fd);
    ::close(m_client.fd);
    m_client = {};
  }
}

TransportResult TcpServer::send(std::span<const std::uint8_t> bytes) {
  if (!is_connected()) {
    return {TransportError::Disconnected, 0};
  }
  if (bytes.empty()) {
    return {TransportError::Ok, 0};
  }
  std::size_t total_sent = 0;
  while (total_sent < bytes.size()) {
    const auto remaining = bytes.subspan(total_sent);
    const ssize_t n =
        ::send(m_client.fd, remaining.data(), remaining.size(), 0);
    if (n > 0) {
      total_sent += static_cast<std::size_t>(n);
      m_diag.tx_bytes += static_cast<std::uint32_t>(n);
      continue;
    }

    const int err = errno;
    if (n < 0 && err == EINTR) {
      continue;
    }
    if (n < 0 && (err == EAGAIN || err == EWOULDBLOCK)) {
      return {TransportError::WouldBlock, total_sent};
    }
    if (n < 0 && is_disconnect_errno(err)) {
      TCP_SERVER_LOGW("send disconnected errno=%d", err);
      disconnect_client();
      return {TransportError::Disconnected, total_sent};
    }

    TCP_SERVER_LOGE("send failed errno=%d", err);
    return {TransportError::IoError, total_sent};
  }

  return {TransportError::Ok, total_sent};
}

TransportResult TcpServer::recv(std::span<std::uint8_t> bytes) {
  if (!is_connected()) {
    return {TransportError::Disconnected, 0};
  }
  if (bytes.empty()) {
    return {TransportError::Ok, 0};
  }

  const ssize_t n = ::recv(m_client.fd, bytes.data(), bytes.size(), 0);
  if (n > 0) {
    m_client.last_activity = xTaskGetTickCount();
    m_diag.rx_bytes += static_cast<std::uint32_t>(n);
    return {TransportError::Ok, static_cast<std::size_t>(n)};
  }
  if (n == 0) {
    disconnect_client();
    return {TransportError::Disconnected, 0};
  }

  const int err = errno;
  if (err == EAGAIN || err == EWOULDBLOCK || err == EINTR) {
    if (m_cfg.idle_timeout_ms > 0) {
      const TickType_t elapsed = xTaskGetTickCount() - m_client.last_activity;
      if (elapsed >= pdMS_TO_TICKS(m_cfg.idle_timeout_ms)) {
        TCP_SERVER_LOGW("client fd=%d idle timeout (%lu ms)", m_client.fd,
                        static_cast<unsigned long>(m_cfg.idle_timeout_ms));
        disconnect_client();
        return {TransportError::Disconnected, 0};
      }
    }
    return {TransportError::WouldBlock, 0};
  }

  if (is_disconnect_errno(err)) {
    TCP_SERVER_LOGW("recv disconnected errno=%d", err);
    disconnect_client();
    return {TransportError::Disconnected, 0};
  }

  TCP_SERVER_LOGE("recv failed errno=%d", err);
  return {TransportError::IoError, 0};
}

} /* namespace mp */
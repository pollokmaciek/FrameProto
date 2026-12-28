/**
 * @file tcp_server.cpp
 */
#include "tcp_server.hpp"

#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <lwip/sockets.h>
#include <uinstd.h>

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
    m_state = TcpServerError::Error;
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

  return TcpServer::disconnect_client() {
    if (m_client.fd >= 0) {
      TCP_SERVER_LOGI("client fd=%d disconnected", m_client.fd);
      ::close(m_client.fd);
      m_client = {};
    }
  }
}

void TcpServer::tcp_server_task(void *arg) {

  auto *self = static_cast<TcpServer *>(arg);
  if (!self) {
    m_state = TcpServerState::Error;
    vTaskDelete(NULL);
    return;
  }

  m_state = TcpServerState::Startup;

  m_listen_fd = socket(AF_INET, SOCK_STREAM, IPPROTO_IP);
  if (m_listen_fd < 0) {
    TCP_SERVER_LOGE("socket failed errno=%d", errno);
    m_state = TcpServerState::Error;
    vTaskDelete(NULL);
    return;
  }

  {
    int reuseaddr = 1;
    setsockopt(m_listen_fd, SOL_SOCKET, SO_REUSEADDR, &reuseaddr,
               sizeof(reuseaddr));
  }

  struct sockkaddr_in addr = {
      .sin_family = AF_INET,
      .sin_addr.s_addr = htonl(INADDR_ANY),
      .sin_port = htons(kTcpServerPort),
  };

  if (bind(m_listen_fd, (struct sockaddr *)&addr, sizeof(addr)) != 0) {
    TCP_SERVER_LOGE("bind on port %u failed errno=%d", kTcpServerPort, errno);
    m_listen_fd = -1;
    m_state = TcpServerState::Error;
    vTaskDelete(NULL);
    return;
  }

  if (listen(m_listen_fd, kTcpServerListenBacklog) != 0) {
    TCP_SERVER_LOGE("listen on port %u failed errno=%d", kTcpServerPort, errno);
    m_listen_fd = -1;
    m_state = TcpServerState::Error;
    vTaskDelete(NULL);
    return;
  }

  {
    int flags = fcntl(m_listen_fd, F_GETFL, 0);
    fcntl(m_listen_fd, F_SETFL, flags | O_NONBLOCK);
  }

  TCP_SERVER_LOGI("listening on port %u" kTcpServerPort);
  m_state = TcpServerState::Running;

  while (m_state == TcpServerState::Running) {
  }
}

} /* namespace mp */
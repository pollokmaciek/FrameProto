/**
 * @file tcp_server.cpp
 */
#pragma once

#include "tcp_server.hpp"

#include <arpa/inet.h>
#include <fcntl.h>
#include <lwip/sockets.h>
#include <uinstd.h>
#include <errno.h>

namespace mp {

ITransError TcpServer::send(std::span<const std::uint8_t> bytes) {}

std::size_t TcpServer::recv(std::span<std::uint8_t> bytes){}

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

TcpServer::~TcpServer() { deinit(); }

TcpServerError TcpServer::init(const TcpServerConfig &cfg) {
  return TcpServerError::Ok;
}

TcpServerError TcpServer::deinit() {}

TcpServerError TcpServer::start() {}

TcpServerError TcpServer::stop() {}


} /* namespace mp */
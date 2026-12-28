/**
 * @file app.cpp
 */
#include "app.hpp"

#include <span>
#include <type_traits>
#include <variant>

namespace mp {

AppError App::init(const AppConfig &cfg) {
  if (m_queue != nullptr) {
    return AppError::InvalidState;
  }

  m_wifi = &cfg.wifi;
  m_tcp = &cfg.tcp;
  m_parser.reset();
  m_diag = {};
  m_tx_seq = 0;

  m_queue = xQueueCreateStatic(kAppQueueLen, sizeof(AppEvent),
                               m_queue_storage.data(), &m_queue_cb);
  if (m_queue == nullptr) {
    m_wifi = nullptr;
    m_tcp = nullptr;
    return AppError::Fail;
  }

  return AppError::Ok;
}

AppError App::start() {
  if (m_queue == nullptr || m_tcp == nullptr || m_wifi == nullptr) {
    return AppError::InvalidState;
  }
  if (task_h != nullptr) {
    return AppError::Ok;
  }

  task_h = xTaskCreateStaticPinnedToCore(
      &App::app_task, "app_task", m_task_stack.size(), this, kAppTaskPrio,
      m_task_stack.data(), &m_task_tcb, kAppTaskCore);
  if (task_h == nullptr) {
    return AppError::Fail;
  }

  if (m_wifi->start() != WifiError::Ok) {
    APP_LOGE("wifi start failed");
    return AppError::Fail;
  }

  return AppError::Ok;
}

void App::on_wifi_event(void *ctx, WifiEvent evt, const WifiEventData &data) {
  auto *self = static_cast<App *>(ctx);
  if (!self || self->m_queue == nullptr) {
    return;
  }

  AppEvent app_evt{};

  switch (evt) {
  case WifiEvent::GotIp:
    app_evt.type = AppEventType::WifiGotIp;
    break;
  case WifiEvent::LostIp:
    app_evt.type = AppEventType::WifiLostIp;
    break;
  case WifiEvent::Disconnected:
    app_evt.type = AppEventType::WifiDisconnected;
    break;
  case WifiEvent::Fail:
    app_evt.type = AppEventType::WifiFail;
    break;
  default:
    return;
  }

  if (xQueueSend(self->m_queue, &app_evt, 0) != pdTRUE) {
    APP_LOGW("app event queue full, dropped evt=%u",
             static_cast<unsigned>(app_evt.type));
  }
}

void App::handle_event(const AppEvent &evt) {
  switch (evt.type) {
  case AppEventType::WifiGotIp:
    APP_LOGI("wifi got ip -> starting tcp server");
    if (m_tcp->start() != TcpServerError::Ok) {
      APP_LOGE("tcp start failed");
    }
    break;
  case AppEventType::WifiLostIp:
  case AppEventType::WifiDisconnected:
  case AppEventType::WifiFail:
    APP_LOGW("wifi down (evt=%u) -> stopping tcp server",
             static_cast<unsigned>(evt.type));
    m_tcp->stop();
    m_parser.reset();
    break;
  case AppEventType::None:
  default:
    break;
  }
}

void App::app_task(void *arg) {
  auto *self = static_cast<App *>(arg);
  if (!self) {
    vTaskDelete(nullptr);
    return;
  }

  APP_LOGI("app task started");
  AppEvent evt{};

  while (true) {
    if (xQueueReceive(self->m_queue, &evt, pdMS_TO_TICKS(kAppPollIntervalMs)) ==
        pdTRUE) {
      self->handle_event(evt);
    }

    if (!self->m_tcp->is_listening()) {
      continue;
    }

    if (!self->m_tcp->is_connected()) {
      const TcpServerError err = self->m_tcp->accept_client();
      if (err == TcpServerError::Fail) {
        APP_LOGE("accept_client failed");
      }
      continue;
    }

    self->drain_rx(*self->m_tcp);
  }
}

void App::drain_rx(ITransport &transport) {
  for (std::size_t it = 0; it < kAppMaxRecvPerTick; it++) {
    const TransportResult rx = transport.recv(m_rx_buf);
    if (rx.error == TransportError::WouldBlock) {
      break;
    }
    if (rx.error != TransportError::Ok) {
      m_parser.reset();
      if (rx.error == TransportError::IoError) {
        APP_LOGE("transport recv io error");
      }
      break;
    }

    for (const std::uint8_t byte : std::span{m_rx_buf}.first(rx.bytes)) {
      const ParseStatusInfo step = m_parser.feed(byte, m_rx_msg);
      if (step.status == ParseStatus::FrameReady) {
        m_diag.rx_frames++;
        handle_message(m_rx_msg, transport);
      } else if (step.status == ParseStatus::Error) {
        m_diag.frame_errors++;
        APP_LOGW("frame parse error=%u", static_cast<unsigned>(step.error));
      }
    }
  }
}

void App::handle_message(const AnyMessage &msg, ITransport &transport) {
  std::visit(
      [this, &transport](const auto &m) {
        using T = std::decay_t<decltype(m)>;

        if constexpr (std::is_same_v<T, CtrlMessage>) {
          if (m.ctrl_id == CtrlId::Ping) {
            APP_LOGI("rx Ping (seq=%u) -> tx Pong", m.seq);
            const CtrlMessage pong{m_tx_seq++, CtrlId::Pong};
            send_message(pong, transport);
          }
        } else if constexpr (std::is_same_v<T, CmdMessage>) {
          APP_LOGI("rx Cmd id=%u mask=0x%02X duty=%u (seq=%u)",
                   static_cast<unsigned>(m.cmd_id), m.channel_mask, m.duty,
                   m.seq);
        } else if constexpr (std::is_same_v<T, AckMessage>) {
          APP_LOGI("rx Ack ack_seq=%u id=%u (seq=%u)", m.ack_seq,
                   static_cast<unsigned>(m.ack_id), m.seq);
        } else if constexpr (std::is_same_v<T, DataMessage>) {
          APP_LOGI("rx Data len=%u (seq=%u)",
                   static_cast<unsigned>(m.payload().size()), m.seq);
        }
      },
      msg);
}

void App::send_message(const Message &msg, ITransport &transport) {
  const EncodeResult enc = FrameCodec::encode(msg, m_tx_buf);
  if (enc.error != CodecError::Ok) {
    APP_LOGE("frame encode failed err=%u", static_cast<unsigned>(enc.error));
    return;
  }

  const std::span<const std::uint8_t> frame =
      std::span{m_tx_buf}.first(enc.bytes_written);
  const TransportResult tx = transport.send(frame);
  if (tx.error == TransportError::Ok) {
    m_diag.tx_frames++;
  } else {
    APP_LOGW("send failed err=%u bytes=%u/%u", static_cast<unsigned>(tx.error),
             static_cast<unsigned>(tx.bytes),
             static_cast<unsigned>(frame.size()));
  }
}

} // namespace mp
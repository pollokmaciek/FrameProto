/**
 * @file frame_parser.cpp
 */
#include "frame/frame_parser.hpp"
#include "frame/frame_codec.hpp"
#include "frame/crc16.hpp"

#include <span>
#include <utility>

namespace mp {
namespace {

template <typename MsgT>
CodecError decode_into(std::uint8_t seq, std::span<const std::uint8_t> payload,
                       AnyMessage &out_msg) {
  MsgT candidate{seq};

  const CodecError err = candidate.deserialize(payload);
  if (err == CodecError::Ok) {
    out_msg.emplace<MsgT>(std::move(candidate));
  }
  return err;
}

} /* namespace */

void FrameParser::reset() {
  m_state = State::WaitSof0;
  m_version = 0;
  m_seq = 0;
  m_type = 0;
  m_expected_len = 0;
  m_payload_idx = 0;
  m_calc_crc = kCrc16Init;
  m_rx_crc = 0;
}

ParseStatusInfo FrameParser::feed(std::uint8_t byte, AnyMessage &out_msg) {
  switch (m_state) {
  case State::WaitSof0:
    if (byte == FrameCodec::kSof0) {
      m_state = State::WaitSof1;
    }
    break;
  case State::WaitSof1:
    if (byte == FrameCodec::kSof1) {
      m_state = State::Version;
    } else if (byte != FrameCodec::kSof0) {
      m_state = State::WaitSof0;
    }
    break;
  case State::Version:
    if (byte != FrameCodec::kVersion) {
      reset();
      return {ParseStatus::Error, CodecError::InvalidArg};
    }
    m_version = byte;
    m_calc_crc = crc16_ccitt_update(m_calc_crc, byte);
    m_state = State::Seq;
    break;
  case State::Seq:
    m_seq = byte;
    m_calc_crc = crc16_ccitt_update(m_calc_crc, byte);
    m_state = State::Type;
    break;
  case State::Type:
    m_type = byte;
    m_calc_crc = crc16_ccitt_update(m_calc_crc, byte);
    m_state = State::Length;
    break;
  case State::Length:
    if (byte > FrameCodec::kMaxPayloadSize) {
      reset();
      return {ParseStatus::Error, CodecError::InvalidLength};
    }
    m_expected_len = byte;
    m_payload_idx = 0;
    m_calc_crc = crc16_ccitt_update(m_calc_crc, byte);
    m_state = (m_expected_len == 0U) ? State::CrcLo : State::Payload;
    break;
  case State::Payload:
    m_payload[m_payload_idx++] = byte;
    m_calc_crc = crc16_ccitt_update(m_calc_crc, byte);
    if (m_payload_idx >= static_cast<std::size_t>(m_expected_len)) {
      m_state = State::CrcLo;
    }
    break;
  case State::CrcLo:
    m_rx_crc = byte;
    m_state = State::CrcHi;
    break;
  case State::CrcHi: {
    m_rx_crc = static_cast<std::uint16_t>(
        m_rx_crc |
        static_cast<std::uint16_t>(static_cast<std::uint16_t>(byte) << 8U));

    if (m_calc_crc != m_rx_crc) {
      reset();
      return {ParseStatus::Error, CodecError::InvalidCrc};
    }

    const CodecError err = decode_payload(out_msg);
    reset();

    if (err != CodecError::Ok) {
        return {ParseStatus::Error, err};
      }
    return {ParseStatus::FrameReady, CodecError::Ok};
  }
  } 
  return {ParseStatus::InProgress, CodecError::Ok};
}

CodecError FrameParser::decode_payload(AnyMessage &out_msg) const {
  const std::span<const std::uint8_t> payload =
    std::span<const std::uint8_t>{m_payload}.first(m_expected_len);

  switch (static_cast<MessageType>(m_type)) {
  case MessageType::Command:
    return decode_into<CmdMessage>(m_seq, payload, out_msg);
  case MessageType::Control:
    return decode_into<CtrlMessage>(m_seq, payload, out_msg);
  case MessageType::Ack:
    return decode_into<AckMessage>(m_seq, payload, out_msg);
  case MessageType::Data:
    return decode_into<DataMessage>(m_seq, payload, out_msg);
  }
  
  return CodecError::UnknownType;
}

} /* namespace mp */

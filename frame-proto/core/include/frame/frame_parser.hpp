/**
 * @file frame_parser.hpp
 */
#pragma once

#include "frame_codec.hpp"
#include "message/message.hpp"
#include "message/ack_message.hpp"
#include "message/cmd_message.hpp"
#include "message/ctrl_message.hpp"
#include "message/data_message.hpp"

#include <cstdint>
#include <cstddef>
#include <variant>

namespace mp {

static_assert(DataMessage::kMaxDataLen <= FrameCodec::kMaxPayloadSize,
              "DataMessage::kMaxDataLen exceeds FrameCodec::kMaxPayloadSize");


using AnyMessage = std::variant<std::monostate, CmdMessage, CtrlMessage,
                                AckMessage, DataMessage>;

enum class ParseStatus : std::uint8_t {
  InProgress = 0,
  FrameReady,
  Error,
};

struct ParseStatusInfo {
  ParseStatus status{ParseStatus::InProgress};
  CodecError error{CodecError::Ok};
};

class FrameParser {
public:
  void reset();
  ParseStatusInfo feed(std::uint8_t byte, AnyMessage& out_msg) const;
private:
  enum class State : std::uint8_t {
    WaitSof0,
    WaitSof1,
    Version,
    Seq,
    Type,
    Length,
    Payload,
    CrcLo,
    CrcHi,
  };

  CodecError decode_payload(AnyMessage &out_msg) const;

  State m_state{State::WaitSof0};
  std::uint8_t m_version{0};
  std::uint8_t m_seq{0};
  std::uint8_t m_type{0};
  std::uint8_t m_expected_len{0};
  std::size_t m_payload_idx{0};
  std::uint16_t m_calc_crc{0xFFFFU};
  std::uint16_t m_rx_crc{0};
  std::array<std::uint8_t, FrameCodec::kMaxPayloadSize> m_payload{};
};
} /* namespace mp */
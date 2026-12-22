/**
 * @file ack_message.cpp
 * @brief Serialization and Deserialization implementation of ACK's Message
 */
#include "message/ack_message.hpp"

namespace mp {

CodecError AckMessage::serialize(std::span<std::uint8_t> out) const {
  if (out.size() < serialized_size()) {
    return CodecError::BufferTooSmall;
  }

  out[0] = static_cast<std::uint8_t>(ack_seq);
  out[1] = static_cast<std::uint8_t>(ack_id);

  return CodecError::Ok;
}

CodecError AckMessage::deserialize(std::span<const std::uint8_t> in) {
  if (in.size() < serialized_size()) {
    return CodecError::InvalidLength;
  }

  ack_seq = static_cast<std::uint8_t>(in[0]);
  const auto raw_id = static_cast<AckId>(in[1]);
  if (raw_id != CmdId::SetGpio && raw_id != CmdId::GetGpioStatus &&
      raw_id != CmdId::ResetGpio) {

    return CodecError::InvalidArg;
  }
  ack_id = raw_id;

  return CodecError::Ok;
}
} /* namespace mp */
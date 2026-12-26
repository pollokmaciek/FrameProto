/**
 * @file ctrl_message.cpp
 */
#include "message/ctrl_message.hpp"

namespace mp {

constexpr bool is_valid_ctrl_id(std::uint8_t raw) {
  switch (static_cast<CtrlId>(raw)) {
  case CtrlId::Ping:
  case CtrlId::Pong:
    return true;
  }
  return false;
}

CodecError CtrlMessage::serialize(std::span<std::uint8_t> out) const {
  if (out.size() < serialized_size()) {
    return CodecError::BufferTooSmall;
  }
  
  out[0] = static_cast<std::uint8_t>(ctrl_id);
  
  return CodecError::Ok;
}

CodecError CtrlMessage::deserialize(std::span<const std::uint8_t> in) {
  if (in.size() != serialized_size()) {
    return CodecError::InvalidLength;
  }

  std::uint8_t raw_id = in[0];
  if (!is_valid_ctrl_id(raw_id)) {
    return CodecError::InvalidArg;
  }

  ctrl_id = static_cast<CtrlId>(raw_id);
  return CodecError::Ok;
}

} /* namespace mp */
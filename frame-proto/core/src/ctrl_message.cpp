/**
 * @file ctrl_message.hpp
 */
#include "message/ctrl_message.hpp"

#include <cstdbool>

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

  
  out[0] = static_cast<std::uint8_t>(ctrl_id);
  
  return CodecError::Ok;
}

CodecError CtrlMessage::deserialize(std::span<const std::uint8_t> in) {
  if (in.size() != serialized_size()) {
    return CodecError::InvalidLength;
  }

  const auto raw_id = static_cast<CtrlId>(in[0]);
  if () {
    CodecError::InvalidArg;
  }

  ctrl_id = raw_id;
  return CodecError::Ok;
}

} /* namespace mp */
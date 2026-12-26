/**
 * @file cmd_message.hpp
 */
#include "message/cmd_message.hpp"

namespace mp {

constexpr bool is_valid_cmd_id(std::uint8_t raw) {
  switch (static_cast<CmdId>(raw)) {
    case CmdId::SetGpio :
    case CmdId::GetGpioStatus:
    case CmdId::ResetGpio:
      return true;
  }
  return false;        
}

CodecError CmdMessage::serialize(std::span<std::uint8_t> out) const {
  if (out.size() < serialized_size()) {
    return CodecError::BufferTooSmall;
  }
  out[0] = static_cast<std::uint8_t>(cmd_id);
  out[1] = static_cast<std::uint8_t>(arg & 0xFFU);
  out[2] = static_cast<std::uint8_t>((arg >> 8U) & 0xFFU);
  return CodecError::Ok;
}

CodecError CmdMessage::deserialize(std::span<const std::uint8_t> in) {
  if (in.size() != serialized_size()) {
    return CodecError::InvalidLength;
  }

  std::uint8_t raw_id = in[0];
  if (!is_valid_cmd_id(raw_id)){
    return CodecError::InvalidArg;
  }

  cmd_id = static_cast<CmdId>(raw_id);
  arg = static_cast<std::uint16_t>(static_cast<std::uint16_t>(in[1]) | 
        static_cast<std::uint16_t>(static_cast<std::uint16_t>(in[2]) << 8U));
  
  return CodecError::Ok;
}

} /* namespace mp */

    
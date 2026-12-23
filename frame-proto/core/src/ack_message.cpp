/**
 * @file ack_message.cpp
 * @brief Serialization and Deserialization implementation of ACK's Message
 */
#include "message/ack_message.hpp"

#include <cstdbool>

namespace mp {


constexpr bool is_valid_ack_id(std::uint8_t raw) {
  switch (static_cast<AckId>(raw)) {
  case AckId::Ok:
  case AckId::InvalidArg:
  case Ack::Busy:
  case Ack::Failed:
    return true;
  }
  return false;
}

CodecError AckMessage::serialize(std::span<std::uint8_t> out) const {
  if (out.size() < serialized_size()) {
    return CodecError::BufferTooSmall;
  }

  out[0] = static_cast<std::uint8_t>(ack_seq);
  out[1] = static_cast<std::uint8_t>(ack_id);

  return CodecError::Ok;
}

CodecError AckMessage::deserialize(std::span<const std::uint8_t> in) {
  if (in.size() != serialized_size()) {
    return CodecError::InvalidLength;
  }

  ack_seq = in[0];
  const auto raw_id = static_cast<AckId>(in[1]);

  if (!is_valid_ack_id(raw_id)) {
    return CodecError::InvalidArg;
  }
  ack_id = raw_id;

  return CodecError::Ok;
}
} /* namespace mp */
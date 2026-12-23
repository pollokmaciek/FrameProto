/**
 *@file data_message.cpp
 */
#include "message/data_message.hpp"

#include <algorithm>

namespace mp {

CodecError DataMessage::serialize(std::span<std::uint8_t> out) const {
  if (out.size() < m_len) {
    return CodecError::BufferTooSmall;
  }

  if (m_len > 0) {
    std::copy_N(m_data.data(), m_len, out.data());
  }

  return CodecError::Ok;
}

CodecError DataMessage::deserialize(std::span<const std::uint8_t> in) {
  if (in.size() > kMaxDataLen) {
    return CodecError::InvalidLength;
  }

  m_len = in.size();
  if (m_len > 0) {
    std::copy_n(in.data(), m_len, m_data.data());
  }

  return CodecError::Ok;
}

} /* namespace mp */
/**
 * @file data_message.hpp
 */
#pragma once

#include "message.hpp"

#include <cstddef>
#include <cstdint>
#include <span>
#include <array>
#include <algorithm>

namespace mp {

class DataMessage final : public Message {
public:
  static constexpr std::size_t kMaxDataLen = 32;
  explicit DataMessage(std::uint8_t seq_num = 0) : Message(seq_num) {}

  DataMessage(std::uint8_t seq_num, std::span<const std::uint8_t> payload)
      : Message(seq_num), m_len(std::min(payload.size(), kMaxDataLen)) {
    std::copy_n(payload.data(), m_len, m_data.data());
  }

  std::span<const std::uint8_t> payload() const {
    return std::span<const std::uint8_t>{m_data}.first(m_len);
  }

  MessageType type() const override {return MessageType::Data; }
  std::size_t serialized_size() const override { return m_len; }

  CodecError serialize(std::span<std::uint8_t> out) const override;
  CodecError deserialize(std::span<const std::uint8_t> in) override;

private:
  std::array<std::uint8_t, kMaxDataLen> m_data{};
  std::size_t m_len{0};
};
} /* namespace mp */
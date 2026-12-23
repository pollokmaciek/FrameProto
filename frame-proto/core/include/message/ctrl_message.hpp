/**
 * @file ctrl_message.hpp
 * @brief
 */
#pragma once

#include "message.hpp"
#include <cstdint>
#include <cstddef>
#include <span>

namespace mp {

enum class CtrlId : std::uint8_t {
  Ping = 0x01,
  Pong = 0x02,
};

class CtrlMessage final : public Message {
public:
  CtrlId ctrl_id{};

  CtrlMessage(std::uint8_t seq_num) : Message(seq_num) {}
  CtrlMessage(std::uint8_t seq_num, CtrlId id) : Message(seq_num), ctrl_id(id) {}

  MessageType type() const override { return MessageType::Control; }
  std::size_t serialized_size() const override { return 1; }
  
  CodecError serialize(std::span<std::uint8_t> out) const override;
  CodecError deserialize(std::span<const std::uint8_t> in) override;
};
}

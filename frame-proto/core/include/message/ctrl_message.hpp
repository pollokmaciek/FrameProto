/**
 * @file ctrl_message.hpp
 * @brief
 */
#pragma once

#include <cstdint>
#include "message.hpp"

namespace mp {

enum class CtrlId : std::uint8_t {
  Ping = 0x01,
  Pong = 0x02,
};

class CtrlMessage : public Message {
public:
  CtrlId ctrl_id{};

  CtrlMessage(std::uint8_t seq_num) : Message(seq_num) {}
  CtrlMessage(std::uint8_t seq_num, CtrlId id) : Message(seq_num), ctrl_id(id) {}

  MessageType type() const override { return MessageType::Control; }
  size_t serialized_size() const override { return 2; }
  
  CodecError serialize() const override = 0;
  CodecError deserialize() override = 0;
};
}

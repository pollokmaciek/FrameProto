/**
 * @file data_message.hpp
 */
#pragma once

#include <cstdint>
#include "message.hpp"

namespace mp {

class DataMessage : public Message {
public:
  DataMessage(std::uint8_t seq_num) : Message(seq_num) {}
  DataMessage(std::uint8_t seq_num, std::span) : Message(seq_num) {}

  MessageType type() const override {return MessageType::Data; }
  size_t serialized_size() const override { return 2; }

  CodecError serialize() const override = 0;
  CodecError deserialize() override = 0;
};
}
/**
 * @file cmd_message.hpp
 * @brief
 */
#pragma once

#include "message.hpp"
#include <cstdint>

namespace mp {

enum class CmdId : std::uint8_t {
  SetGpio = 0x01,
  GetGpioStatus = 0x02,
  ResetGpio = 0x03,
};

class CmdMessage : public Message {
public:
  CmdId cmd_id{};
  std::uint16_t arg{};
  
  CmdMessage(std::uint8_t seq) : Message(seq) {}
  CmdMessage(std::uint8_t seq, CmdId id, std::uint16_t argument)
     : Message(seq), cmd_id(id), arg(argument) {}

  MessageType type() const override { return MessageType::Command; }
  size_t serialized_size() const override { return 4; }

  CodecError serialize() const override = 0;
  CodecError deserialize() override = 0;
};
}
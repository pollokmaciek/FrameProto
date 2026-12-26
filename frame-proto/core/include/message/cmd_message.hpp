/**
 * @file cmd_message.hpp
 * @brief
 */
#pragma once

#include "message.hpp"
#include <cstdint>
#include <cstddef>
#include <span>

namespace mp {

enum class CmdId : std::uint8_t {
  SetGpio = 0x01,
  GetGpioStatus = 0x02,
  ResetGpio = 0x03,
};

class CmdMessage final : public Message {
public:
  CmdId cmd_id{};
  std::uint16_t arg{};
  
  CmdMessage(std::uint8_t seq) : Message(seq) {}
  CmdMessage(std::uint8_t seq, CmdId id, std::uint16_t argument)
     : Message(seq), cmd_id(id), arg(argument) {}

  MessageType type() const override { return MessageType::Command; }
  std::size_t serialized_size() const override { return 3; }

  CodecError serialize(std::span<std::uint8_t> out) const override;
  CodecError deserialize(std::span<const std::uint8_t> in) override;
};
}
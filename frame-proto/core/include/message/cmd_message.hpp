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
  SetLedDuty = 0x01,
  GetLedStatus = 0x02,
  ResetLed = 0x03,
};

class CmdMessage final : public Message {
public:
  CmdId cmd_id{};
  std::uint8_t channel_mask{};
  std::uint16_t duty{};
  
  explicit CmdMessage(std::uint8_t seq) : Message(seq) {}
  CmdMessage(std::uint8_t seq, CmdId id, std::uint8_t mask, std::uint16_t duty_val = 0)
     : Message(seq), cmd_id(id), channel_mask(mask), duty(duty_val) {}

  static CmdMessage set_led_duty(std::uint8_t seq, std::uint8_t mask,
                                 std::uint16_t duty_val) {
    return {seq, CmdId::SetLedDuty, mask, duty_val};
  }
  static CmdMessage get_led_status(std::uint8_t seq, std::uint8_t mask) {
    return {seq, CmdId::GetLedStatus, mask, 0};
  }
  static CmdMessage reset_led(std::uint8_t seq, std::uint8_t mask) {
    return {seq, CmdId::ResetLed, mask, 0};
  }
  
  MessageType type() const override { return MessageType::Command; }
  std::size_t serialized_size() const override { return 4; }

  CodecError serialize(std::span<std::uint8_t> out) const override;
  CodecError deserialize(std::span<const std::uint8_t> in) override;
};
}
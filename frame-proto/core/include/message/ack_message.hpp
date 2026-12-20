/**
 * @file ack_message.hpp
 * @brief
 */
#pragma once

#include "message.hpp"
#include <cstdint>
#include <cstddef>

namespace mp {

enum class AckId : std::uint8_t {
  Ok = 0x00,
  InvalidArg = 0x01,
  Busy = 0x02,
  Failed = 0x03,
};

class AckMessage : public Message {
public:
  AckId ack_id{AckId::Ok};
  AckMessage(std::uint8_t seq_num = 0) : Message(seq_num) {}

};
}
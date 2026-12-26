/**
 * @file ack_message.hpp
 * @brief ACK message definition.
 */
#pragma once

#include "message.hpp"
#include <cstdint>
#include <cstddef>
#include <span>

namespace mp {

/**
 * @brief Identifier of ACK message.
 */
enum class AckId : std::uint8_t {
  Ok = 0x00,
  InvalidArg = 0x01,
  Busy = 0x02,
  Failed = 0x03,
};

/**
 * @brief Message with ACK field
 *
 * Payload's bytes (Little-Endian):
 * - '[0]' : 'ack_seq' (uint8_t)
 * - '[1]' : 'ack_id' (uint8_t)
 */
class AckMessage final : public Message {
public:
  std::uint8_t ack_seq{};
  AckId ack_id{AckId::Ok};

  /**
   * @brief Create empty ACK message object
   * @param seq_num Message sequence number
   */
  explicit AckMessage(std::uint8_t seq_num = 0) : Message(seq_num) {}

  /**
   * @brief Create complete ACK message, ready to serialize.
   * @param seq_num Message sequence number.
   * @param target_seq Sequence number of message being acknoledged
   * @param id ACK's identifier.
   */
  AckMessage(std::uint8_t seq_num, std::uint8_t target_seq, AckId id)
      : Message(seq_num), ack_seq(target_seq), ack_id(id) {}

  MessageType type() const override { return MessageType::Ack; }
  std::size_t serialized_size() const override { return 2; }

  CodecError serialize(std::span<std::uint8_t> out) const override;
  CodecError deserialize(std::span<const std::uint8_t> in) override;
};
}
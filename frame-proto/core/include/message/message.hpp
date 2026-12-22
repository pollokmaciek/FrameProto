/**
 * @file message.hpp
 * @brief MessageType, CodecError, base class Message
 */
#pragma once

#include <cstdint>
#include <cstddef>
#include <span>

namespace mp {

enum class MessageType : std::uint8_t {
  Command = 0x00,
  Control = 0x01,
  Ack = 0x02,
  Data = 0x03,
};

enum class CodecError : std::uint8_t {
  Ok = 0,
  InvalidArg,
  InvalidLength,
  InvalidCrc,
  BufferTooSmall,
  UnknownType,
};

class Message {
public:
  std::uint8_t seq {};

  explicit Message(std::uint8_t seq_num) : seq(seq_num) {}
  virtual ~Message() = default;

  virtual MessageType type() const = 0;
  virtual std::size_t serialized_size() const = 0;
  virtual CodecError serialize(std::span<std::uint8_t> out) const = 0;
  virtual CodecError deserialize(std::span<const std::uint8_t> in) = 0;

protected:
  Message(const Message &) = default;
  Message& operator=(const Message &) = default;
  Message(Message &&) = default;
  Message& operator=(Message&&) = default;
};
}
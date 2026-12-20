/**
 * @file message.hpp
 * @brief MessageType, CodecError, base class Message
 */
#pragma once

#include <cstdint>
#include <cstddef>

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
  virtual ~Message() = default;
  Message(const Message &) = delete;
  Message(std::uint8_t seq_num) : seq(seq_num) {}
  Message &operator=(const Message &) = delete;
  std::uint8_t seq;

  virtual MessageType type() const = 0;
  virtual size_t serialized_size() const = 0;
  virtual CodecError serialize() const = 0;
  virtual CodecError deserialize() = 0;
};
}
/**
 * @file frame_codec.hpp
 */
#pragma once

#include "message/message.hpp"

#include <cstddef>
#include <cstdint>
#include <span>

namespace mp {

/**
 * @brief Result of codec's operation
 */
struct EncodeResult {
  CodecError error{CodecError::Ok};
  std::size_t bytes_written{0};
};

/**
 * @brief Frame Encoder
 *
 * Frame:
 * - '[0..1]'        : 'SOF'     ('0xAA', '0x55')
 * - '[2]'           : 'VER'     ('0x01')
 * - '[3]'           : 'SEQ'     (Sequence number from 'Message::seq')
 * - '[4]'           : 'TYPE'    ('MessageType')
 * - '[5]'           : 'LEN'     (Payload length in bytes)
 * - '[6..6+LEN-1]   : 'PAYLOAD' (Serialized field of 'Message' subclass)
 * - '[6+LEN..7+LEN] : 'CRC16'   (LE, calculated for 'VER..PAYLOAD')
 */
class FrameCodec {
public:
  static constexpr std::uint8_t kSof0 = 0xAAU;
  static constexpr std::uint8_t kSof1 = 0x55U;
  static constexpr std::uint8_t kVersion = 0x01U;

  static constexpr std::size_t kHeaderSize = 6U;
  static constexpr std::size_t kCrcSize = 2U;
  static constexpr std::size_t kOverHead = kHeaderSize + kCrcSize;
  static constexpr std::size_t kMaxPayloadSize = 64U;
  static constexpr std::size_t kMaxFrameSize = kOverHead + kMaxPayloadSize;

  /**
   * @brief Codes any message that is deprived from 'Message'
   *        to output buffer
   * @param msg Message to be encoded (Polymorphism)
   * @param out Output buffer
   * @return error code and bytes written (0 on error)
   */ 
  static EncodeResult encode(const Message &msg, std::span<std::uint8_t> out);
};

} /* namespace mp */
/**
 * @file frame_codec.cpp
 */
#include "frame/frame_codec.hpp"
#include "frame/crc16.hpp"

namespace mp {

EncodeResult FrameCodec::encode(const Message &msg,
                                std::span<std::uint8_t> out) {

  const std::size_t payload_len = msg.serialized_size();
  if (payload_len > kMaxPayloadSize) {
    return {CodecError::InvalidLength, 0};
  }

  const std::size_t total_len = kOverHead + payload_len;
  if (out.size() < total_len) {
    return {CodecError::BufferTooSmall, 0};
  }
  
  out[0] = kSof0;
  out[1] = kSof1;
  out[2] = kVersion;
  out[3] = msg.seq;
  out[4] = static_cast<std::uint8_t>(msg.type());
  out[5] = static_cast<std::uint8_t>(payload_len);

  const CodecError err = msg.serialize(out.subspan(kHeaderSize, payload_len));
  if (err != CodecError::Ok) {
    return {err, 0};
  }

  const std::uint16_t crc =
      crc16_ccitt(out.subspan(2U, (kHeaderSize - 2U) + payload_len));

  const std::size_t crc_offset = kHeaderSize + payload_len;
  out[crc_offset] = static_cast<std::uint8_t>(crc & 0xFFU);
  out[crc_offset + 1U] = static_cast<std::uint8_t>((crc >> 8U) & 0xFFU);

  return {CodecError::Ok, total_len};
}

} /* namespace mp */
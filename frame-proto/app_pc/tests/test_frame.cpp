/**
 * @file test_frame.cpp
 */
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <variant>

#include <gtest/gtest.h>

#include "message/ack_message.hpp"
#include "message/cmd_message.hpp"
#include "message/ctrl_message.hpp"
#include "message/data_message.hpp"
#include "frame/frame_parser.hpp"
#include "frame/frame_codec.hpp"
#include "frame/crc16.hpp"

TEST(FrameTest, RoundTrip) {
  /* Arrange */

  const mp::CmdMessage tx_msg{1, mp::CmdId::SetLedDuty, 0x12, 0x3456};
  std::array<std::uint8_t, mp::FrameCodec::kMaxFrameSize> tx_buf{};
  mp::FrameParser parser;
  mp::AnyMessage rx_msg;

  /* Act */
  const mp::EncodeResult enc = mp::FrameCodec::encode(tx_msg, tx_buf);
  ASSERT_EQ(enc.error, mp::CodecError::Ok);
  ASSERT_EQ(enc.bytes_written,
            mp::FrameCodec::kOverHead + tx_msg.serialized_size());

  for (std::size_t i = 0; i < enc.bytes_written; i++) {
    const mp::ParseStatusInfo step = parser.feed(tx_buf[i], rx_msg);
    if (i + 1U < enc.bytes_written) {
      EXPECT_EQ(step.status, mp::ParseStatus::InProgress);
      EXPECT_EQ(step.error, mp::CodecError::Ok);
    } else {
      ASSERT_EQ(step.status, mp::ParseStatus::FrameReady);
      EXPECT_EQ(step.error, mp::CodecError::Ok);
    }
  }

  /* Assert */
  const auto *decoded = std::get_if<mp::CmdMessage>(&rx_msg);
  ASSERT_NE(decoded, nullptr);
  EXPECT_EQ(decoded->seq, tx_msg.seq);
  EXPECT_EQ(decoded->cmd_id, tx_msg.cmd_id);
  EXPECT_EQ(decoded->channel_mask, tx_msg.channel_mask);
  EXPECT_EQ(decoded->duty, tx_msg.duty);
}

TEST(FrameTest, Crc16ReferenceVector) {
  /* Arrange */
  constexpr std::array<std::uint8_t, 9> kData{'1', '2', '3', '4', '5',
                                              '6', '7', '8', '9'};
  /* Act */
  static_assert(mp::crc16_ccitt(kData) == 0x29B1U);
  /* Assert */
  EXPECT_EQ(mp::crc16_ccitt(kData), 0x29B1U);
}

TEST(FrameTest, IgnoresNoiseAndDoubleSof) {
  /* Arrange */
  const mp::AckMessage tx_msg{7, 0x03, mp::AckId::Busy};
  std::array<std::uint8_t, mp::FrameCodec::kMaxFrameSize> tx_buf{};
  mp::FrameParser parser;
  mp::AnyMessage rx_msg;
  const std::array<std::uint8_t, 4> noise{0x00, 0xFF, 0x55,
                                          mp::FrameCodec::kSof0};
  
  /* Act */
  const auto enc = mp::FrameCodec::encode(tx_msg, tx_buf);
  ASSERT_EQ(enc.error, mp::CodecError::Ok);

  for (const std::uint8_t byte : noise) {
    EXPECT_EQ(parser.feed(byte, rx_msg).status, mp::ParseStatus::InProgress);
  }

  mp::ParseStatusInfo last{};
  for (const std::uint8_t byte : std::span{tx_buf}.first(enc.bytes_written)) {
    last = parser.feed(byte, rx_msg);
  }

  /* Assert */
  ASSERT_EQ(last.status, mp::ParseStatus::FrameReady);
  const auto *decoded = std::get_if<mp::AckMessage>(&rx_msg);
  ASSERT_NE(decoded, nullptr);
  EXPECT_EQ(decoded->seq, 7);
  EXPECT_EQ(decoded->ack_seq, tx_msg.ack_seq);
  EXPECT_EQ(decoded->ack_id, tx_msg.ack_id);
}

TEST(FrameTest, RejectsCorruptedFrameAndPreservesOutMsg) {
  /* Arrange */
  const mp::CmdMessage tx_msg{2, mp::CmdId::ResetLed, 0x12};
  std::array<std::uint8_t, mp::FrameCodec::kMaxFrameSize> tx_buf{};

  mp::FrameParser parser;
  mp::AnyMessage rx_msg;

  /* Act */
  const auto enc = mp::FrameCodec::encode(tx_msg, tx_buf);
  ASSERT_EQ(enc.error, mp::CodecError::Ok);

  tx_buf[mp::FrameCodec::kHeaderSize] ^= 0x01U;

  rx_msg.emplace<mp::CtrlMessage>(9, mp::CtrlId::Pong);

  mp::ParseStatusInfo last{};
  for (const std::uint8_t byte : std::span{tx_buf}.first(enc.bytes_written)) {
    last = parser.feed(byte, rx_msg);
  }

  /* Assert */
  EXPECT_EQ(last.status, mp::ParseStatus::Error);
  EXPECT_EQ(last.error, mp::CodecError::InvalidCrc);

  const auto *preserved = std::get_if<mp::CtrlMessage>(&rx_msg);
  ASSERT_NE(preserved, nullptr);
  EXPECT_EQ(preserved->seq, 9);
  EXPECT_EQ(preserved->ctrl_id, mp::CtrlId::Pong);
}

TEST(FrameTest, DecodesTwoGluedFrames) {
  /* Arrange */
  mp::CtrlMessage first{10, mp::CtrlId::Ping};
  const mp::AckMessage second{11, 10, mp::AckId::Ok};

  std::array<std::uint8_t, mp::FrameCodec::kMaxFrameSize> f1{};
  std::array<std::uint8_t, mp::FrameCodec::kMaxFrameSize> f2{};

  mp::FrameParser parser;
  mp::AnyMessage rx_msg;

  /* Act */
  const auto e1 = mp::FrameCodec::encode(first, f1);
  const auto e2 = mp::FrameCodec::encode(second, f2);
  ASSERT_EQ(e1.error, mp::CodecError::Ok);
  ASSERT_EQ(e2.error, mp::CodecError::Ok);

  mp::ParseStatusInfo last{};
  for (const std::uint8_t byte : std::span{f1}.first(e1.bytes_written)) {
    last = parser.feed(byte, rx_msg);
  }
  ASSERT_EQ(last.status, mp::ParseStatus::FrameReady);
  ASSERT_NE(std::get_if<mp::CtrlMessage>(&rx_msg), nullptr);

  for (const std::uint8_t byte : std::span{f2}.first(e2.bytes_written)) {
    last = parser.feed(byte, rx_msg);
  }
  ASSERT_EQ(last.status, mp::ParseStatus::FrameReady);
  const auto *ack = std::get_if<mp::AckMessage>(&rx_msg);
  /* Assert */

  ASSERT_NE(ack, nullptr);
  EXPECT_EQ(ack->seq, 11);
  EXPECT_EQ(ack->ack_seq, 10);
}

TEST(FrameTest, EmptyPayloadAndEncodeBufferTooSmall) {
  const mp::DataMessage empty_msg{4, {}};
  std::array<std::uint8_t, mp::FrameCodec::kOverHead - 1U> too_small{};

  std::array<std::uint8_t, mp::FrameCodec::kMaxFrameSize> tx_buf{};

  mp::FrameParser parser;
  mp::AnyMessage rx_msg;

  /* Act */
  const auto enc = mp::FrameCodec::encode(empty_msg, tx_buf);
  ASSERT_EQ(enc.error, mp::CodecError::Ok);
  ASSERT_EQ(enc.bytes_written, mp::FrameCodec::kOverHead);

  mp::ParseStatusInfo last{};
  for (const std::uint8_t byte : std::span{tx_buf}.first(enc.bytes_written)) {
    last = parser.feed(byte, rx_msg);
  }

  /* Assert */
  EXPECT_EQ(mp::FrameCodec::encode(empty_msg, too_small).error,
            mp::CodecError::BufferTooSmall);
  
  ASSERT_EQ(last.status, mp::ParseStatus::FrameReady);
  const auto *decoded = std::get_if<mp::DataMessage>(&rx_msg);
  ASSERT_NE(decoded, nullptr);
  EXPECT_EQ(decoded->seq, 4);
  EXPECT_TRUE(decoded->payload().empty());
}


/**
 * @file test_messages.cpp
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

TEST(FrameTest, RoundTrip) {
  /* Arrange */

  const mp::CmdMessage tx_msg{1, mp::CmdId::ResetGpio, 0x1234};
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
  EXPECT_EQ(decoded->arg, tx_msg.arg);
}



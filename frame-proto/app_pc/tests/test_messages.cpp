/**
 * @file test_messages.cpp
 */
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

#include <gtest/gtest.h>

#include "message/ack_message.hpp"
#include "message/cmd_message.hpp"
#include "message/ctrl_message.hpp"
#include "message/data_message.hpp"

TEST(CmdMessageTest, SerializeExactBytesLittleEndian) {
  /* Arrange */
  const mp::CmdMessage msg{1, mp::CmdId::SetLedDuty, 0xFF, 0x1234};
  std::array<std::uint8_t, 4> buf{};

  /* Act */
  const mp::CodecError err = msg.serialize(buf);

  /* Assert */
  EXPECT_EQ(err, mp::CodecError::Ok);
  EXPECT_EQ(msg.serialized_size(), 4U);
  EXPECT_EQ(buf[0], static_cast<std::uint8_t>(mp::CmdId::SetLedDuty));
  EXPECT_EQ(buf[1], 0xFF);
  EXPECT_EQ(buf[2], 0x34);
  EXPECT_EQ(buf[3], 0x12);
}

TEST(CmdMessageTest, RoundTrip) {
  /* Arrange */
  const mp::CmdMessage original = mp::CmdMessage::set_led_duty(7, 0x34, 0x1256);
  mp::CmdMessage decoded{0};
  std::array<std::uint8_t, 8> buf{};

  /* Act */
  const mp::CodecError err = original.serialize(buf);
  const mp::CodecError err2 = decoded.deserialize(std::span{buf}.first(original.serialized_size()));

  /* Assert */
  EXPECT_EQ(err, mp::CodecError::Ok);
  EXPECT_EQ(err2, mp::CodecError::Ok);
  EXPECT_EQ(decoded.cmd_id, original.cmd_id);
  EXPECT_EQ(decoded.channel_mask, original.channel_mask);
  EXPECT_EQ(decoded.duty, original.duty);
}

TEST(CmdMessageTest, Validation) {
  /* Arrange */
  /* ToTest:
   *    BufferTooSmall(serialize),
   *    InvalidLength, InvalidArg (deserialize)
   */
  const mp::CmdMessage msg1 = mp::CmdMessage::set_led_duty(4, 0xFF, 0x1234);
  std::array<std::uint8_t, 2> buf1{};

  const std::array<std::uint8_t, 4> buf2 {0x11, 0x22, 0x33, 0x44};
  mp::CmdMessage msg2{2};

  const std::array<std::uint8_t, 2> buf3{0x01, 0x02};
  mp::CmdMessage msg3{3};

  /* Act */
  mp::CodecError err1 = msg1.serialize(buf1);
  mp::CodecError err2 = msg2.deserialize(buf2);
  mp::CodecError err3 = msg3.deserialize(buf3);

  /* Assert */
  EXPECT_EQ(err1, mp::CodecError::BufferTooSmall);
  EXPECT_EQ(err2, mp::CodecError::InvalidArg);
  EXPECT_EQ(err3, mp::CodecError::InvalidLength);
}

TEST(AckMessageTest, SerializePayload) {
  /* Arrange */
  const mp::AckMessage msg{1, 0x04, mp::AckId::InvalidArg};
  std::array<std::uint8_t, 2> buf{};

  /* Act */
  const mp::CodecError err = msg.serialize(buf);

  /* Assert */
  EXPECT_EQ(err, mp::CodecError::Ok);
  EXPECT_EQ(msg.serialized_size(), 2U);
  EXPECT_EQ(buf[0], msg.ack_seq);
  EXPECT_EQ(buf[1], static_cast<std::uint8_t>(msg.ack_id));
}

TEST(AckMessageTest, RoundTrip) {
  /* Arrange */
  const mp::AckMessage original{1, 0x08, mp::AckId::InvalidArg};
  mp::AckMessage decoded{0};

  std::array<std::uint8_t, 8> buf{};
  /* Act */
  mp::CodecError err = original.serialize(buf);
  mp::CodecError err2 = decoded.deserialize(std::span{buf}.first(original.serialized_size()));

  /* Assert */
  EXPECT_EQ(err, mp::CodecError::Ok);
  EXPECT_EQ(err2, mp::CodecError::Ok);
  EXPECT_EQ(decoded.ack_seq, original.ack_seq);
  EXPECT_EQ(decoded.ack_id, original.ack_id);
}

TEST(AckMessageTest, Validation) {
  /* Arrange */
  const mp::AckMessage msg1{1, 0x07, mp::AckId::Busy};
  std::array<std::uint8_t, 1> buf1{};

  mp::AckMessage msg2{2};
  const std::array<std::uint8_t, 3> buf2{0x0F, 0x01};

  mp::AckMessage msg3{3};
  const std::array<std::uint8_t, 2> buf3{0x07, 0xFF};

  /* Act */
  mp::CodecError err1 = msg1.serialize(buf1);
  mp::CodecError err2 = msg2.deserialize(buf2);
  mp::CodecError err3 = msg3.deserialize(buf3);

  /* Assert */
  EXPECT_EQ(err1, mp::CodecError::BufferTooSmall);
  EXPECT_EQ(err2, mp::CodecError::InvalidLength);
  EXPECT_EQ(err3, mp::CodecError::InvalidArg);
}

TEST(CtrlMessageTest, RoundTrip) {
  /* Arrange */
  const mp::CtrlMessage msg{1, mp::CtrlId::Ping};
  mp::CtrlMessage msg2{2};

  std::array<std::uint8_t, 1> buf{};

  /* Act */
  mp::CodecError err = msg.serialize(buf);
  mp::CodecError err2 = msg2.deserialize(buf);

  /* Assert */
  EXPECT_EQ(err, mp::CodecError::Ok);
  EXPECT_EQ(err2, mp::CodecError::Ok);
  EXPECT_EQ(msg2.ctrl_id, mp::CtrlId::Ping);
}

TEST(CtrlMessageTest, Validation) {
  /* Arrange */
  mp::CtrlMessage msg1{1};
  const std::array<std::uint8_t, 4> buf1{0x01, 0x02, 0x03, 0x04};

  mp::CtrlMessage msg2{2};
  const std::array<std::uint8_t, 1> buf2{0x0F};

  mp::CtrlMessage msg_tx{3, mp::CtrlId::Pong};

  /* Act */
  const mp::CodecError err1 = msg1.deserialize(buf1);
  const mp::CodecError err2 = msg2.deserialize(buf2);
  const mp::CodecError err_tx = msg_tx.serialize(std::span<std::uint8_t>{});
  /* Assert */

  EXPECT_EQ(err1, mp::CodecError::InvalidLength);
  EXPECT_EQ(err2, mp::CodecError::InvalidArg);
  EXPECT_EQ(err_tx, mp::CodecError::BufferTooSmall);
}

TEST(DataMessageTest, RoundTrip) {
  /* Arrange */
  const std::array<std::uint8_t, 8> data_in {0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08};
  const mp::DataMessage msg{1, data_in};
  mp::DataMessage msg2{2};
  std::array<std::uint8_t, mp::DataMessage::kMaxDataLen> buf{};

  /* Act */
  const mp::CodecError err = msg.serialize(buf);
  const mp::CodecError err2 = msg2.deserialize(std::span{buf}.first(msg.serialized_size()));

  /* Assert */
  EXPECT_EQ(err, mp::CodecError::Ok);
  EXPECT_EQ(err2, mp::CodecError::Ok);
  EXPECT_EQ(msg2.serialized_size(), data_in.size());
  EXPECT_TRUE(std::ranges::equal(msg2.payload(), data_in));
}

TEST(DataMessageTest, Validation) {
  /* Arrange */
  const std::array<std::uint8_t, 4> data_too_small{0x00, 0x01, 0x02, 0x03};
  const mp::DataMessage msg_too_small{1, data_too_small};
  std::array<std::uint8_t, 3> buf_too_small {};

  const std::array<std::uint8_t, 33> data_overflow_in{};
  mp::DataMessage msg_overflow_in{2};

  std::array<std::uint8_t, mp::DataMessage::kMaxDataLen + 1> data_overflow_out{};
  for (int i = 0; i < mp::DataMessage::kMaxDataLen + 1; i++) {
    data_overflow_out[i] = static_cast<std::uint8_t>(i);
  }
  const mp::DataMessage msg_overflow_out_tx{3, data_overflow_out};
  mp::DataMessage msg_overflow_out_rx{4};
  std::array<std::uint8_t, mp::DataMessage::kMaxDataLen> buf_overflow_out{};

  const mp::DataMessage msg_empty{5, {}};
  std::array<std::uint8_t, mp::DataMessage::kMaxDataLen> buf_empty{};
  mp::DataMessage msg_empty_rx{6};
  
  /* Act */
  const mp::CodecError err_too_small = msg_too_small.serialize(buf_too_small);
  const mp::CodecError err_overflow_in = msg_overflow_in.deserialize(data_overflow_in);
  const mp::CodecError err_overflow_tx =
      msg_overflow_out_tx.serialize(buf_overflow_out);
  const mp::CodecError err_overflow_rx =
      msg_overflow_out_rx.deserialize(buf_overflow_out);
  const mp::CodecError err_empty_tx = msg_empty.serialize(buf_empty);
  const mp::CodecError err_empty_rx = msg_empty_rx.deserialize(std::span<const std::uint8_t> {});
  
  /* Assert */
  EXPECT_EQ(err_too_small, mp::CodecError::BufferTooSmall);
  EXPECT_EQ(err_overflow_in, mp::CodecError::InvalidLength);
  EXPECT_EQ(err_overflow_rx, mp::CodecError::Ok);
  EXPECT_EQ(err_overflow_tx, mp::CodecError::Ok);
  EXPECT_EQ(msg_overflow_out_tx.serialized_size(),
            mp::DataMessage::kMaxDataLen);
  EXPECT_EQ(msg_overflow_out_rx.serialized_size(),
            mp::DataMessage::kMaxDataLen);
  EXPECT_TRUE(std::ranges::equal(msg_overflow_out_rx.payload(),
                                 std::span{data_overflow_out}.first(
                                     msg_overflow_out_tx.serialized_size())));
  EXPECT_EQ(err_empty_tx, mp::CodecError::Ok);
  EXPECT_EQ(err_empty_rx, mp::CodecError::Ok);
  EXPECT_TRUE(msg_empty.payload().empty());
  EXPECT_TRUE(msg_empty_rx.payload().empty());
}

TEST(MessagePolymorphismTest, SerializeThroughBaseReference) {
  std::array<std::uint8_t, 64> buf{};

  auto check_via_base = [&](const mp::Message &msg,
                            mp::MessageType expected_type,
                            std::size_t expected_size) {
    EXPECT_EQ(msg.type(), expected_type);
    EXPECT_EQ(msg.serialized_size(), expected_size);
    EXPECT_EQ(msg.serialize(buf), mp::CodecError::Ok);
  };

  const mp::CmdMessage cmd{1, mp::CmdId::ResetLed, 0x01, 0x00};
  const mp::CtrlMessage ctrl{2, mp::CtrlId::Ping};
  const mp::AckMessage ack{3, 1, mp::AckId::Ok};
  const std::array<std::uint8_t, 3> sample{0xAA, 0xBB, 0xCC};
  const mp::DataMessage data{4, sample};

  check_via_base(cmd, mp::MessageType::Command, 4);
  check_via_base(ctrl, mp::MessageType::Control, 1);
  check_via_base(ack, mp::MessageType::Ack, 2);
  check_via_base(data, mp::MessageType::Data, 3);
}


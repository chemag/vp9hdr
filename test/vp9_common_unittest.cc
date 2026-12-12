/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "vp9_common.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "rtc_common.h"

namespace vp9hdr {

class Vp9CommonTest : public ::testing::Test {
 public:
  Vp9CommonTest() {}
  ~Vp9CommonTest() override {}
};

TEST_F(Vp9CommonTest, TestFrameTypeToString) {
  EXPECT_EQ("KEY_FRAME", FrameTypeToString(KEY_FRAME));
  EXPECT_EQ("NON_KEY_FRAME", FrameTypeToString(NON_KEY_FRAME));
  EXPECT_EQ("invalid", FrameTypeToString(2));
}

TEST_F(Vp9CommonTest, TestColorSpaceToString) {
  EXPECT_EQ("CS_UNKNOWN", ColorSpaceToString(CS_UNKNOWN));
  EXPECT_EQ("CS_BT_601", ColorSpaceToString(CS_BT_601));
  EXPECT_EQ("CS_BT_709", ColorSpaceToString(CS_BT_709));
  EXPECT_EQ("CS_SMPTE_170", ColorSpaceToString(CS_SMPTE_170));
  EXPECT_EQ("CS_SMPTE_240", ColorSpaceToString(CS_SMPTE_240));
  EXPECT_EQ("CS_BT_2020", ColorSpaceToString(CS_BT_2020));
  EXPECT_EQ("CS_RESERVED", ColorSpaceToString(CS_RESERVED));
  EXPECT_EQ("CS_RGB", ColorSpaceToString(CS_RGB));
  EXPECT_EQ("invalid", ColorSpaceToString(8));
}

TEST_F(Vp9CommonTest, TestColorRangeToString) {
  EXPECT_EQ("studio_swing", ColorRangeToString(STUDIO_SWING));
  EXPECT_EQ("full_swing", ColorRangeToString(FULL_SWING));
  EXPECT_EQ("invalid", ColorRangeToString(2));
}

TEST_F(Vp9CommonTest, TestInterpolationFilterToString) {
  // 7.2.7: EIGHTTAP is 0, EIGHTTAP_SMOOTH is 1
  EXPECT_EQ("EIGHTTAP", InterpolationFilterToString(0));
  EXPECT_EQ("EIGHTTAP_SMOOTH", InterpolationFilterToString(1));
  EXPECT_EQ("EIGHTTAP_SHARP", InterpolationFilterToString(2));
  EXPECT_EQ("BILINEAR", InterpolationFilterToString(3));
  EXPECT_EQ("SWITCHABLE", InterpolationFilterToString(4));
  EXPECT_EQ("invalid", InterpolationFilterToString(5));
}

TEST_F(Vp9CommonTest, TestReadSignedInteger) {
  // s(6): 000010 0 (2), 000011 1 (-3), s(4): 1111 1 (-15)
  const uint8_t buffer[] = {0x08, 0x1f, 0xe0};
  BitBuffer bit_buffer(buffer, arraysize(buffer));
  int32_t value = 0;
  EXPECT_TRUE(read_signed_integer(&bit_buffer, 6, value));
  EXPECT_EQ(2, value);
  EXPECT_TRUE(read_signed_integer(&bit_buffer, 6, value));
  EXPECT_EQ(-3, value);
  EXPECT_TRUE(read_signed_integer(&bit_buffer, 4, value));
  EXPECT_EQ(-15, value);
  // not enough bits left (7 bits left, s(7) needs 8)
  EXPECT_FALSE(read_signed_integer(&bit_buffer, 7, value));
  // n too large
  BitBuffer bit_buffer2(buffer, arraysize(buffer));
  EXPECT_FALSE(read_signed_integer(&bit_buffer2, 17, value));
}

TEST_F(Vp9CommonTest, TestUnimplementedCount) {
  reset_unimplemented_count();
  EXPECT_EQ(0, get_unimplemented_count());
  report_unimplemented("foo()", "bar()");
  report_unimplemented("foo()", "bar()");
  EXPECT_EQ(2, get_unimplemented_count());
  reset_unimplemented_count();
  EXPECT_EQ(0, get_unimplemented_count());
}

class Vp9CommonBitBufferTest : public ::testing::Test {
 public:
  Vp9CommonBitBufferTest() {}
  ~Vp9CommonBitBufferTest() override {}
};

TEST_F(Vp9CommonBitBufferTest, TestReadExponentialGolombRewindsOnFailure) {
  // 40 leading zero bits, so zero_bit_count reaches 40 and the value would
  // be 41 bits wide, past the 32 bit cap, and the read fails. Counting
  // those zeros consumed them, so the failure path has to rewind: a caller
  // that tries a different syntax element after a failed read must see
  // the bit buffer where it left it.
  //
  // Note this only discriminates in a build with NDEBUG defined. The
  // rewind used to sit inside RTC_CHECK(), which is assert(), so it did
  // run in a debug build and did not in a release one.
  const uint8_t buffer[] = {0x00, 0x00, 0x00, 0x00, 0x00};
  BitBuffer bit_buffer(buffer, sizeof(buffer));

  size_t byte_offset = 0;
  size_t bit_offset = 0;
  bit_buffer.GetCurrentOffset(&byte_offset, &bit_offset);
  EXPECT_EQ(0, byte_offset);
  EXPECT_EQ(0, bit_offset);

  uint32_t val = 0;
  EXPECT_FALSE(bit_buffer.ReadExponentialGolomb(val));

  bit_buffer.GetCurrentOffset(&byte_offset, &bit_offset);
  EXPECT_EQ(0, byte_offset);
  EXPECT_EQ(0, bit_offset);
}

}  // namespace vp9hdr

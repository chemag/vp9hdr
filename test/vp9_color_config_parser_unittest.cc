/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "vp9_color_config_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "rtc_common.h"
#include "vp9_common.h"

namespace vp9hdr {

class Vp9ColorConfigParserTest : public ::testing::Test {
 public:
  Vp9ColorConfigParserTest() {}
  ~Vp9ColorConfigParserTest() override {}
};

TEST_F(Vp9ColorConfigParserTest, TestSampleProfile0) {
  // color_config() from the key frame of media/vp9_p0_420_8bit.ivf
  // (bytes 4-7 of the frame, right after frame_sync_code())
  // fuzzer::conv: data
  const uint8_t buffer[] = {0x40, 0x0a, 0xf0, 0x08};
  // fuzzer::conv: begin
  auto color_config =
      Vp9ColorConfigParser::ParseColorConfig(buffer, arraysize(buffer), 0);
  // fuzzer::conv: end

  ASSERT_TRUE(color_config != nullptr);
  EXPECT_EQ(0, color_config->profile);
  EXPECT_EQ(0, color_config->ten_or_twelve_bit);
  EXPECT_EQ(8, color_config->bit_depth);
  EXPECT_EQ(CS_BT_709, color_config->color_space);
  EXPECT_EQ(STUDIO_SWING, color_config->color_range);
  EXPECT_EQ(1, color_config->subsampling_x);
  EXPECT_EQ(1, color_config->subsampling_y);
  EXPECT_EQ(0, color_config->reserved_zero);
}

TEST_F(Vp9ColorConfigParserTest, TestSampleProfile1) {
  // color_config() from the key frame of media/vp9_p1_444_8bit.ivf
  // fuzzer::conv: data
  const uint8_t buffer[] = {0x40, 0x01, 0x5e, 0x01};
  // fuzzer::conv: begin
  auto color_config =
      Vp9ColorConfigParser::ParseColorConfig(buffer, arraysize(buffer), 1);
  // fuzzer::conv: end

  ASSERT_TRUE(color_config != nullptr);
  EXPECT_EQ(1, color_config->profile);
  EXPECT_EQ(8, color_config->bit_depth);
  EXPECT_EQ(CS_BT_709, color_config->color_space);
  EXPECT_EQ(STUDIO_SWING, color_config->color_range);
  EXPECT_EQ(0, color_config->subsampling_x);
  EXPECT_EQ(0, color_config->subsampling_y);
  EXPECT_EQ(0, color_config->reserved_zero);
}

TEST_F(Vp9ColorConfigParserTest, TestSampleProfile2) {
  // color_config() from the key frame of media/vp9_p2_420_10bit.ivf
  // fuzzer::conv: data
  const uint8_t buffer[] = {0x28, 0x05, 0x78, 0x04};
  // fuzzer::conv: begin
  auto color_config =
      Vp9ColorConfigParser::ParseColorConfig(buffer, arraysize(buffer), 2);
  // fuzzer::conv: end

  ASSERT_TRUE(color_config != nullptr);
  EXPECT_EQ(2, color_config->profile);
  EXPECT_EQ(0, color_config->ten_or_twelve_bit);
  EXPECT_EQ(10, color_config->bit_depth);
  EXPECT_EQ(CS_BT_709, color_config->color_space);
  EXPECT_EQ(FULL_SWING, color_config->color_range);
  EXPECT_EQ(1, color_config->subsampling_x);
  EXPECT_EQ(1, color_config->subsampling_y);
}

TEST_F(Vp9ColorConfigParserTest, TestProfile3Sample12Bit422) {
  // hand-crafted: ten_or_twelve_bit: 1, color_space: 2, color_range: 1,
  // subsampling_x: 1, subsampling_y: 0, reserved_zero: 0
  // fuzzer::conv: data
  const uint8_t buffer[] = {0xac};
  // fuzzer::conv: begin
  auto color_config =
      Vp9ColorConfigParser::ParseColorConfig(buffer, arraysize(buffer), 3);
  // fuzzer::conv: end

  ASSERT_TRUE(color_config != nullptr);
  EXPECT_EQ(1, color_config->ten_or_twelve_bit);
  EXPECT_EQ(12, color_config->bit_depth);
  EXPECT_EQ(CS_BT_709, color_config->color_space);
  EXPECT_EQ(FULL_SWING, color_config->color_range);
  EXPECT_EQ(1, color_config->subsampling_x);
  EXPECT_EQ(0, color_config->subsampling_y);
}

TEST_F(Vp9ColorConfigParserTest, TestRgb) {
  // hand-crafted: color_space: CS_RGB, reserved_zero: 0
  const uint8_t buffer[] = {0xe0};

  // profile 1: valid, 4:4:4, full range
  auto color_config =
      Vp9ColorConfigParser::ParseColorConfig(buffer, arraysize(buffer), 1);
  ASSERT_TRUE(color_config != nullptr);
  EXPECT_EQ(CS_RGB, color_config->color_space);
  EXPECT_EQ(FULL_SWING, color_config->color_range);
  EXPECT_EQ(0, color_config->subsampling_x);
  EXPECT_EQ(0, color_config->subsampling_y);

  // profile 0: CS_RGB is not allowed when profile_low_bit is 0
  color_config =
      Vp9ColorConfigParser::ParseColorConfig(buffer, arraysize(buffer), 0);
  EXPECT_TRUE(color_config == nullptr);
}

TEST_F(Vp9ColorConfigParserTest, TestInvalid) {
  // profile 1 with 4:2:0 subsampling (subsampling_x: 1, subsampling_y: 1)
  const uint8_t buffer420[] = {0x4c};
  EXPECT_TRUE(Vp9ColorConfigParser::ParseColorConfig(
                  buffer420, arraysize(buffer420), 1) == nullptr);

  // profile 1 with reserved_zero: 1
  const uint8_t buffer_reserved[] = {0x42};
  EXPECT_TRUE(Vp9ColorConfigParser::ParseColorConfig(
                  buffer_reserved, arraysize(buffer_reserved), 1) == nullptr);

  // invalid profile
  const uint8_t buffer[] = {0x40};
  EXPECT_TRUE(Vp9ColorConfigParser::ParseColorConfig(buffer, arraysize(buffer),
                                                     4) == nullptr);

  // truncated (profile 1 needs 7 bits, and we have 0)
  EXPECT_TRUE(Vp9ColorConfigParser::ParseColorConfig(buffer, 0, 1) == nullptr);
}

}  // namespace vp9hdr

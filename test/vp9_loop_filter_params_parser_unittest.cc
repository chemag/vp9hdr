/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "vp9_loop_filter_params_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "rtc_common.h"
#include "vp9_common.h"

namespace vp9hdr {

class Vp9LoopFilterParamsParserTest : public ::testing::Test {
 public:
  Vp9LoopFilterParamsParserTest() {}
  ~Vp9LoopFilterParamsParserTest() override {}
};

TEST_F(Vp9LoopFilterParamsParserTest, TestSampleKeyFrame) {
  // loop_filter_params() from the key frame of media/vp9_p0_420_8bit.ivf
  // (bits 73-110 of the frame), realigned to a byte boundary
  // fuzzer::conv: data
  const uint8_t buffer[] = {0x18, 0x70, 0x48, 0x38, 0x30};
  // fuzzer::conv: begin
  auto loop_filter_params = Vp9LoopFilterParamsParser::ParseLoopFilterParams(
      buffer, arraysize(buffer));
  // fuzzer::conv: end

  ASSERT_TRUE(loop_filter_params != nullptr);
  EXPECT_EQ(6, loop_filter_params->loop_filter_level);
  EXPECT_EQ(0, loop_filter_params->loop_filter_sharpness);
  EXPECT_EQ(1, loop_filter_params->loop_filter_delta_enabled);
  EXPECT_EQ(1, loop_filter_params->loop_filter_delta_update);
  EXPECT_THAT(loop_filter_params->update_ref_delta,
              ::testing::ElementsAreArray({1, 0, 1, 1}));
  EXPECT_THAT(loop_filter_params->loop_filter_ref_deltas,
              ::testing::ElementsAreArray({1, 0, -1, -1}));
  EXPECT_THAT(loop_filter_params->update_mode_delta,
              ::testing::ElementsAreArray({0, 0}));
  EXPECT_THAT(loop_filter_params->loop_filter_mode_deltas,
              ::testing::ElementsAreArray({0, 0}));
}

TEST_F(Vp9LoopFilterParamsParserTest, TestSampleKeyFrameInPlace) {
  // the first bytes of the key frame of media/vp9_p0_420_8bit.ivf:
  // loop_filter_params() starts at bit 73, and quantization_params() at
  // bit 111
  const uint8_t buffer[] = {0x82, 0x49, 0x83, 0x42, 0x40, 0x0a,
                            0xf0, 0x08, 0xf6, 0x0c, 0x38, 0x24,
                            0x1c, 0x18, 0x52, 0x00, 0x05, 0x60};
  BitBuffer bit_buffer(buffer, arraysize(buffer));
  ASSERT_TRUE(bit_buffer.ConsumeBits(73));

  auto loop_filter_params =
      Vp9LoopFilterParamsParser::ParseLoopFilterParams(&bit_buffer);
  ASSERT_TRUE(loop_filter_params != nullptr);
  EXPECT_EQ(6, loop_filter_params->loop_filter_level);
  EXPECT_THAT(loop_filter_params->loop_filter_ref_deltas,
              ::testing::ElementsAreArray({1, 0, -1, -1}));
  size_t byte_offset = 0;
  size_t bit_offset = 0;
  bit_buffer.GetCurrentOffset(&byte_offset, &bit_offset);
  EXPECT_EQ(111, byte_offset * 8 + bit_offset);
}

TEST_F(Vp9LoopFilterParamsParserTest, TestSampleInterFrame) {
  // loop_filter_params() from the third frame of media/vp9_p0_420_8bit.ivf
  // (bits 40-50 of the frame), realigned to a byte boundary
  // fuzzer::conv: data
  const uint8_t buffer[] = {0x44, 0x40};
  // fuzzer::conv: begin
  auto loop_filter_params = Vp9LoopFilterParamsParser::ParseLoopFilterParams(
      buffer, arraysize(buffer));
  // fuzzer::conv: end

  ASSERT_TRUE(loop_filter_params != nullptr);
  EXPECT_EQ(17, loop_filter_params->loop_filter_level);
  EXPECT_EQ(0, loop_filter_params->loop_filter_sharpness);
  EXPECT_EQ(1, loop_filter_params->loop_filter_delta_enabled);
  EXPECT_EQ(0, loop_filter_params->loop_filter_delta_update);
  EXPECT_THAT(loop_filter_params->update_ref_delta,
              ::testing::ElementsAreArray({0, 0, 0, 0}));
}

TEST_F(Vp9LoopFilterParamsParserTest, TestModeDeltas) {
  // hand-crafted: loop_filter_level: 63, loop_filter_sharpness: 7, deltas
  // enabled and updated, ref deltas { - 5 - - }, mode deltas { -2 3 }
  // fuzzer::conv: data
  const uint8_t buffer[] = {0xff, 0xe8, 0xa2, 0x16, 0x18};
  // fuzzer::conv: begin
  auto loop_filter_params = Vp9LoopFilterParamsParser::ParseLoopFilterParams(
      buffer, arraysize(buffer));
  // fuzzer::conv: end

  ASSERT_TRUE(loop_filter_params != nullptr);
  EXPECT_EQ(63, loop_filter_params->loop_filter_level);
  EXPECT_EQ(7, loop_filter_params->loop_filter_sharpness);
  EXPECT_THAT(loop_filter_params->update_ref_delta,
              ::testing::ElementsAreArray({0, 1, 0, 0}));
  EXPECT_THAT(loop_filter_params->loop_filter_ref_deltas,
              ::testing::ElementsAreArray({0, 5, 0, 0}));
  EXPECT_THAT(loop_filter_params->update_mode_delta,
              ::testing::ElementsAreArray({1, 1}));
  EXPECT_THAT(loop_filter_params->loop_filter_mode_deltas,
              ::testing::ElementsAreArray({-2, 3}));
}

TEST_F(Vp9LoopFilterParamsParserTest, TestTruncated) {
  const uint8_t buffer[] = {0x18, 0x70, 0x48};
  EXPECT_TRUE(Vp9LoopFilterParamsParser::ParseLoopFilterParams(
                  buffer, arraysize(buffer)) == nullptr);
  EXPECT_TRUE(Vp9LoopFilterParamsParser::ParseLoopFilterParams(buffer, 1) ==
              nullptr);
}

}  // namespace vp9hdr

/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "vp9_segmentation_params_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "rtc_common.h"
#include "vp9_common.h"

namespace vp9hdr {

class Vp9SegmentationParamsParserTest : public ::testing::Test {
 public:
  Vp9SegmentationParamsParserTest() {}
  ~Vp9SegmentationParamsParserTest() override {}
};

TEST_F(Vp9SegmentationParamsParserTest, TestSampleDisabled) {
  // segmentation_params() from the key frame of media/vp9_p0_420_8bit.ivf
  // (bit 122 of the frame), realigned to a byte boundary
  // fuzzer::conv: data
  const uint8_t buffer[] = {0x00};
  // fuzzer::conv: begin
  auto segmentation_params =
      Vp9SegmentationParamsParser::ParseSegmentationParams(buffer,
                                                           arraysize(buffer));
  // fuzzer::conv: end

  ASSERT_TRUE(segmentation_params != nullptr);
  EXPECT_EQ(0, segmentation_params->segmentation_enabled);
  EXPECT_EQ(0, segmentation_params->segmentation_update_map);
  EXPECT_EQ(0, segmentation_params->segmentation_update_data);
}

TEST_F(Vp9SegmentationParamsParserTest, TestSampleCyclicRefresh) {
  // segmentation_params() from the second frame of
  // media/vp9_p0_512x64_er_seg_tiles.ivf (bits 85-213 of the frame),
  // realigned to a byte boundary
  // fuzzer::conv: data
  const uint8_t buffer[] = {0xcc, 0x04, 0x07, 0x01, 0x80, 0xc0,
                            0x6c, 0xd2, 0x08, 0x0c, 0x11, 0xb8,
                            0x8d, 0xc0, 0x00, 0x00, 0x00};
  // fuzzer::conv: begin
  auto segmentation_params =
      Vp9SegmentationParamsParser::ParseSegmentationParams(buffer,
                                                           arraysize(buffer));
  // fuzzer::conv: end

  ASSERT_TRUE(segmentation_params != nullptr);
  EXPECT_EQ(1, segmentation_params->segmentation_enabled);
  EXPECT_EQ(1, segmentation_params->segmentation_update_map);
  EXPECT_THAT(segmentation_params->segmentation_tree_probs_coded,
              ::testing::ElementsAreArray({0, 0, 1, 1, 1, 1, 1}));
  EXPECT_THAT(segmentation_params->segmentation_tree_probs,
              ::testing::ElementsAreArray({255, 255, 128, 1, 128, 128, 128}));
  EXPECT_EQ(1, segmentation_params->segmentation_temporal_update);
  EXPECT_THAT(segmentation_params->segmentation_pred_prob_coded,
              ::testing::ElementsAreArray({1, 1, 1}));
  EXPECT_THAT(segmentation_params->segmentation_pred_prob,
              ::testing::ElementsAreArray({102, 32, 1}));
  EXPECT_EQ(1, segmentation_params->segmentation_update_data);
  EXPECT_EQ(0, segmentation_params->segmentation_abs_or_delta_update);
  for (uint32_t i = 0; i < kMaxSegments; i++) {
    for (uint32_t j = 0; j < kSegLvlMax; j++) {
      // only SEG_LVL_ALT_Q of segments 1 and 2 is enabled, at -27
      bool enabled = (j == 0) && (i == 1 || i == 2);
      EXPECT_EQ(enabled ? 1 : 0, segmentation_params->feature_enabled[i][j]);
      EXPECT_EQ(enabled ? 27 : 0, segmentation_params->feature_value[i][j]);
      EXPECT_EQ(enabled ? 1 : 0, segmentation_params->feature_sign[i][j]);
      EXPECT_EQ(enabled ? -27 : 0, segmentation_params->feature_data[i][j]);
    }
  }
}

TEST_F(Vp9SegmentationParamsParserTest, TestSampleCyclicRefreshInPlace) {
  // the first bytes of the second frame of
  // media/vp9_p0_512x64_er_seg_tiles.ivf: segmentation_params() starts at
  // bit 85, and tile_info() at bit 214
  const uint8_t buffer[] = {0x87, 0x01, 0x02, 0x4a, 0x43, 0xc7, 0x04, 0x83,
                            0x83, 0x1d, 0x06, 0x60, 0x20, 0x38, 0x0c, 0x06,
                            0x03, 0x66, 0x90, 0x40, 0x60, 0x8d, 0xc4, 0x6e,
                            0x00, 0x00, 0x02, 0x00, 0x13, 0x7d};
  BitBuffer bit_buffer(buffer, arraysize(buffer));
  ASSERT_TRUE(bit_buffer.ConsumeBits(85));

  auto segmentation_params =
      Vp9SegmentationParamsParser::ParseSegmentationParams(&bit_buffer);
  ASSERT_TRUE(segmentation_params != nullptr);
  EXPECT_EQ(1, segmentation_params->segmentation_enabled);
  EXPECT_EQ(-27, segmentation_params->feature_data[1][0]);
  size_t byte_offset = 0;
  size_t bit_offset = 0;
  bit_buffer.GetCurrentOffset(&byte_offset, &bit_offset);
  EXPECT_EQ(214, byte_offset * 8 + bit_offset);
}

TEST_F(Vp9SegmentationParamsParserTest, TestAbsoluteFeatures) {
  // hand-crafted: segmentation_update_map: 0, segmentation_update_data: 1,
  // segmentation_abs_or_delta_update: 1, and every feature of segment 0
  // enabled (SEG_LVL_ALT_Q: 100, SEG_LVL_ALT_L: 63, SEG_LVL_REF_FRAME: 2,
  // SEG_LVL_SKIP)
  // fuzzer::conv: data
  const uint8_t buffer[] = {0xbb, 0x23, 0xfb, 0x40, 0x00, 0x00, 0x00};
  // fuzzer::conv: begin
  auto segmentation_params =
      Vp9SegmentationParamsParser::ParseSegmentationParams(buffer,
                                                           arraysize(buffer));
  // fuzzer::conv: end

  ASSERT_TRUE(segmentation_params != nullptr);
  EXPECT_EQ(1, segmentation_params->segmentation_enabled);
  EXPECT_EQ(0, segmentation_params->segmentation_update_map);
  EXPECT_THAT(segmentation_params->segmentation_pred_prob,
              ::testing::ElementsAreArray({255, 255, 255}));
  EXPECT_EQ(1, segmentation_params->segmentation_update_data);
  EXPECT_EQ(1, segmentation_params->segmentation_abs_or_delta_update);
  EXPECT_THAT(segmentation_params->feature_enabled[0],
              ::testing::ElementsAreArray({1, 1, 1, 1}));
  EXPECT_THAT(segmentation_params->feature_data[0],
              ::testing::ElementsAreArray({100, 63, 2, 0}));
  for (uint32_t i = 1; i < kMaxSegments; i++) {
    EXPECT_THAT(segmentation_params->feature_enabled[i],
                ::testing::ElementsAreArray({0, 0, 0, 0}));
  }
}

TEST_F(Vp9SegmentationParamsParserTest, TestUpdateMapNoTemporalUpdate) {
  // hand-crafted: segmentation_update_map: 1, no tree probs coded,
  // segmentation_temporal_update: 0, segmentation_update_data: 0
  const uint8_t buffer[] = {0xc0, 0x00};
  auto segmentation_params =
      Vp9SegmentationParamsParser::ParseSegmentationParams(buffer,
                                                           arraysize(buffer));

  ASSERT_TRUE(segmentation_params != nullptr);
  EXPECT_EQ(1, segmentation_params->segmentation_update_map);
  EXPECT_THAT(segmentation_params->segmentation_tree_probs,
              ::testing::ElementsAreArray({255, 255, 255, 255, 255, 255, 255}));
  EXPECT_EQ(0, segmentation_params->segmentation_temporal_update);
  EXPECT_THAT(segmentation_params->segmentation_pred_prob,
              ::testing::ElementsAreArray({255, 255, 255}));
  EXPECT_EQ(0, segmentation_params->segmentation_update_data);
}

TEST_F(Vp9SegmentationParamsParserTest, TestTruncated) {
  const uint8_t buffer[] = {0xcc, 0x04, 0x07, 0x01, 0x80, 0xc0};
  EXPECT_TRUE(Vp9SegmentationParamsParser::ParseSegmentationParams(
                  buffer, arraysize(buffer)) == nullptr);
  EXPECT_TRUE(Vp9SegmentationParamsParser::ParseSegmentationParams(buffer, 0) ==
              nullptr);
}

}  // namespace vp9hdr

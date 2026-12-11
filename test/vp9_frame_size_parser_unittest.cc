/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "vp9_frame_size_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "rtc_common.h"
#include "vp9_common.h"

namespace vp9hdr {

class Vp9FrameSizeParserTest : public ::testing::Test {
 public:
  Vp9FrameSizeParserTest() {}
  ~Vp9FrameSizeParserTest() override {}
};

TEST_F(Vp9FrameSizeParserTest, TestSampleFrameSize) {
  // frame_size() from the key frame of media/vp9_p0_420_8bit.ivf (bits
  // 36-67 of the frame), realigned to a byte boundary
  // fuzzer::conv: data
  const uint8_t buffer[] = {0x00, 0xaf, 0x00, 0x8f};
  // fuzzer::conv: begin
  auto frame_size =
      Vp9FrameSizeParser::ParseFrameSize(buffer, arraysize(buffer));
  // fuzzer::conv: end

  ASSERT_TRUE(frame_size != nullptr);
  EXPECT_EQ(175, frame_size->frame_width_minus_1);
  EXPECT_EQ(143, frame_size->frame_height_minus_1);
  EXPECT_EQ(176, frame_size->frame_width);
  EXPECT_EQ(144, frame_size->frame_height);
}

TEST_F(Vp9FrameSizeParserTest, TestSampleFrameSizeInKeyFrame) {
  // the first bytes of the key frame of media/vp9_p0_420_8bit.ivf:
  // frame_size() starts at bit 36, and render_size() at bit 68
  const uint8_t buffer[] = {0x82, 0x49, 0x83, 0x42, 0x40,
                            0x0a, 0xf0, 0x08, 0xf6};
  BitBuffer bit_buffer(buffer, arraysize(buffer));
  ASSERT_TRUE(bit_buffer.ConsumeBits(36));

  auto frame_size = Vp9FrameSizeParser::ParseFrameSize(&bit_buffer);
  ASSERT_TRUE(frame_size != nullptr);
  EXPECT_EQ(176, frame_size->frame_width);
  EXPECT_EQ(144, frame_size->frame_height);

  auto render_size = Vp9FrameSizeParser::ParseRenderSize(&bit_buffer);
  ASSERT_TRUE(render_size != nullptr);
  EXPECT_EQ(0, render_size->render_and_frame_size_different);
}

TEST_F(Vp9FrameSizeParserTest, TestSampleRenderSize) {
  // render_size() from the key frame of media/vp9_p0_420_8bit.ivf (bit 68),
  // realigned to a byte boundary
  // fuzzer::conv: data
  const uint8_t buffer[] = {0x00};
  // fuzzer::conv: begin
  auto render_size =
      Vp9FrameSizeParser::ParseRenderSize(buffer, arraysize(buffer));
  // fuzzer::conv: end

  ASSERT_TRUE(render_size != nullptr);
  EXPECT_EQ(0, render_size->render_and_frame_size_different);
  EXPECT_EQ(0, render_size->render_width_minus_1);
  EXPECT_EQ(0, render_size->render_height_minus_1);
}

TEST_F(Vp9FrameSizeParserTest, TestRenderSizeDifferent) {
  // hand-crafted: render_and_frame_size_different: 1, 320x240
  // fuzzer::conv: data
  const uint8_t buffer[] = {0x80, 0x9f, 0x80, 0x77, 0x80};
  // fuzzer::conv: begin
  auto render_size =
      Vp9FrameSizeParser::ParseRenderSize(buffer, arraysize(buffer));
  // fuzzer::conv: end

  ASSERT_TRUE(render_size != nullptr);
  EXPECT_EQ(1, render_size->render_and_frame_size_different);
  EXPECT_EQ(319, render_size->render_width_minus_1);
  EXPECT_EQ(239, render_size->render_height_minus_1);
}

TEST_F(Vp9FrameSizeParserTest, TestSampleFrameSizeWithRefs) {
  // frame_size_with_refs() from the third frame of media/vp9_p0_420_8bit.ivf
  // (bits 30-31: found_ref[0]: 1, render_and_frame_size_different: 0),
  // realigned to a byte boundary
  // fuzzer::conv: data
  const uint8_t buffer[] = {0x80};
  // fuzzer::conv: begin
  auto frame_size_with_refs =
      Vp9FrameSizeParser::ParseFrameSizeWithRefs(buffer, arraysize(buffer));
  // fuzzer::conv: end

  ASSERT_TRUE(frame_size_with_refs != nullptr);
  EXPECT_THAT(frame_size_with_refs->found_ref,
              ::testing::ElementsAreArray({1}));
  EXPECT_EQ(0, frame_size_with_refs->found_ref_index);
  EXPECT_TRUE(frame_size_with_refs->frame_size == nullptr);
  ASSERT_TRUE(frame_size_with_refs->render_size != nullptr);
  EXPECT_EQ(0,
            frame_size_with_refs->render_size->render_and_frame_size_different);
}

TEST_F(Vp9FrameSizeParserTest, TestSampleFrameSizeWithRefsInInterFrame) {
  // the first bytes of the third frame of media/vp9_p0_420_8bit.ivf:
  // frame_size_with_refs() starts at bit 30
  const uint8_t buffer[] = {0x86, 0x00, 0x40, 0x96, 0x9c};
  BitBuffer bit_buffer(buffer, arraysize(buffer));
  ASSERT_TRUE(bit_buffer.ConsumeBits(30));

  auto frame_size_with_refs =
      Vp9FrameSizeParser::ParseFrameSizeWithRefs(&bit_buffer);
  ASSERT_TRUE(frame_size_with_refs != nullptr);
  EXPECT_THAT(frame_size_with_refs->found_ref,
              ::testing::ElementsAreArray({1}));
  EXPECT_EQ(0, frame_size_with_refs->found_ref_index);
  // allow_high_precision_mv comes next (bit 32)
  size_t byte_offset = 0;
  size_t bit_offset = 0;
  bit_buffer.GetCurrentOffset(&byte_offset, &bit_offset);
  EXPECT_EQ(4, byte_offset);
  EXPECT_EQ(0, bit_offset);
}

TEST_F(Vp9FrameSizeParserTest, TestFrameSizeWithRefsNoRef) {
  // hand-crafted: found_ref: 0 0 0, frame_size 352x288,
  // render_and_frame_size_different: 0
  // fuzzer::conv: data
  const uint8_t buffer[] = {0x00, 0x2b, 0xe0, 0x23, 0xe0};
  // fuzzer::conv: begin
  auto frame_size_with_refs =
      Vp9FrameSizeParser::ParseFrameSizeWithRefs(buffer, arraysize(buffer));
  // fuzzer::conv: end

  ASSERT_TRUE(frame_size_with_refs != nullptr);
  EXPECT_THAT(frame_size_with_refs->found_ref,
              ::testing::ElementsAreArray({0, 0, 0}));
  EXPECT_EQ(-1, frame_size_with_refs->found_ref_index);
  ASSERT_TRUE(frame_size_with_refs->frame_size != nullptr);
  EXPECT_EQ(352, frame_size_with_refs->frame_size->frame_width);
  EXPECT_EQ(288, frame_size_with_refs->frame_size->frame_height);
  ASSERT_TRUE(frame_size_with_refs->render_size != nullptr);
  EXPECT_EQ(0,
            frame_size_with_refs->render_size->render_and_frame_size_different);
}

TEST_F(Vp9FrameSizeParserTest, TestFrameSizeWithRefsSecondRef) {
  // hand-crafted: found_ref: 0 1, render_and_frame_size_different: 0
  const uint8_t buffer[] = {0x40};
  auto frame_size_with_refs =
      Vp9FrameSizeParser::ParseFrameSizeWithRefs(buffer, arraysize(buffer));

  ASSERT_TRUE(frame_size_with_refs != nullptr);
  EXPECT_THAT(frame_size_with_refs->found_ref,
              ::testing::ElementsAreArray({0, 1}));
  EXPECT_EQ(1, frame_size_with_refs->found_ref_index);
  EXPECT_TRUE(frame_size_with_refs->frame_size == nullptr);
}

TEST_F(Vp9FrameSizeParserTest, TestFrameSizeWithRefsThirdRefRenderSize) {
  // hand-crafted: found_ref: 0 0 1, render_and_frame_size_different: 1,
  // render size 64x32
  const uint8_t buffer[] = {0x30, 0x03, 0xf0, 0x01, 0xf0};
  auto frame_size_with_refs =
      Vp9FrameSizeParser::ParseFrameSizeWithRefs(buffer, arraysize(buffer));

  ASSERT_TRUE(frame_size_with_refs != nullptr);
  EXPECT_THAT(frame_size_with_refs->found_ref,
              ::testing::ElementsAreArray({0, 0, 1}));
  EXPECT_EQ(2, frame_size_with_refs->found_ref_index);
  ASSERT_TRUE(frame_size_with_refs->render_size != nullptr);
  EXPECT_EQ(1,
            frame_size_with_refs->render_size->render_and_frame_size_different);
  EXPECT_EQ(63, frame_size_with_refs->render_size->render_width_minus_1);
  EXPECT_EQ(31, frame_size_with_refs->render_size->render_height_minus_1);
}

TEST_F(Vp9FrameSizeParserTest, TestTruncated) {
  const uint8_t buffer[] = {0x00, 0x2b, 0xe0};
  EXPECT_TRUE(Vp9FrameSizeParser::ParseFrameSize(buffer, arraysize(buffer)) ==
              nullptr);
  EXPECT_TRUE(Vp9FrameSizeParser::ParseRenderSize(buffer, 0) == nullptr);
  const uint8_t buffer_render[] = {0x80, 0x9f};
  EXPECT_TRUE(Vp9FrameSizeParser::ParseRenderSize(
                  buffer_render, arraysize(buffer_render)) == nullptr);
  EXPECT_TRUE(Vp9FrameSizeParser::ParseFrameSizeWithRefs(
                  buffer, arraysize(buffer)) == nullptr);
}

}  // namespace vp9hdr

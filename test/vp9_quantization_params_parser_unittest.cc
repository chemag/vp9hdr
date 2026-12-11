/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "vp9_quantization_params_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "rtc_common.h"
#include "vp9_common.h"

namespace vp9hdr {

class Vp9QuantizationParamsParserTest : public ::testing::Test {
 public:
  Vp9QuantizationParamsParserTest() {}
  ~Vp9QuantizationParamsParserTest() override {}
};

TEST_F(Vp9QuantizationParamsParserTest, TestSampleKeyFrame) {
  // quantization_params() from the key frame of media/vp9_p0_420_8bit.ivf
  // (bits 111-121 of the frame), realigned to a byte boundary
  // fuzzer::conv: data
  const uint8_t buffer[] = {0x29, 0x00};
  // fuzzer::conv: begin
  auto quantization_params =
      Vp9QuantizationParamsParser::ParseQuantizationParams(buffer,
                                                           arraysize(buffer));
  // fuzzer::conv: end

  ASSERT_TRUE(quantization_params != nullptr);
  EXPECT_EQ(41, quantization_params->base_q_idx);
  EXPECT_EQ(0, quantization_params->delta_coded_y_dc);
  EXPECT_EQ(0, quantization_params->delta_q_y_dc);
  EXPECT_EQ(0, quantization_params->delta_coded_uv_dc);
  EXPECT_EQ(0, quantization_params->delta_q_uv_dc);
  EXPECT_EQ(0, quantization_params->delta_coded_uv_ac);
  EXPECT_EQ(0, quantization_params->delta_q_uv_ac);
  EXPECT_FALSE(quantization_params->lossless);
}

TEST_F(Vp9QuantizationParamsParserTest, TestSampleInterFrame) {
  // quantization_params() from the third frame of media/vp9_p0_420_8bit.ivf
  // (bits 51-61 of the frame), realigned to a byte boundary
  // fuzzer::conv: data
  const uint8_t buffer[] = {0x92, 0x00};
  // fuzzer::conv: begin
  auto quantization_params =
      Vp9QuantizationParamsParser::ParseQuantizationParams(buffer,
                                                           arraysize(buffer));
  // fuzzer::conv: end

  ASSERT_TRUE(quantization_params != nullptr);
  EXPECT_EQ(146, quantization_params->base_q_idx);
  EXPECT_FALSE(quantization_params->lossless);
}

TEST_F(Vp9QuantizationParamsParserTest, TestSampleKeyFrameInPlace) {
  // the first bytes of the key frame of media/vp9_p0_420_8bit.ivf:
  // quantization_params() starts at bit 111
  const uint8_t buffer[] = {0x82, 0x49, 0x83, 0x42, 0x40, 0x0a,
                            0xf0, 0x08, 0xf6, 0x0c, 0x38, 0x24,
                            0x1c, 0x18, 0x52, 0x00, 0x05, 0x60};
  BitBuffer bit_buffer(buffer, arraysize(buffer));
  ASSERT_TRUE(bit_buffer.ConsumeBits(111));

  auto quantization_params =
      Vp9QuantizationParamsParser::ParseQuantizationParams(&bit_buffer);
  ASSERT_TRUE(quantization_params != nullptr);
  EXPECT_EQ(41, quantization_params->base_q_idx);
  size_t byte_offset = 0;
  size_t bit_offset = 0;
  bit_buffer.GetCurrentOffset(&byte_offset, &bit_offset);
  EXPECT_EQ(122, byte_offset * 8 + bit_offset);
}

TEST_F(Vp9QuantizationParamsParserTest, TestLossless) {
  // hand-crafted: base_q_idx: 0, no deltas
  // fuzzer::conv: data
  const uint8_t buffer[] = {0x00, 0x00};
  // fuzzer::conv: begin
  auto quantization_params =
      Vp9QuantizationParamsParser::ParseQuantizationParams(buffer,
                                                           arraysize(buffer));
  // fuzzer::conv: end

  ASSERT_TRUE(quantization_params != nullptr);
  EXPECT_EQ(0, quantization_params->base_q_idx);
  EXPECT_TRUE(quantization_params->lossless);
}

TEST_F(Vp9QuantizationParamsParserTest, TestDeltaQ) {
  // hand-crafted: base_q_idx: 100, delta_q_y_dc: -3, delta_q_uv_dc: not
  // coded, delta_q_uv_ac: 5
  // fuzzer::conv: data
  const uint8_t buffer[] = {0x64, 0x9d, 0x50};
  // fuzzer::conv: begin
  auto quantization_params =
      Vp9QuantizationParamsParser::ParseQuantizationParams(buffer,
                                                           arraysize(buffer));
  // fuzzer::conv: end

  ASSERT_TRUE(quantization_params != nullptr);
  EXPECT_EQ(100, quantization_params->base_q_idx);
  EXPECT_EQ(1, quantization_params->delta_coded_y_dc);
  EXPECT_EQ(-3, quantization_params->delta_q_y_dc);
  EXPECT_EQ(0, quantization_params->delta_coded_uv_dc);
  EXPECT_EQ(0, quantization_params->delta_q_uv_dc);
  EXPECT_EQ(1, quantization_params->delta_coded_uv_ac);
  EXPECT_EQ(5, quantization_params->delta_q_uv_ac);
  EXPECT_FALSE(quantization_params->lossless);
}

TEST_F(Vp9QuantizationParamsParserTest, TestTruncated) {
  const uint8_t buffer[] = {0x64, 0x9d};
  EXPECT_TRUE(Vp9QuantizationParamsParser::ParseQuantizationParams(
                  buffer, arraysize(buffer)) == nullptr);
  EXPECT_TRUE(Vp9QuantizationParamsParser::ParseQuantizationParams(buffer, 0) ==
              nullptr);
}

}  // namespace vp9hdr

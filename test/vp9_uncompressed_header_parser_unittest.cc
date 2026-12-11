/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "vp9_uncompressed_header_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "rtc_common.h"
#include "vp9_bitstream_parser_state.h"
#include "vp9_common.h"

namespace vp9hdr {

class Vp9UncompressedHeaderParserTest : public ::testing::Test {
 public:
  Vp9UncompressedHeaderParserTest() {}
  ~Vp9UncompressedHeaderParserTest() override {}
};

TEST_F(Vp9UncompressedHeaderParserTest, TestSampleKeyFrameProfile0) {
  // uncompressed_header() of the key frame of media/vp9_p0_420_8bit.ivf
  // (18 bytes, including trailing_bits())
  // fuzzer::conv: data
  const uint8_t buffer[] = {0x82, 0x49, 0x83, 0x42, 0x40, 0x0a,
                            0xf0, 0x08, 0xf6, 0x0c, 0x38, 0x24,
                            0x1c, 0x18, 0x52, 0x00, 0x05, 0x60};
  // fuzzer::conv: begin
  auto uncompressed_header =
      Vp9UncompressedHeaderParser::ParseUncompressedHeader(buffer,
                                                           arraysize(buffer));
  // fuzzer::conv: end

  ASSERT_TRUE(uncompressed_header != nullptr);
  EXPECT_EQ(2, uncompressed_header->frame_marker);
  EXPECT_EQ(0, uncompressed_header->profile_low_bit);
  EXPECT_EQ(0, uncompressed_header->profile_high_bit);
  EXPECT_EQ(0, uncompressed_header->profile);
  EXPECT_EQ(0, uncompressed_header->show_existing_frame);
  EXPECT_EQ(KEY_FRAME, uncompressed_header->frame_type);
  EXPECT_EQ(1, uncompressed_header->show_frame);
  EXPECT_EQ(0, uncompressed_header->error_resilient_mode);
  EXPECT_EQ(0x49, uncompressed_header->frame_sync_byte_0);
  EXPECT_EQ(0x83, uncompressed_header->frame_sync_byte_1);
  EXPECT_EQ(0x42, uncompressed_header->frame_sync_byte_2);
  ASSERT_TRUE(uncompressed_header->color_config != nullptr);
  EXPECT_EQ(CS_BT_709, uncompressed_header->color_config->color_space);
  EXPECT_EQ(STUDIO_SWING, uncompressed_header->color_config->color_range);
  ASSERT_TRUE(uncompressed_header->frame_size != nullptr);
  EXPECT_EQ(175, uncompressed_header->frame_size->frame_width_minus_1);
  EXPECT_EQ(143, uncompressed_header->frame_size->frame_height_minus_1);
  ASSERT_TRUE(uncompressed_header->render_size != nullptr);
  EXPECT_EQ(0,
            uncompressed_header->render_size->render_and_frame_size_different);
  EXPECT_EQ(0xff, uncompressed_header->refresh_frame_flags);
  EXPECT_EQ(1, uncompressed_header->refresh_frame_context);
  EXPECT_EQ(1, uncompressed_header->frame_parallel_decoding_mode);
  EXPECT_EQ(0, uncompressed_header->frame_context_idx);
  ASSERT_TRUE(uncompressed_header->loop_filter_params != nullptr);
  EXPECT_EQ(6, uncompressed_header->loop_filter_params->loop_filter_level);
  EXPECT_THAT(uncompressed_header->loop_filter_params->loop_filter_ref_deltas,
              ::testing::ElementsAreArray({1, 0, -1, -1}));
  ASSERT_TRUE(uncompressed_header->quantization_params != nullptr);
  EXPECT_EQ(41, uncompressed_header->quantization_params->base_q_idx);
  ASSERT_TRUE(uncompressed_header->segmentation_params != nullptr);
  EXPECT_EQ(0, uncompressed_header->segmentation_params->segmentation_enabled);
  ASSERT_TRUE(uncompressed_header->tile_info != nullptr);
  EXPECT_EQ(0, uncompressed_header->tile_info->tile_cols_log2);
  EXPECT_EQ(0, uncompressed_header->tile_info->tile_rows_log2);
  EXPECT_EQ(86, uncompressed_header->header_size_in_bytes);
  // derived values
  EXPECT_TRUE(uncompressed_header->frame_is_intra);
  EXPECT_EQ(8, uncompressed_header->bit_depth);
  EXPECT_EQ(CS_BT_709, uncompressed_header->color_space);
  EXPECT_EQ(1, uncompressed_header->subsampling_x);
  EXPECT_EQ(1, uncompressed_header->subsampling_y);
  EXPECT_EQ(176, uncompressed_header->frame_width);
  EXPECT_EQ(144, uncompressed_header->frame_height);
  EXPECT_EQ(176, uncompressed_header->render_width);
  EXPECT_EQ(144, uncompressed_header->render_height);
  EXPECT_EQ(22, uncompressed_header->mi_cols);
  EXPECT_EQ(18, uncompressed_header->mi_rows);
  EXPECT_EQ(3, uncompressed_header->sb64_cols);
  EXPECT_EQ(3, uncompressed_header->sb64_rows);
  EXPECT_EQ(18, uncompressed_header->uncompressed_header_size);
}

TEST_F(Vp9UncompressedHeaderParserTest, TestSampleKeyFrameProfile1) {
  // uncompressed_header() of the key frame of media/vp9_p1_444_8bit.ivf
  // fuzzer::conv: data
  const uint8_t buffer[] = {0xa2, 0x49, 0x83, 0x42, 0x40, 0x01,
                            0x5e, 0x01, 0x1e, 0xc0, 0xc7, 0x04,
                            0x83, 0x83, 0x08, 0x40, 0x01, 0x04};
  // fuzzer::conv: begin
  auto uncompressed_header =
      Vp9UncompressedHeaderParser::ParseUncompressedHeader(buffer,
                                                           arraysize(buffer));
  // fuzzer::conv: end

  ASSERT_TRUE(uncompressed_header != nullptr);
  EXPECT_EQ(1, uncompressed_header->profile);
  EXPECT_EQ(KEY_FRAME, uncompressed_header->frame_type);
  EXPECT_EQ(8, uncompressed_header->bit_depth);
  EXPECT_EQ(CS_BT_709, uncompressed_header->color_space);
  EXPECT_EQ(0, uncompressed_header->subsampling_x);
  EXPECT_EQ(0, uncompressed_header->subsampling_y);
  EXPECT_EQ(176, uncompressed_header->frame_width);
  EXPECT_EQ(144, uncompressed_header->frame_height);
  EXPECT_EQ(130, uncompressed_header->header_size_in_bytes);
  EXPECT_EQ(18, uncompressed_header->uncompressed_header_size);
}

TEST_F(Vp9UncompressedHeaderParserTest, TestSampleKeyFrameProfile2) {
  // uncompressed_header() of the key frame of media/vp9_p2_420_10bit.ivf
  // fuzzer::conv: data
  const uint8_t buffer[] = {0x92, 0x49, 0x83, 0x42, 0x28, 0x05,
                            0x78, 0x04, 0x7b, 0x04, 0x1c, 0x12,
                            0x0e, 0x0c, 0x29, 0x00, 0x02, 0xe8};
  // fuzzer::conv: begin
  auto uncompressed_header =
      Vp9UncompressedHeaderParser::ParseUncompressedHeader(buffer,
                                                           arraysize(buffer));
  // fuzzer::conv: end

  ASSERT_TRUE(uncompressed_header != nullptr);
  EXPECT_EQ(2, uncompressed_header->profile);
  EXPECT_EQ(10, uncompressed_header->bit_depth);
  EXPECT_EQ(CS_BT_709, uncompressed_header->color_space);
  EXPECT_EQ(FULL_SWING, uncompressed_header->color_range);
  EXPECT_EQ(1, uncompressed_header->subsampling_x);
  EXPECT_EQ(1, uncompressed_header->subsampling_y);
  EXPECT_EQ(176, uncompressed_header->frame_width);
  EXPECT_EQ(144, uncompressed_header->frame_height);
  EXPECT_EQ(93, uncompressed_header->header_size_in_bytes);
}

TEST_F(Vp9UncompressedHeaderParserTest, TestSampleInterFrames) {
  // the key frame, the hidden alt-ref frame (first frame of the superframe
  // in packet 1), and the third packet of media/vp9_p0_420_8bit.ivf, parsed
  // in order with one bitstream parser state
  const uint8_t buffer_key[] = {0x82, 0x49, 0x83, 0x42, 0x40, 0x0a,
                                0xf0, 0x08, 0xf6, 0x0c, 0x38, 0x24,
                                0x1c, 0x18, 0x52, 0x00, 0x05, 0x60};
  // fuzzer::conv: data
  const uint8_t buffer_altref[] = {0x84, 0x00, 0x80, 0x49, 0x7a,
                                   0x88, 0xa3, 0x80, 0x00, 0x42};
  // fuzzer::conv: data
  const uint8_t buffer_inter[] = {0x86, 0x00, 0x40, 0x96, 0x9c,
                                  0x44, 0x52, 0x40, 0x00, 0x05};
  Vp9BitstreamParserState bitstream_parser_state;

  auto key = Vp9UncompressedHeaderParser::ParseUncompressedHeader(
      buffer_key, arraysize(buffer_key), &bitstream_parser_state);
  ASSERT_TRUE(key != nullptr);
  EXPECT_TRUE(bitstream_parser_state.has_color_config);
  for (uint32_t i = 0; i < kNumRefFrames; i++) {
    EXPECT_TRUE(bitstream_parser_state.ref_frame_valid[i]);
    EXPECT_EQ(176, bitstream_parser_state.ref_frame_width[i]);
    EXPECT_EQ(144, bitstream_parser_state.ref_frame_height[i]);
  }

  // hidden alt-ref frame
  auto altref = Vp9UncompressedHeaderParser::ParseUncompressedHeader(
      buffer_altref, arraysize(buffer_altref), &bitstream_parser_state);
  ASSERT_TRUE(altref != nullptr);
  EXPECT_EQ(NON_KEY_FRAME, altref->frame_type);
  EXPECT_EQ(0, altref->show_frame);
  EXPECT_EQ(0, altref->intra_only);
  EXPECT_FALSE(altref->frame_is_intra);
  EXPECT_EQ(0, altref->reset_frame_context);
  EXPECT_EQ(0x04, altref->refresh_frame_flags);
  EXPECT_THAT(altref->ref_frame_idx, ::testing::ElementsAreArray({0, 1, 2}));
  EXPECT_THAT(altref->ref_frame_sign_bias,
              ::testing::ElementsAreArray({0, 0, 0, 0}));
  ASSERT_TRUE(altref->frame_size_with_refs != nullptr);
  EXPECT_EQ(0, altref->frame_size_with_refs->found_ref_index);
  EXPECT_EQ(1, altref->allow_high_precision_mv);
  EXPECT_EQ(1, altref->is_filter_switchable);
  EXPECT_EQ(SWITCHABLE, altref->interpolation_filter);
  EXPECT_EQ(1, altref->frame_context_idx);
  EXPECT_EQ(17, altref->loop_filter_params->loop_filter_level);
  EXPECT_EQ(142, altref->quantization_params->base_q_idx);
  EXPECT_EQ(33, altref->header_size_in_bytes);
  // inherited from the key frame
  EXPECT_EQ(8, altref->bit_depth);
  EXPECT_EQ(CS_BT_709, altref->color_space);
  EXPECT_EQ(176, altref->frame_width);
  EXPECT_EQ(144, altref->frame_height);
  EXPECT_EQ(10, altref->uncompressed_header_size);

  // inter frame
  auto inter = Vp9UncompressedHeaderParser::ParseUncompressedHeader(
      buffer_inter, arraysize(buffer_inter), &bitstream_parser_state);
  ASSERT_TRUE(inter != nullptr);
  EXPECT_EQ(1, inter->show_frame);
  EXPECT_EQ(0x01, inter->refresh_frame_flags);
  EXPECT_THAT(inter->ref_frame_sign_bias,
              ::testing::ElementsAreArray({0, 0, 0, 1}));
  EXPECT_EQ(0, inter->is_filter_switchable);
  EXPECT_EQ(1, inter->raw_interpolation_filter);
  // literal_to_type[1] is EIGHTTAP (0)
  EXPECT_EQ(EIGHTTAP, inter->interpolation_filter);
  EXPECT_EQ(146, inter->quantization_params->base_q_idx);
  EXPECT_EQ(5, inter->header_size_in_bytes);
  EXPECT_EQ(176, inter->frame_width);
  EXPECT_EQ(144, inter->frame_height);

  // without a bitstream parser state, the inter frame size is unknown,
  // and so is tile_info()
  EXPECT_TRUE(Vp9UncompressedHeaderParser::ParseUncompressedHeader(
                  buffer_inter, arraysize(buffer_inter)) == nullptr);
}

TEST_F(Vp9UncompressedHeaderParserTest, TestSampleErrorResilient) {
  // the first two frames of media/vp9_p0_512x64_er_seg_tiles.ivf: error
  // resilient mode, 2 tile columns, and (second frame) segmentation
  // fuzzer::conv: data
  const uint8_t buffer_key[] = {0x83, 0x49, 0x83, 0x42, 0x00, 0x1f,
                                0xf0, 0x03, 0xf0, 0x28, 0xe0, 0x90,
                                0x70, 0x61, 0xd0, 0x40, 0x0e, 0x40};
  // fuzzer::conv: data
  const uint8_t buffer_inter[] = {
      0x87, 0x01, 0x02, 0x4a, 0x43, 0xc7, 0x04, 0x83, 0x83, 0x1d,
      0x06, 0x60, 0x20, 0x38, 0x0c, 0x06, 0x03, 0x66, 0x90, 0x40,
      0x60, 0x8d, 0xc4, 0x6e, 0x00, 0x00, 0x02, 0x00, 0x13};
  Vp9BitstreamParserState bitstream_parser_state;

  auto key = Vp9UncompressedHeaderParser::ParseUncompressedHeader(
      buffer_key, arraysize(buffer_key), &bitstream_parser_state);
  ASSERT_TRUE(key != nullptr);
  EXPECT_EQ(1, key->error_resilient_mode);
  EXPECT_EQ(CS_UNKNOWN, key->color_space);
  EXPECT_EQ(512, key->frame_width);
  EXPECT_EQ(64, key->frame_height);
  EXPECT_EQ(8, key->sb64_cols);
  EXPECT_EQ(1, key->sb64_rows);
  // inferred in error resilient mode
  EXPECT_EQ(0, key->refresh_frame_context);
  EXPECT_EQ(1, key->frame_parallel_decoding_mode);
  EXPECT_EQ(58, key->quantization_params->base_q_idx);
  EXPECT_EQ(1, key->tile_info->tile_cols_log2);
  EXPECT_EQ(114, key->header_size_in_bytes);
  EXPECT_EQ(18, key->uncompressed_header_size);

  auto inter = Vp9UncompressedHeaderParser::ParseUncompressedHeader(
      buffer_inter, arraysize(buffer_inter), &bitstream_parser_state);
  ASSERT_TRUE(inter != nullptr);
  EXPECT_EQ(1, inter->error_resilient_mode);
  EXPECT_EQ(0, inter->reset_frame_context);
  EXPECT_EQ(0x01, inter->refresh_frame_flags);
  EXPECT_EQ(512, inter->frame_width);
  EXPECT_EQ(64, inter->frame_height);
  EXPECT_EQ(15, inter->loop_filter_params->loop_filter_level);
  EXPECT_EQ(116, inter->quantization_params->base_q_idx);
  ASSERT_TRUE(inter->segmentation_params != nullptr);
  EXPECT_EQ(1, inter->segmentation_params->segmentation_enabled);
  EXPECT_EQ(-27, inter->segmentation_params->feature_data[1][0]);
  EXPECT_EQ(-27, inter->segmentation_params->feature_data[2][0]);
  EXPECT_EQ(1, inter->tile_info->tile_cols_log2);
  EXPECT_EQ(19, inter->header_size_in_bytes);
  EXPECT_EQ(29, inter->uncompressed_header_size);
}

TEST_F(Vp9UncompressedHeaderParserTest, TestIntraOnlyProfile0) {
  // hand-crafted: intra-only frame (show_frame: 0), profile 0, so no
  // color_config(), refresh_frame_flags: 0x04, 64x64, frame_context_idx: 1,
  // loop_filter_level: 10, base_q_idx: 60, header_size_in_bytes: 10
  // fuzzer::conv: data
  const uint8_t buffer[] = {0x84, 0x89, 0x30, 0x68, 0x40, 0x80, 0x07, 0xe0,
                            0x07, 0xed, 0x28, 0x0f, 0x00, 0x00, 0x14};
  // fuzzer::conv: begin
  Vp9BitstreamParserState bitstream_parser_state;
  auto uncompressed_header =
      Vp9UncompressedHeaderParser::ParseUncompressedHeader(
          buffer, arraysize(buffer), &bitstream_parser_state);
  // fuzzer::conv: end

  ASSERT_TRUE(uncompressed_header != nullptr);
  EXPECT_EQ(NON_KEY_FRAME, uncompressed_header->frame_type);
  EXPECT_EQ(0, uncompressed_header->show_frame);
  EXPECT_EQ(1, uncompressed_header->intra_only);
  EXPECT_TRUE(uncompressed_header->frame_is_intra);
  EXPECT_TRUE(uncompressed_header->color_config == nullptr);
  // the profile 0 defaults
  EXPECT_EQ(8, uncompressed_header->bit_depth);
  EXPECT_EQ(CS_BT_601, uncompressed_header->color_space);
  EXPECT_EQ(1, uncompressed_header->subsampling_x);
  EXPECT_EQ(1, uncompressed_header->subsampling_y);
  EXPECT_EQ(0x04, uncompressed_header->refresh_frame_flags);
  EXPECT_EQ(64, uncompressed_header->frame_width);
  EXPECT_EQ(64, uncompressed_header->frame_height);
  EXPECT_EQ(1, uncompressed_header->frame_context_idx);
  EXPECT_EQ(10, uncompressed_header->loop_filter_params->loop_filter_level);
  EXPECT_EQ(60, uncompressed_header->quantization_params->base_q_idx);
  EXPECT_EQ(10, uncompressed_header->header_size_in_bytes);
  EXPECT_EQ(15, uncompressed_header->uncompressed_header_size);
  // only slot 2 was refreshed
  EXPECT_FALSE(bitstream_parser_state.ref_frame_valid[0]);
  EXPECT_TRUE(bitstream_parser_state.ref_frame_valid[2]);
  EXPECT_EQ(64, bitstream_parser_state.ref_frame_width[2]);
  EXPECT_EQ(8, bitstream_parser_state.ref_bit_depth[2]);
}

TEST_F(Vp9UncompressedHeaderParserTest, TestIntraOnlyProfile1) {
  // hand-crafted: intra-only frame, profile 1, error resilient, with a
  // color_config() (CS_BT_601, full range, 4:4:4), 32x16 with a 64x32
  // render size, lossless, header_size_in_bytes: 7
  // fuzzer::conv: data
  const uint8_t buffer[] = {0xa5, 0xa4, 0xc1, 0xa1, 0x18, 0xff, 0x00,
                            0x1f, 0x00, 0x0f, 0x80, 0x1f, 0x80, 0x0f,
                            0x80, 0x00, 0x00, 0x00, 0x01, 0xc0};
  // fuzzer::conv: begin
  auto uncompressed_header =
      Vp9UncompressedHeaderParser::ParseUncompressedHeader(buffer,
                                                           arraysize(buffer));
  // fuzzer::conv: end

  ASSERT_TRUE(uncompressed_header != nullptr);
  EXPECT_EQ(1, uncompressed_header->profile);
  EXPECT_EQ(1, uncompressed_header->intra_only);
  EXPECT_EQ(1, uncompressed_header->error_resilient_mode);
  ASSERT_TRUE(uncompressed_header->color_config != nullptr);
  EXPECT_EQ(CS_BT_601, uncompressed_header->color_space);
  EXPECT_EQ(FULL_SWING, uncompressed_header->color_range);
  EXPECT_EQ(0, uncompressed_header->subsampling_x);
  EXPECT_EQ(0, uncompressed_header->subsampling_y);
  EXPECT_EQ(0xff, uncompressed_header->refresh_frame_flags);
  EXPECT_EQ(32, uncompressed_header->frame_width);
  EXPECT_EQ(16, uncompressed_header->frame_height);
  EXPECT_EQ(64, uncompressed_header->render_width);
  EXPECT_EQ(32, uncompressed_header->render_height);
  EXPECT_TRUE(uncompressed_header->quantization_params->lossless);
  EXPECT_EQ(7, uncompressed_header->header_size_in_bytes);
  EXPECT_EQ(20, uncompressed_header->uncompressed_header_size);
}

TEST_F(Vp9UncompressedHeaderParserTest, TestShowExistingFrame) {
  // hand-crafted: show_existing_frame: 1, frame_to_show_map_idx: 3
  // fuzzer::conv: data
  const uint8_t buffer[] = {0x8b};
  // fuzzer::conv: begin
  auto uncompressed_header =
      Vp9UncompressedHeaderParser::ParseUncompressedHeader(buffer,
                                                           arraysize(buffer));
  // fuzzer::conv: end

  ASSERT_TRUE(uncompressed_header != nullptr);
  EXPECT_EQ(1, uncompressed_header->show_existing_frame);
  EXPECT_EQ(3, uncompressed_header->frame_to_show_map_idx);
  EXPECT_EQ(0, uncompressed_header->refresh_frame_flags);
  EXPECT_EQ(0, uncompressed_header->header_size_in_bytes);
  EXPECT_EQ(1, uncompressed_header->uncompressed_header_size);

  // profile 3: reserved_zero, then show_existing_frame: 1,
  // frame_to_show_map_idx: 5 (2 bytes)
  const uint8_t buffer_profile3[] = {0xb6, 0x80};
  uncompressed_header = Vp9UncompressedHeaderParser::ParseUncompressedHeader(
      buffer_profile3, arraysize(buffer_profile3));
  ASSERT_TRUE(uncompressed_header != nullptr);
  EXPECT_EQ(3, uncompressed_header->profile);
  EXPECT_EQ(1, uncompressed_header->show_existing_frame);
  EXPECT_EQ(5, uncompressed_header->frame_to_show_map_idx);
  EXPECT_EQ(2, uncompressed_header->uncompressed_header_size);
}

TEST_F(Vp9UncompressedHeaderParserTest, TestInvalid) {
  // frame_marker: 3
  const uint8_t buffer_marker[] = {0xc2, 0x49, 0x83, 0x42};
  EXPECT_TRUE(Vp9UncompressedHeaderParser::ParseUncompressedHeader(
                  buffer_marker, arraysize(buffer_marker)) == nullptr);
  // bad frame_sync_code (0x49 0x83 0x43)
  const uint8_t buffer_sync[] = {0x82, 0x49, 0x83, 0x43, 0x40, 0x0a,
                                 0xf0, 0x08, 0xf6, 0x0c, 0x38, 0x24,
                                 0x1c, 0x18, 0x52, 0x00, 0x05, 0x60};
  EXPECT_TRUE(Vp9UncompressedHeaderParser::ParseUncompressedHeader(
                  buffer_sync, arraysize(buffer_sync)) == nullptr);
  // profile 3 with reserved_zero: 1
  const uint8_t buffer_reserved[] = {0xb8, 0x00};
  EXPECT_TRUE(Vp9UncompressedHeaderParser::ParseUncompressedHeader(
                  buffer_reserved, arraysize(buffer_reserved)) == nullptr);
  // profile 3 show_existing_frame with a nonzero trailing bit
  const uint8_t buffer_trailing[] = {0xb6, 0x81};
  EXPECT_TRUE(Vp9UncompressedHeaderParser::ParseUncompressedHeader(
                  buffer_trailing, arraysize(buffer_trailing)) == nullptr);
  // truncated key frame (no header_size_in_bytes)
  const uint8_t buffer_key[] = {0x82, 0x49, 0x83, 0x42, 0x40, 0x0a,
                                0xf0, 0x08, 0xf6, 0x0c, 0x38, 0x24,
                                0x1c, 0x18, 0x52, 0x00, 0x05, 0x60};
  for (size_t length = 0; length < arraysize(buffer_key); length++) {
    EXPECT_TRUE(Vp9UncompressedHeaderParser::ParseUncompressedHeader(
                    buffer_key, length) == nullptr);
  }
  // not byte aligned
  BitBuffer bit_buffer(buffer_key, arraysize(buffer_key));
  ASSERT_TRUE(bit_buffer.ConsumeBits(1));
  EXPECT_TRUE(Vp9UncompressedHeaderParser::ParseUncompressedHeader(
                  &bit_buffer, nullptr) == nullptr);
}

}  // namespace vp9hdr

/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "vp9_superframe_index_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "rtc_common.h"
#include "vp9_common.h"

namespace vp9hdr {

class Vp9SuperframeIndexParserTest : public ::testing::Test {
 public:
  Vp9SuperframeIndexParserTest() {}
  ~Vp9SuperframeIndexParserTest() override {}
};

TEST_F(Vp9SuperframeIndexParserTest, TestSampleSuperframe) {
  // packet 1 of media/vp9_p0_420_8bit.ivf (341 bytes): a superframe with a
  // hidden alt-ref frame (303 bytes) and an inter frame (32 bytes), and a
  // 6-byte index (0xc9: SzBytes: 2, NumFrames: 2)
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      0x84, 0x00, 0x80, 0x49, 0x7a, 0x88, 0xa3, 0x80, 0x00, 0x42, 0x68, 0x07,
      0xdc, 0xf9, 0x9f, 0xc3, 0xfb, 0xbf, 0x7d, 0x61, 0xa6, 0xae, 0x9a, 0xfe,
      0xa6, 0xab, 0x3f, 0xa8, 0xf0, 0x8c, 0xdf, 0x98, 0xde, 0x86, 0x33, 0x04,
      0x0a, 0x6c, 0x9f, 0xfd, 0xca, 0x40, 0x00, 0x58, 0x1e, 0xd8, 0x05, 0xfd,
      0xd4, 0xb3, 0xfa, 0xdf, 0xb5, 0xdd, 0x54, 0x8e, 0x3b, 0x3d, 0x2e, 0x13,
      0x4c, 0xb5, 0xc5, 0x09, 0xb3, 0x22, 0x56, 0x5f, 0xa0, 0x95, 0x3b, 0x86,
      0x59, 0x2e, 0x85, 0xad, 0xe5, 0x2a, 0x15, 0x72, 0xbc, 0xcd, 0xe4, 0xe9,
      0x93, 0x0c, 0xc2, 0x4a, 0x19, 0x59, 0x1d, 0xf7, 0x40, 0x53, 0xe7, 0x10,
      0x84, 0x52, 0x88, 0xba, 0xd3, 0xbd, 0x61, 0x4b, 0xc9, 0xeb, 0x28, 0x7e,
      0x9b, 0xf9, 0xaa, 0x90, 0x9c, 0xc1, 0x27, 0x0c, 0x29, 0x49, 0x15, 0x38,
      0x25, 0x7b, 0x94, 0xbb, 0x1c, 0x33, 0xba, 0x51, 0xd4, 0x97, 0xe0, 0xdd,
      0x67, 0xfc, 0x59, 0x1c, 0xa2, 0x76, 0x52, 0xe6, 0x11, 0x6a, 0xe8, 0x2b,
      0x2d, 0x5b, 0x06, 0x94, 0x33, 0x63, 0x62, 0xb8, 0xaf, 0x8f, 0x7f, 0x49,
      0xed, 0xde, 0x47, 0x4a, 0x5c, 0xb8, 0x8b, 0x40, 0xb9, 0x02, 0xfa, 0x1b,
      0x43, 0xa3, 0xb9, 0x7d, 0x53, 0xc0, 0xe6, 0xcd, 0x9b, 0x48, 0xe9, 0xbe,
      0x6b, 0xa3, 0x1f, 0x02, 0xfe, 0xbe, 0xfd, 0x3b, 0xd6, 0xdb, 0xfc, 0x9c,
      0x3f, 0xfe, 0x09, 0xc6, 0xfe, 0x31, 0xd9, 0xbc, 0xd8, 0xc8, 0x8e, 0x6c,
      0x64, 0xe1, 0xf2, 0x2d, 0xd4, 0xf0, 0x50, 0xe5, 0xc0, 0xd6, 0x6d, 0x6e,
      0xbd, 0x05, 0xbd, 0xf0, 0xb3, 0xe1, 0x11, 0x13, 0x18, 0x73, 0xcd, 0x33,
      0xc1, 0xca, 0x99, 0xe4, 0x30, 0x3c, 0xbc, 0x83, 0xc0, 0x1b, 0xcf, 0xc3,
      0x01, 0x00, 0x00, 0x2a, 0x46, 0x37, 0xf1, 0x99, 0xc7, 0x5f, 0x62, 0x62,
      0x09, 0x16, 0x70, 0x34, 0x46, 0x01, 0x36, 0xcd, 0x79, 0xe3, 0xb2, 0x9d,
      0xee, 0x85, 0x81, 0x2c, 0x4a, 0x5b, 0x8d, 0x65, 0xfa, 0x57, 0x26, 0x4b,
      0xc1, 0x2e, 0x17, 0x38, 0x40, 0x6d, 0x5c, 0xb2, 0xd7, 0x75, 0x2e, 0x48,
      0x06, 0x10, 0xc2, 0xcb, 0xe1, 0x53, 0x9b, 0xca, 0x44, 0x20, 0xc7, 0x11,
      0x2d, 0xc0, 0x00, 0x86, 0x00, 0x40, 0x96, 0x9c, 0x24, 0x55, 0xc0, 0x00,
      0x03, 0x60, 0x00, 0x00, 0x5a, 0xfc, 0x4a, 0x61, 0xdb, 0x63, 0xa1, 0xf4,
      0x74, 0x78, 0xda, 0xc6, 0xcd, 0x71, 0x7d, 0x6b, 0x87, 0xd0, 0x00, 0xc9,
      0x2f, 0x01, 0x20, 0x00, 0xc9};
  // fuzzer::conv: begin
  auto superframe_index =
      Vp9SuperframeIndexParser::ParseSuperframeIndex(buffer, arraysize(buffer));
  // fuzzer::conv: end

  ASSERT_TRUE(superframe_index != nullptr);
  EXPECT_EQ(6, superframe_index->superframe_marker);
  EXPECT_EQ(1, superframe_index->bytes_per_framesize_minus_1);
  EXPECT_EQ(1, superframe_index->frames_in_superframe_minus_1);
  EXPECT_THAT(superframe_index->frame_sizes,
              ::testing::ElementsAreArray({303, 32}));
  EXPECT_EQ(6, superframe_index->last_superframe_marker);
  EXPECT_EQ(1, superframe_index->last_bytes_per_framesize_minus_1);
  EXPECT_EQ(1, superframe_index->last_frames_in_superframe_minus_1);
  EXPECT_EQ(2, superframe_index->sz_bytes);
  EXPECT_EQ(2, superframe_index->num_frames);
  EXPECT_EQ(6, superframe_index->index_size);

  EXPECT_TRUE(
      Vp9SuperframeIndexParser::HasSuperframeIndex(buffer, arraysize(buffer)));
  EXPECT_THAT(
      Vp9SuperframeIndexParser::GetFrameSizes(buffer, arraysize(buffer)),
      ::testing::ElementsAreArray({303, 32}));

  // without the index, the chunk is one frame (the alt-ref frame ends in
  // 0x00, which is not a superframe marker)
  EXPECT_FALSE(Vp9SuperframeIndexParser::HasSuperframeIndex(buffer, 303));
  EXPECT_THAT(Vp9SuperframeIndexParser::GetFrameSizes(buffer, 303),
              ::testing::ElementsAreArray({303}));
}

TEST_F(Vp9SuperframeIndexParserTest, TestSampleIndexOnly) {
  // the superframe_index() of packet 1 of media/vp9_p0_420_8bit.ivf
  // fuzzer::conv: data
  const uint8_t buffer[] = {0xc9, 0x2f, 0x01, 0x20, 0x00, 0xc9};
  // fuzzer::conv: begin
  BitBuffer bit_buffer(buffer, arraysize(buffer));
  auto superframe_index =
      Vp9SuperframeIndexParser::ParseSuperframeIndex(&bit_buffer);
  // fuzzer::conv: end

  ASSERT_TRUE(superframe_index != nullptr);
  EXPECT_THAT(superframe_index->frame_sizes,
              ::testing::ElementsAreArray({303, 32}));
  EXPECT_EQ(6, superframe_index->index_size);
}

TEST_F(Vp9SuperframeIndexParserTest, TestThreeByteSizes) {
  // hand-crafted: a superframe_index() with SzBytes: 3 and NumFrames: 3
  // (0xd2 = 0b110 10 010), and sizes 0x030201, 0x000001, 0x0000ff
  // fuzzer::conv: data
  const uint8_t buffer[] = {0xd2, 0x01, 0x02, 0x03, 0x01, 0x00,
                            0x00, 0xff, 0x00, 0x00, 0xd2};
  // fuzzer::conv: begin
  BitBuffer bit_buffer(buffer, arraysize(buffer));
  auto superframe_index =
      Vp9SuperframeIndexParser::ParseSuperframeIndex(&bit_buffer);
  // fuzzer::conv: end

  ASSERT_TRUE(superframe_index != nullptr);
  EXPECT_EQ(3, superframe_index->sz_bytes);
  EXPECT_EQ(3, superframe_index->num_frames);
  EXPECT_EQ(11, superframe_index->index_size);
  EXPECT_THAT(superframe_index->frame_sizes,
              ::testing::ElementsAreArray({0x030201, 0x000001, 0x0000ff}));

  // the frames do not fit in a chunk that is just the index
  EXPECT_TRUE(
      Vp9SuperframeIndexParser::HasSuperframeIndex(buffer, arraysize(buffer)));
  EXPECT_TRUE(Vp9SuperframeIndexParser::ParseSuperframeIndex(
                  buffer, arraysize(buffer)) == nullptr);
  EXPECT_TRUE(Vp9SuperframeIndexParser::GetFrameSizes(buffer, arraysize(buffer))
                  .empty());
}

TEST_F(Vp9SuperframeIndexParserTest, TestNoIndex) {
  // the key frame of media/vp9_p0_16x16.ivf ends in 0x80, which is not a
  // superframe marker
  const uint8_t buffer[] = {0x34, 0x9e, 0x23, 0x5b, 0x04, 0x80};
  EXPECT_FALSE(
      Vp9SuperframeIndexParser::HasSuperframeIndex(buffer, arraysize(buffer)));
  EXPECT_TRUE(Vp9SuperframeIndexParser::ParseSuperframeIndex(
                  buffer, arraysize(buffer)) == nullptr);
  EXPECT_THAT(
      Vp9SuperframeIndexParser::GetFrameSizes(buffer, arraysize(buffer)),
      ::testing::ElementsAreArray({6}));

  // a final byte that looks like a superframe marker, but does not match
  // the first byte of the index it would describe
  const uint8_t buffer_mismatch[] = {0x00, 0x01, 0x02, 0x03, 0x04, 0xc9};
  EXPECT_FALSE(Vp9SuperframeIndexParser::HasSuperframeIndex(
      buffer_mismatch, arraysize(buffer_mismatch)));
  // an index larger than the chunk
  const uint8_t buffer_short[] = {0xc9, 0xc9};
  EXPECT_FALSE(Vp9SuperframeIndexParser::HasSuperframeIndex(
      buffer_short, arraysize(buffer_short)));
  // empty chunk
  EXPECT_FALSE(Vp9SuperframeIndexParser::HasSuperframeIndex(buffer, 0));
}

TEST_F(Vp9SuperframeIndexParserTest, TestInvalidIndex) {
  // the two superframe headers differ
  const uint8_t buffer_differ[] = {0xc9, 0x2f, 0x01, 0x20, 0x00, 0xc8};
  BitBuffer bit_buffer(buffer_differ, arraysize(buffer_differ));
  EXPECT_TRUE(Vp9SuperframeIndexParser::ParseSuperframeIndex(&bit_buffer) ==
              nullptr);
  // not a superframe marker
  const uint8_t buffer_marker[] = {0x09, 0x2f, 0x01, 0x20, 0x00, 0x09};
  BitBuffer bit_buffer_marker(buffer_marker, arraysize(buffer_marker));
  EXPECT_TRUE(Vp9SuperframeIndexParser::ParseSuperframeIndex(
                  &bit_buffer_marker) == nullptr);
  // truncated
  BitBuffer bit_buffer_short(buffer_differ, 4);
  EXPECT_TRUE(Vp9SuperframeIndexParser::ParseSuperframeIndex(
                  &bit_buffer_short) == nullptr);
}

}  // namespace vp9hdr

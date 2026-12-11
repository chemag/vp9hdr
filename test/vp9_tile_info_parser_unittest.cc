/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "vp9_tile_info_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "rtc_common.h"
#include "vp9_common.h"

namespace vp9hdr {

class Vp9TileInfoParserTest : public ::testing::Test {
 public:
  Vp9TileInfoParserTest() {}
  ~Vp9TileInfoParserTest() override {}
};

TEST_F(Vp9TileInfoParserTest, TestCalcLog2TileCols) {
  // 176 pixels: MiCols: 22, Sb64Cols: 3
  EXPECT_EQ(0, Vp9TileInfoParser::CalcMinLog2TileCols(3));
  EXPECT_EQ(0, Vp9TileInfoParser::CalcMaxLog2TileCols(3));
  // 512 pixels: Sb64Cols: 8
  EXPECT_EQ(0, Vp9TileInfoParser::CalcMinLog2TileCols(8));
  EXPECT_EQ(1, Vp9TileInfoParser::CalcMaxLog2TileCols(8));
  // 1920 pixels: Sb64Cols: 30
  EXPECT_EQ(0, Vp9TileInfoParser::CalcMinLog2TileCols(30));
  EXPECT_EQ(2, Vp9TileInfoParser::CalcMaxLog2TileCols(30));
  // 4160 pixels: Sb64Cols: 65
  EXPECT_EQ(1, Vp9TileInfoParser::CalcMinLog2TileCols(65));
  EXPECT_EQ(4, Vp9TileInfoParser::CalcMaxLog2TileCols(65));
  // 65536 pixels: Sb64Cols: 1024
  EXPECT_EQ(4, Vp9TileInfoParser::CalcMinLog2TileCols(1024));
  EXPECT_EQ(8, Vp9TileInfoParser::CalcMaxLog2TileCols(1024));
}

TEST_F(Vp9TileInfoParserTest, TestSampleOneTile) {
  // tile_info() from the key frame of media/vp9_p0_420_8bit.ivf (176x144,
  // so no increment_tile_cols_log2 bits, and tile_rows_log2 at bit 123),
  // realigned to a byte boundary
  // fuzzer::conv: data
  const uint8_t buffer[] = {0x00};
  // fuzzer::conv: begin
  auto tile_info =
      Vp9TileInfoParser::ParseTileInfo(buffer, arraysize(buffer), 3);
  // fuzzer::conv: end

  ASSERT_TRUE(tile_info != nullptr);
  EXPECT_EQ(3, tile_info->sb64_cols);
  EXPECT_EQ(0, tile_info->min_log2_tile_cols);
  EXPECT_EQ(0, tile_info->max_log2_tile_cols);
  EXPECT_TRUE(tile_info->increment_tile_cols_log2.empty());
  EXPECT_EQ(0, tile_info->tile_cols_log2);
  EXPECT_EQ(0, tile_info->tile_rows_log2);
}

TEST_F(Vp9TileInfoParserTest, TestSampleTwoTileColumns) {
  // tile_info() from the second frame of
  // media/vp9_p0_512x64_er_seg_tiles.ivf (512x64, bits 214-215 of the
  // frame), realigned to a byte boundary
  // fuzzer::conv: data
  const uint8_t buffer[] = {0x80};
  // fuzzer::conv: begin
  auto tile_info =
      Vp9TileInfoParser::ParseTileInfo(buffer, arraysize(buffer), 8);
  // fuzzer::conv: end

  ASSERT_TRUE(tile_info != nullptr);
  EXPECT_EQ(0, tile_info->min_log2_tile_cols);
  EXPECT_EQ(1, tile_info->max_log2_tile_cols);
  EXPECT_THAT(tile_info->increment_tile_cols_log2,
              ::testing::ElementsAreArray({1}));
  EXPECT_EQ(1, tile_info->tile_cols_log2);
  EXPECT_EQ(0, tile_info->tile_rows_log2);
}

TEST_F(Vp9TileInfoParserTest, TestTileRows) {
  // hand-crafted: Sb64Cols: 32, increment_tile_cols_log2: 1 1 0,
  // tile_rows_log2: 1, increment_tile_rows_log2: 1
  // fuzzer::conv: data
  const uint8_t buffer[] = {0xd8};
  // fuzzer::conv: begin
  auto tile_info =
      Vp9TileInfoParser::ParseTileInfo(buffer, arraysize(buffer), 32);
  // fuzzer::conv: end

  ASSERT_TRUE(tile_info != nullptr);
  EXPECT_EQ(0, tile_info->min_log2_tile_cols);
  EXPECT_EQ(3, tile_info->max_log2_tile_cols);
  EXPECT_THAT(tile_info->increment_tile_cols_log2,
              ::testing::ElementsAreArray({1, 1, 0}));
  EXPECT_EQ(2, tile_info->tile_cols_log2);
  EXPECT_EQ(1, tile_info->increment_tile_rows_log2);
  EXPECT_EQ(2, tile_info->tile_rows_log2);
}

TEST_F(Vp9TileInfoParserTest, TestMaxTileCols) {
  // hand-crafted: Sb64Cols: 65 (minLog2TileCols: 1), increment_tile_cols_log2:
  // 1 1 1 (stops at maxLog2TileCols: 4), tile_rows_log2: 0
  const uint8_t buffer[] = {0xe0};
  auto tile_info =
      Vp9TileInfoParser::ParseTileInfo(buffer, arraysize(buffer), 65);

  ASSERT_TRUE(tile_info != nullptr);
  EXPECT_THAT(tile_info->increment_tile_cols_log2,
              ::testing::ElementsAreArray({1, 1, 1}));
  EXPECT_EQ(4, tile_info->tile_cols_log2);
  EXPECT_EQ(0, tile_info->tile_rows_log2);
}

TEST_F(Vp9TileInfoParserTest, TestInvalid) {
  const uint8_t buffer[] = {0xff};
  // sb64_cols too large
  EXPECT_TRUE(Vp9TileInfoParser::ParseTileInfo(buffer, arraysize(buffer),
                                               1025) == nullptr);
  // truncated
  EXPECT_TRUE(Vp9TileInfoParser::ParseTileInfo(buffer, 0, 3) == nullptr);
}

}  // namespace vp9hdr

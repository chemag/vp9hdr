/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 * SPDX-License-Identifier: BSD-3-Clause
 */

#pragma once

#include <stdio.h>

#include <memory>
#include <vector>

#include "rtc_common.h"

namespace vp9hdr {

// A class for parsing out a VP9 tile info (`tile_info()`, as defined in
// Section 6.2.13 of the VP9 Bitstream & Decoding Process Specification
// v0.6, using the tile size calculation of Section 6.2.14) from a VP9
// uncompressed header.
class Vp9TileInfoParser {
 public:
  // Largest Sb64Cols for a 16-bit FrameWidth (6.2.6):
  // ((((65536 + 7) >> 3) + 7) >> 3) = 1024
  const static uint32_t kMaxSb64Cols = 1024;

  // The parsed state of the tile_info().
  struct TileInfoState {
    TileInfoState() = default;
    ~TileInfoState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    TileInfoState(const TileInfoState&) = delete;
    TileInfoState(TileInfoState&&) = delete;
    TileInfoState& operator=(const TileInfoState&) = delete;
    TileInfoState& operator=(TileInfoState&&) = delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE

    // input parameters
    uint32_t sb64_cols = 0;

    // contents
    // increment_tile_cols_log2, for every one read (none when
    // minLog2TileCols equals maxLog2TileCols)
    std::vector<uint32_t> increment_tile_cols_log2;
    // tile_rows_log2 is first read as f(1), and then incremented by
    // increment_tile_rows_log2 (read only when the first bit is 1)
    uint32_t increment_tile_rows_log2 = 0;
    uint32_t tile_rows_log2 = 0;

    // derived values
    uint32_t min_log2_tile_cols = 0;
    uint32_t max_log2_tile_cols = 0;
    uint32_t tile_cols_log2 = 0;
  };

  // Parse tile_info() state from the supplied buffer. sb64_cols is the
  // frame width in 64x64 superblocks (Sb64Cols, see 6.2.6).
  static std::unique_ptr<TileInfoState> ParseTileInfo(
      const uint8_t* data, size_t length, uint32_t sb64_cols) noexcept;
  static std::unique_ptr<TileInfoState> ParseTileInfo(
      BitBuffer* bit_buffer, uint32_t sb64_cols) noexcept;

  // 6.2.14 calc_min_log2_tile_cols() and calc_max_log2_tile_cols().
  // sb64_cols must be at most kMaxSb64Cols.
  static uint32_t CalcMinLog2TileCols(uint32_t sb64_cols) noexcept;
  static uint32_t CalcMaxLog2TileCols(uint32_t sb64_cols) noexcept;
};

}  // namespace vp9hdr

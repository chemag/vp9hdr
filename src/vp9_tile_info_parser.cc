/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "vp9_tile_info_parser.h"

#include <stdio.h>

#include <cinttypes>
#include <cstdint>
#include <memory>
#include <vector>

#include "vp9_common.h"

namespace vp9hdr {

uint32_t Vp9TileInfoParser::CalcMinLog2TileCols(uint32_t sb64_cols) noexcept {
  // 6.2.14 calc_min_log2_tile_cols()
  uint32_t min_log2 = 0;
  // the bound on sb64_cols keeps the shift well below 32 bits
  while ((kMaxTileWidthB64 << min_log2) < sb64_cols) {
    min_log2++;
  }
  return min_log2;
}

uint32_t Vp9TileInfoParser::CalcMaxLog2TileCols(uint32_t sb64_cols) noexcept {
  // 6.2.14 calc_max_log2_tile_cols()
  uint32_t max_log2 = 1;
  while ((sb64_cols >> max_log2) >= kMinTileWidthB64) {
    max_log2++;
  }
  return max_log2 - 1;
}

// Parse tile_info() state from the supplied buffer.
std::unique_ptr<Vp9TileInfoParser::TileInfoState>
Vp9TileInfoParser::ParseTileInfo(const uint8_t* data, size_t length,
                                 uint32_t sb64_cols) noexcept {
  BitBuffer bit_buffer(data, length);
  return ParseTileInfo(&bit_buffer, sb64_cols);
}

std::unique_ptr<Vp9TileInfoParser::TileInfoState>
Vp9TileInfoParser::ParseTileInfo(BitBuffer* bit_buffer,
                                 uint32_t sb64_cols) noexcept {
  uint32_t bits_tmp;

  // 6.2.13 tile_info()
  auto tile_info = std::make_unique<TileInfoState>();

  // input parameters
  if (sb64_cols > kMaxSb64Cols) {
#ifdef FPRINT_ERRORS
    fprintf(stderr,
            "invalid sb64_cols: %" PRIu32 " not in range [0, %" PRIu32 "]\n",
            sb64_cols, kMaxSb64Cols);
#endif  // FPRINT_ERRORS
    return nullptr;
  }
  tile_info->sb64_cols = sb64_cols;

  // minLog2TileCols = calc_min_log2_tile_cols()
  tile_info->min_log2_tile_cols = CalcMinLog2TileCols(sb64_cols);
  // maxLog2TileCols = calc_max_log2_tile_cols()
  tile_info->max_log2_tile_cols = CalcMaxLog2TileCols(sb64_cols);

  tile_info->tile_cols_log2 = tile_info->min_log2_tile_cols;
  while (tile_info->tile_cols_log2 < tile_info->max_log2_tile_cols) {
    // increment_tile_cols_log2  f(1)
    if (!bit_buffer->ReadBits(1, bits_tmp)) {
      return nullptr;
    }
    tile_info->increment_tile_cols_log2.push_back(bits_tmp);
    if (bits_tmp == 1) {
      tile_info->tile_cols_log2++;
    } else {
      break;
    }
  }

  // tile_rows_log2  f(1)
  if (!bit_buffer->ReadBits(1, tile_info->tile_rows_log2)) {
    return nullptr;
  }
  if (tile_info->tile_rows_log2 == 1) {
    // increment_tile_rows_log2  f(1)
    if (!bit_buffer->ReadBits(1, tile_info->increment_tile_rows_log2)) {
      return nullptr;
    }
    tile_info->tile_rows_log2 += tile_info->increment_tile_rows_log2;
  }

  return tile_info;
}

#ifdef FDUMP_DEFINE
void Vp9TileInfoParser::TileInfoState::fdump(FILE* outfp,
                                             int indent_level) const {
  fprintf(outfp, "tile_info {");
  indent_level = indent_level_incr(indent_level);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "increment_tile_cols_log2 {");
  for (const uint32_t& v : increment_tile_cols_log2) {
    fprintf(outfp, " %" PRIu32, v);
  }
  fprintf(outfp, " }");

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "tile_cols_log2: %" PRIu32, tile_cols_log2);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "tile_rows_log2: %" PRIu32, tile_rows_log2);

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}
#endif  // FDUMP_DEFINE

}  // namespace vp9hdr

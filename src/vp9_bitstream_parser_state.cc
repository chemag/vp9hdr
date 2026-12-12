/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "vp9_bitstream_parser_state.h"

#include <cstdint>

#include "vp9_common.h"

namespace vp9hdr {

void Vp9BitstreamParserState::UpdateColorConfig(
    uint32_t new_bit_depth, uint32_t new_color_space, uint32_t new_color_range,
    uint32_t new_subsampling_x, uint32_t new_subsampling_y) noexcept {
  has_color_config = true;
  bit_depth = new_bit_depth;
  color_space = new_color_space;
  color_range = new_color_range;
  subsampling_x = new_subsampling_x;
  subsampling_y = new_subsampling_y;
}

void Vp9BitstreamParserState::UpdateRefFrames(
    uint32_t refresh_frame_flags, uint32_t frame_width, uint32_t frame_height,
    uint32_t frame_subsampling_x, uint32_t frame_subsampling_y,
    uint32_t frame_bit_depth) noexcept {
  for (uint32_t i = 0; i < kNumRefFrames; i++) {
    if (((refresh_frame_flags >> i) & 0x1U) == 1) {
      ref_frame_valid[i] = true;
      ref_frame_width[i] = frame_width;
      ref_frame_height[i] = frame_height;
      ref_subsampling_x[i] = frame_subsampling_x;
      ref_subsampling_y[i] = frame_subsampling_y;
      ref_bit_depth[i] = frame_bit_depth;
    }
  }
}

bool Vp9BitstreamParserState::GetRefFrameSize(uint32_t ref_frame_idx,
                                              uint32_t& width,
                                              uint32_t& height) const noexcept {
  if (ref_frame_idx >= kNumRefFrames || !ref_frame_valid[ref_frame_idx]) {
    return false;
  }
  width = ref_frame_width[ref_frame_idx];
  height = ref_frame_height[ref_frame_idx];
  return true;
}

}  // namespace vp9hdr

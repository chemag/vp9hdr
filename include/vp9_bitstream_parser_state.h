/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 * SPDX-License-Identifier: BSD-3-Clause
 */

#pragma once

#include <stdio.h>

#include <cstdint>

#include "vp9_common.h"

namespace vp9hdr {

// A class for keeping the state of a VP9 bitstream across frames.
//
// Parsing a VP9 uncompressed header needs some state from previous frames:
// * an inter frame that takes its size from a reference frame
//   (frame_size_with_refs(), 6.2.5) needs RefFrameWidth[] and
//   RefFrameHeight[] to compute Sb64Cols for tile_info() (6.2.13), and
// * inter frames do not code a color_config(), and keep the BitDepth,
//   color space, and subsampling of the previous frames.
// This keeps the per-slot reference frame information that the reference
// frame update process (8.10) stores, and the color config variables of
// the last frame that set them.
struct Vp9BitstreamParserState {
  Vp9BitstreamParserState() = default;
  ~Vp9BitstreamParserState() = default;
  // disable copy ctor, move ctor, and copy&move assignments
  Vp9BitstreamParserState(const Vp9BitstreamParserState&) = delete;
  Vp9BitstreamParserState(Vp9BitstreamParserState&&) = delete;
  Vp9BitstreamParserState& operator=(const Vp9BitstreamParserState&) = delete;
  Vp9BitstreamParserState& operator=(Vp9BitstreamParserState&&) = delete;

  // 8.10 reference frame update process: per-slot information. A slot is
  // valid once a frame has refreshed it.
  bool ref_frame_valid[kNumRefFrames] = {};
  uint32_t ref_frame_width[kNumRefFrames] = {};
  uint32_t ref_frame_height[kNumRefFrames] = {};
  uint32_t ref_subsampling_x[kNumRefFrames] = {};
  uint32_t ref_subsampling_y[kNumRefFrames] = {};
  uint32_t ref_bit_depth[kNumRefFrames] = {};

  // color config variables (BitDepth, color_space, color_range,
  // subsampling_x, subsampling_y) of the last key frame or intra-only
  // frame. Valid once has_color_config is true.
  bool has_color_config = false;
  uint32_t bit_depth = 0;
  uint32_t color_space = 0;
  uint32_t color_range = 0;
  uint32_t subsampling_x = 0;
  uint32_t subsampling_y = 0;

  // Store the color config variables of a key frame or intra-only frame.
  void UpdateColorConfig(uint32_t new_bit_depth, uint32_t new_color_space,
                         uint32_t new_color_range, uint32_t new_subsampling_x,
                         uint32_t new_subsampling_y) noexcept;

  // 8.10: update every slot i for which bit i of refresh_frame_flags is 1.
  void UpdateRefFrames(uint32_t refresh_frame_flags, uint32_t frame_width,
                       uint32_t frame_height, uint32_t frame_subsampling_x,
                       uint32_t frame_subsampling_y,
                       uint32_t frame_bit_depth) noexcept;

  // Get the size of the frame in slot ref_frame_idx. Returns false if the
  // index is out of range, or the slot was never refreshed.
  bool GetRefFrameSize(uint32_t ref_frame_idx, uint32_t& width,
                       uint32_t& height) const noexcept;
};

}  // namespace vp9hdr

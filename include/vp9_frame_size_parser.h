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

// A class for parsing out the VP9 frame size syntax structures from a VP9
// uncompressed header, as defined in the VP9 Bitstream & Decoding Process
// Specification v0.6:
// * `frame_size()` (Section 6.2.3)
// * `render_size()` (Section 6.2.4)
// * `frame_size_with_refs()` (Section 6.2.5)
class Vp9FrameSizeParser {
 public:
  // The parsed state of the frame_size().
  struct FrameSizeState {
    FrameSizeState() = default;
    ~FrameSizeState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    FrameSizeState(const FrameSizeState&) = delete;
    FrameSizeState(FrameSizeState&&) = delete;
    FrameSizeState& operator=(const FrameSizeState&) = delete;
    FrameSizeState& operator=(FrameSizeState&&) = delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE

    // contents
    uint32_t frame_width_minus_1 = 0;
    uint32_t frame_height_minus_1 = 0;

    // derived values
    // FrameWidth, FrameHeight
    uint32_t frame_width = 0;
    uint32_t frame_height = 0;
  };

  // The parsed state of the render_size().
  struct RenderSizeState {
    RenderSizeState() = default;
    ~RenderSizeState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    RenderSizeState(const RenderSizeState&) = delete;
    RenderSizeState(RenderSizeState&&) = delete;
    RenderSizeState& operator=(const RenderSizeState&) = delete;
    RenderSizeState& operator=(RenderSizeState&&) = delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE

    // contents
    uint32_t render_and_frame_size_different = 0;
    uint32_t render_width_minus_1 = 0;
    uint32_t render_height_minus_1 = 0;
  };

  // The parsed state of the frame_size_with_refs().
  struct FrameSizeWithRefsState {
    FrameSizeWithRefsState() = default;
    ~FrameSizeWithRefsState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    FrameSizeWithRefsState(const FrameSizeWithRefsState&) = delete;
    FrameSizeWithRefsState(FrameSizeWithRefsState&&) = delete;
    FrameSizeWithRefsState& operator=(const FrameSizeWithRefsState&) = delete;
    FrameSizeWithRefsState& operator=(FrameSizeWithRefsState&&) = delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE

    // contents
    // found_ref[i] for every i read: the loop stops at the first 1, so
    // this has between 1 and 3 elements
    std::vector<uint32_t> found_ref;
    // only when no found_ref is 1
    std::unique_ptr<struct FrameSizeState> frame_size;
    std::unique_ptr<struct RenderSizeState> render_size;

    // derived values
    // index i (0..2) of the found_ref equal to 1, or -1 if there is none.
    // The frame size is then that of reference frame ref_frame_idx[i].
    int32_t found_ref_index = -1;
  };

  // Parse frame_size() state from the supplied buffer.
  static std::unique_ptr<FrameSizeState> ParseFrameSize(const uint8_t* data,
                                                        size_t length) noexcept;
  static std::unique_ptr<FrameSizeState> ParseFrameSize(
      BitBuffer* bit_buffer) noexcept;

  // Parse render_size() state from the supplied buffer.
  static std::unique_ptr<RenderSizeState> ParseRenderSize(
      const uint8_t* data, size_t length) noexcept;
  static std::unique_ptr<RenderSizeState> ParseRenderSize(
      BitBuffer* bit_buffer) noexcept;

  // Parse frame_size_with_refs() state from the supplied buffer.
  static std::unique_ptr<FrameSizeWithRefsState> ParseFrameSizeWithRefs(
      const uint8_t* data, size_t length) noexcept;
  static std::unique_ptr<FrameSizeWithRefsState> ParseFrameSizeWithRefs(
      BitBuffer* bit_buffer) noexcept;
};

}  // namespace vp9hdr

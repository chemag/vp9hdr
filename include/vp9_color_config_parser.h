/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 * SPDX-License-Identifier: BSD-3-Clause
 */

#pragma once

#include <stdio.h>

#include <memory>

#include "rtc_common.h"

namespace vp9hdr {

// A class for parsing out a VP9 color config (`color_config()`, as defined
// in Section 6.2.2 of the VP9 Bitstream & Decoding Process Specification
// v0.6) from a VP9 uncompressed header.
class Vp9ColorConfigParser {
 public:
  // The parsed state of the color_config().
  struct ColorConfigState {
    ColorConfigState() = default;
    ~ColorConfigState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    ColorConfigState(const ColorConfigState&) = delete;
    ColorConfigState(ColorConfigState&&) = delete;
    ColorConfigState& operator=(const ColorConfigState&) = delete;
    ColorConfigState& operator=(ColorConfigState&&) = delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE

    // input parameters
    uint32_t profile = 0;

    // contents
    uint32_t ten_or_twelve_bit = 0;
    uint32_t color_space = 0;
    uint32_t color_range = 0;
    uint32_t subsampling_x = 0;
    uint32_t subsampling_y = 0;
    uint32_t reserved_zero = 0;

    // derived values
    // BitDepth (8, 10, or 12)
    uint32_t bit_depth = 0;
  };

  // Parse color_config() state from the supplied buffer.
  static std::unique_ptr<ColorConfigState> ParseColorConfig(
      const uint8_t* data, size_t length, uint32_t profile) noexcept;
  static std::unique_ptr<ColorConfigState> ParseColorConfig(
      BitBuffer* bit_buffer, uint32_t profile) noexcept;
};

}  // namespace vp9hdr

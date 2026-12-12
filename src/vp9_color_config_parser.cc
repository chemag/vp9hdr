/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "vp9_color_config_parser.h"

#include <stdio.h>

#include <cinttypes>
#include <cstdint>
#include <memory>

#include "vp9_common.h"

namespace vp9hdr {

// Parse color_config() state from the supplied buffer.
std::unique_ptr<Vp9ColorConfigParser::ColorConfigState>
Vp9ColorConfigParser::ParseColorConfig(const uint8_t* data, size_t length,
                                       uint32_t profile) noexcept {
  BitBuffer bit_buffer(data, length);
  return ParseColorConfig(&bit_buffer, profile);
}

std::unique_ptr<Vp9ColorConfigParser::ColorConfigState>
Vp9ColorConfigParser::ParseColorConfig(BitBuffer* bit_buffer,
                                       uint32_t profile) noexcept {
  // 6.2.2 color_config()
  auto color_config = std::make_unique<ColorConfigState>();

  // input parameters
  if (profile > 3) {
#ifdef FPRINT_ERRORS
    fprintf(stderr, "invalid profile: %" PRIu32 " not in range [0, 3]\n",
            profile);
#endif  // FPRINT_ERRORS
    return nullptr;
  }
  color_config->profile = profile;

  if (color_config->profile >= 2) {
    // ten_or_twelve_bit  f(1)
    if (!bit_buffer->ReadBits(1, color_config->ten_or_twelve_bit)) {
      return nullptr;
    }
    color_config->bit_depth = color_config->ten_or_twelve_bit ? 12 : 10;
  } else {
    color_config->bit_depth = 8;
  }

  // color_space  f(3)
  if (!bit_buffer->ReadBits(3, color_config->color_space)) {
    return nullptr;
  }

  // 7.2.2: profile_low_bit is the low bit of Profile
  bool profile_low_bit = (color_config->profile & 0x1U) == 1;
  if (color_config->color_space != CS_RGB) {
    // color_range  f(1)
    if (!bit_buffer->ReadBits(1, color_config->color_range)) {
      return nullptr;
    }
    if (profile_low_bit) {
      // subsampling_x  f(1)
      if (!bit_buffer->ReadBits(1, color_config->subsampling_x)) {
        return nullptr;
      }
      // subsampling_y  f(1)
      if (!bit_buffer->ReadBits(1, color_config->subsampling_y)) {
        return nullptr;
      }
      // reserved_zero  f(1)
      if (!bit_buffer->ReadBits(1, color_config->reserved_zero)) {
        return nullptr;
      }
      // 7.2.2: "It is a requirement of bitstream conformance that either
      // subsampling_x is equal to 0 or subsampling_y is equal to 0 when
      // profile_low_bit is equal to 1."
      if (color_config->subsampling_x == 1 &&
          color_config->subsampling_y == 1) {
#ifdef FPRINT_ERRORS
        fprintf(stderr,
                "invalid color_config: 4:2:0 subsampling in profile %" PRIu32
                "\n",
                color_config->profile);
#endif  // FPRINT_ERRORS
        return nullptr;
      }
    } else {
      color_config->subsampling_x = 1;
      color_config->subsampling_y = 1;
    }
  } else {
    color_config->color_range = 1;
    // 7.2.2: "It is a requirement of bitstream conformance that color_space
    // is not equal to CS_RGB when profile_low_bit is equal to 0."
    if (!profile_low_bit) {
#ifdef FPRINT_ERRORS
      fprintf(stderr, "invalid color_config: CS_RGB in profile %" PRIu32 "\n",
              color_config->profile);
#endif  // FPRINT_ERRORS
      return nullptr;
    }
    color_config->subsampling_x = 0;
    color_config->subsampling_y = 0;
    // reserved_zero  f(1)
    if (!bit_buffer->ReadBits(1, color_config->reserved_zero)) {
      return nullptr;
    }
  }

  // 7.2: "reserved_zero shall be equal to 0."
  if (color_config->reserved_zero != 0) {
#ifdef FPRINT_ERRORS
    fprintf(stderr, "invalid color_config: reserved_zero: %" PRIu32 "\n",
            color_config->reserved_zero);
#endif  // FPRINT_ERRORS
    return nullptr;
  }

  return color_config;
}

#ifdef FDUMP_DEFINE
void Vp9ColorConfigParser::ColorConfigState::fdump(FILE* outfp,
                                                   int indent_level) const {
  fprintf(outfp, "color_config {");
  indent_level = indent_level_incr(indent_level);

  if (profile >= 2) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "ten_or_twelve_bit: %" PRIu32, ten_or_twelve_bit);
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "bit_depth: %" PRIu32, bit_depth);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "color_space: %" PRIu32 " (%s)", color_space,
          ColorSpaceToString(color_space).c_str());

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "color_range: %" PRIu32 " (%s)", color_range,
          ColorRangeToString(color_range).c_str());

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "subsampling_x: %" PRIu32, subsampling_x);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "subsampling_y: %" PRIu32, subsampling_y);

  if ((profile & 0x1U) == 1) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "reserved_zero: %" PRIu32, reserved_zero);
  }

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}
#endif  // FDUMP_DEFINE

}  // namespace vp9hdr

/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 * SPDX-License-Identifier: BSD-3-Clause
 */

#pragma once

#include <stdio.h>

#include <cstdint>
#include <string>

#include "rtc_common.h"

namespace vp9hdr {

// General note: this is based off the VP9 Bitstream & Decoding Process
// Specification, version 0.6 (2016-03-31). Section numbers in comments
// refer to that version.
// https://storage.googleapis.com/downloads.webmproject.org/docs/vp9/vp9-bitstream-specification-v0.6-20160331-draft.pdf

// 3 Symbols (and abbreviated terms)
// Number of reference frames that can be used for inter prediction
const uint32_t kRefsPerFrame = 3;
// Number of reference frame slots
const uint32_t kNumRefFrames = 8;
// Number of bits used to code the frame sizes (frame_width_minus_1 and
// friends)
const uint32_t kFrameSizeBits = 16;

// 7.2 Uncompressed header semantics: "frame_marker shall be equal to 2"
const uint32_t kFrameMarker = 2;

// 7.2.1 Frame sync semantics: frame_sync_byte_{0,1,2}
const uint32_t kFrameSyncByte0 = 0x49;
const uint32_t kFrameSyncByte1 = 0x83;
const uint32_t kFrameSyncByte2 = 0x42;

// 7.2 Uncompressed header semantics: frame_type
enum FrameType : uint8_t {
  KEY_FRAME = 0,
  NON_KEY_FRAME = 1,
};

std::string FrameTypeToString(uint32_t frame_type);

// 7.2.2 Color config semantics: color_space
enum ColorSpace : uint8_t {
  CS_UNKNOWN = 0,
  CS_BT_601 = 1,
  CS_BT_709 = 2,
  CS_SMPTE_170 = 3,
  CS_SMPTE_240 = 4,
  CS_BT_2020 = 5,
  CS_RESERVED = 6,
  CS_RGB = 7,
};

std::string ColorSpaceToString(uint32_t color_space);

// 7.2.2 Color config semantics: color_range
enum ColorRange : uint8_t {
  STUDIO_SWING = 0,
  FULL_SWING = 1,
};

std::string ColorRangeToString(uint32_t color_range);

// 7.2.7 Interpolation filter semantics: interpolation_filter. Note that
// EIGHTTAP is 0 and EIGHTTAP_SMOOTH is 1, so the literal_to_type[] table
// in 6.2.7 swaps the first two values of raw_interpolation_filter.
enum InterpolationFilter : uint8_t {
  EIGHTTAP = 0,
  EIGHTTAP_SMOOTH = 1,
  EIGHTTAP_SHARP = 2,
  BILINEAR = 3,
  SWITCHABLE = 4,
};

std::string InterpolationFilterToString(uint32_t interp_filter);

// 3 Symbols (and abbreviated terms): segmentation and tiles
// Number of segments allowed in segmentation map
const uint32_t kMaxSegments = 8;
// Number of segment features
const uint32_t kSegLvlMax = 4;
// Minimum width of a tile in units of superblocks
const uint32_t kMinTileWidthB64 = 4;
// Maximum width of a tile in units of superblocks
const uint32_t kMaxTileWidthB64 = 64;
// Number of loop filter reference deltas and mode deltas (6.2.8)
const uint32_t kLoopFilterRefDeltas = 4;
const uint32_t kLoopFilterModeDeltas = 2;

// 3 Symbols (and abbreviated terms): reference frame types.
// ref_frame_sign_bias[] is indexed by these.
enum ReferenceFrame : uint8_t {
  INTRA_FRAME = 0,
  LAST_FRAME = 1,
  GOLDEN_FRAME = 2,
  ALTREF_FRAME = 3,
};

// 4.9.2 s(n): Signed integer using n bits for the value and 1 bit for a
// sign flag. Returns false if there are not enough bits left.
bool read_signed_integer(BitBuffer* bit_buffer, size_t n,
                         int32_t& value) noexcept;

#if defined(FDUMP_DEFINE)
// fdump() indentation help
int indent_level_incr(int indent_level);
int indent_level_decr(int indent_level);
void fdump_indent_level(FILE* outfp, int indent_level);
// fdump() marker for a syntax structure that we do not parse yet
void fdump_unimplemented(FILE* outfp, const char* structure);
#endif  // FDUMP_DEFINE

// Report a syntax structure that we do not parse yet, e.g.
//   report_unimplemented("loop_filter_params()", "uncompressed_header()")
// The message is worded the same way everywhere, so that a caller can tell
// a bitstream we do not support from a bitstream that is broken. The count
// is process-wide: reset it before a parse if you mean to check it after
// one.
void report_unimplemented(const char* structure, const char* context) noexcept;
uint32_t get_unimplemented_count() noexcept;
void reset_unimplemented_count() noexcept;

// Generic Parsing Options
struct ParsingOptions {
  bool add_offset;
  bool add_length;
  ParsingOptions() : add_offset(true), add_length(true) {}
};

}  // namespace vp9hdr

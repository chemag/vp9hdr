/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "vp9_common.h"

#include <stdio.h>

#include <atomic>
#include <cstdint>
#include <string>

namespace vp9hdr {

std::string FrameTypeToString(uint32_t frame_type) {
  switch (frame_type) {
    case KEY_FRAME:
      return "KEY_FRAME";
    case NON_KEY_FRAME:
      return "NON_KEY_FRAME";
    default:
      return "invalid";
  }
}

std::string ColorSpaceToString(uint32_t color_space) {
  switch (color_space) {
    case CS_UNKNOWN:
      return "CS_UNKNOWN";
    case CS_BT_601:
      return "CS_BT_601";
    case CS_BT_709:
      return "CS_BT_709";
    case CS_SMPTE_170:
      return "CS_SMPTE_170";
    case CS_SMPTE_240:
      return "CS_SMPTE_240";
    case CS_BT_2020:
      return "CS_BT_2020";
    case CS_RESERVED:
      return "CS_RESERVED";
    case CS_RGB:
      return "CS_RGB";
    default:
      return "invalid";
  }
}

std::string ColorRangeToString(uint32_t color_range) {
  switch (color_range) {
    case STUDIO_SWING:
      return "studio_swing";
    case FULL_SWING:
      return "full_swing";
    default:
      return "invalid";
  }
}

std::string InterpolationFilterToString(uint32_t interp_filter) {
  switch (interp_filter) {
    case EIGHTTAP:
      return "EIGHTTAP";
    case EIGHTTAP_SMOOTH:
      return "EIGHTTAP_SMOOTH";
    case EIGHTTAP_SHARP:
      return "EIGHTTAP_SHARP";
    case BILINEAR:
      return "BILINEAR";
    case SWITCHABLE:
      return "SWITCHABLE";
    default:
      return "invalid";
  }
}

bool read_signed_integer(BitBuffer* bit_buffer, size_t n,
                         int32_t& value) noexcept {
  // s(n) only needs a small n (4 or 6 in the uncompressed header)
  if (n > 16) {
    return false;
  }
  uint32_t value_tmp;
  uint32_t sign;
  // value  f(n)
  if (!bit_buffer->ReadBits(n, value_tmp)) {
    return false;
  }
  // sign  f(1)
  if (!bit_buffer->ReadBits(1, sign)) {
    return false;
  }
  value = (sign == 1) ? -static_cast<int32_t>(value_tmp)
                      : static_cast<int32_t>(value_tmp);
  return true;
}

#if defined(FDUMP_DEFINE)
int indent_level_incr(int indent_level) {
  return (indent_level == -1) ? -1 : (indent_level + 1);
}

int indent_level_decr(int indent_level) {
  return (indent_level == -1) ? -1 : (indent_level - 1);
}

void fdump_indent_level(FILE* outfp, int indent_level) {
  if (indent_level == -1) {
    // no indent
    fprintf(outfp, " ");
    return;
  }
  fprintf(outfp, "\n");
  fprintf(outfp, "%*s", 2 * indent_level, "");
}

void fdump_unimplemented(FILE* outfp, const char* structure) {
  // note that this goes to outfp, not to stderr: a dump of a bitstream we
  // do not fully support is still a dump, not an error
  fprintf(outfp, "%s { unimplemented }", structure);
}
#endif  // FDUMP_DEFINE

namespace {
std::atomic<uint32_t> unimplemented_count{0};
}  // namespace

void report_unimplemented(const char* structure, const char* context) noexcept {
  unimplemented_count.fetch_add(1, std::memory_order_relaxed);
#ifdef FPRINT_ERRORS
  fprintf(stderr, "error: unimplemented %s in %s\n", structure, context);
#else
  (void)structure;
  (void)context;
#endif  // FPRINT_ERRORS
}

uint32_t get_unimplemented_count() noexcept {
  return unimplemented_count.load(std::memory_order_relaxed);
}

void reset_unimplemented_count() noexcept {
  unimplemented_count.store(0, std::memory_order_relaxed);
}

}  // namespace vp9hdr

/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "vp9_frame_size_parser.h"

#include <stdio.h>

#include <cinttypes>
#include <cstdint>
#include <memory>
#include <vector>

#include "vp9_common.h"

namespace vp9hdr {

// Parse frame_size() state from the supplied buffer.
std::unique_ptr<Vp9FrameSizeParser::FrameSizeState>
Vp9FrameSizeParser::ParseFrameSize(const uint8_t* data,
                                   size_t length) noexcept {
  BitBuffer bit_buffer(data, length);
  return ParseFrameSize(&bit_buffer);
}

std::unique_ptr<Vp9FrameSizeParser::FrameSizeState>
Vp9FrameSizeParser::ParseFrameSize(BitBuffer* bit_buffer) noexcept {
  // 6.2.3 frame_size()
  auto frame_size = std::make_unique<FrameSizeState>();

  // frame_width_minus_1  f(16)
  if (!bit_buffer->ReadBits(kFrameSizeBits, frame_size->frame_width_minus_1)) {
    return nullptr;
  }

  // frame_height_minus_1  f(16)
  if (!bit_buffer->ReadBits(kFrameSizeBits, frame_size->frame_height_minus_1)) {
    return nullptr;
  }

  // FrameWidth = frame_width_minus_1 + 1 (a 16-bit value plus one cannot
  // overflow)
  frame_size->frame_width = frame_size->frame_width_minus_1 + 1;
  frame_size->frame_height = frame_size->frame_height_minus_1 + 1;

  return frame_size;
}

// Parse render_size() state from the supplied buffer.
std::unique_ptr<Vp9FrameSizeParser::RenderSizeState>
Vp9FrameSizeParser::ParseRenderSize(const uint8_t* data,
                                    size_t length) noexcept {
  BitBuffer bit_buffer(data, length);
  return ParseRenderSize(&bit_buffer);
}

std::unique_ptr<Vp9FrameSizeParser::RenderSizeState>
Vp9FrameSizeParser::ParseRenderSize(BitBuffer* bit_buffer) noexcept {
  // 6.2.4 render_size()
  auto render_size = std::make_unique<RenderSizeState>();

  // render_and_frame_size_different  f(1)
  if (!bit_buffer->ReadBits(1, render_size->render_and_frame_size_different)) {
    return nullptr;
  }

  if (render_size->render_and_frame_size_different == 1) {
    // render_width_minus_1  f(16)
    if (!bit_buffer->ReadBits(kFrameSizeBits,
                              render_size->render_width_minus_1)) {
      return nullptr;
    }
    // render_height_minus_1  f(16)
    if (!bit_buffer->ReadBits(kFrameSizeBits,
                              render_size->render_height_minus_1)) {
      return nullptr;
    }
  }

  return render_size;
}

// Parse frame_size_with_refs() state from the supplied buffer.
std::unique_ptr<Vp9FrameSizeParser::FrameSizeWithRefsState>
Vp9FrameSizeParser::ParseFrameSizeWithRefs(const uint8_t* data,
                                           size_t length) noexcept {
  BitBuffer bit_buffer(data, length);
  return ParseFrameSizeWithRefs(&bit_buffer);
}

std::unique_ptr<Vp9FrameSizeParser::FrameSizeWithRefsState>
Vp9FrameSizeParser::ParseFrameSizeWithRefs(BitBuffer* bit_buffer) noexcept {
  uint32_t bits_tmp;

  // 6.2.5 frame_size_with_refs()
  auto frame_size_with_refs = std::make_unique<FrameSizeWithRefsState>();

  for (uint32_t i = 0; i < kRefsPerFrame; i++) {
    // found_ref  f(1)
    if (!bit_buffer->ReadBits(1, bits_tmp)) {
      return nullptr;
    }
    frame_size_with_refs->found_ref.push_back(bits_tmp);
    if (bits_tmp == 1) {
      // FrameWidth = RefFrameWidth[ref_frame_idx[i]]
      // FrameHeight = RefFrameHeight[ref_frame_idx[i]]
      frame_size_with_refs->found_ref_index = static_cast<int32_t>(i);
      break;
    }
  }

  if (frame_size_with_refs->found_ref_index == -1) {
    // frame_size()
    frame_size_with_refs->frame_size = ParseFrameSize(bit_buffer);
    if (frame_size_with_refs->frame_size == nullptr) {
      return nullptr;
    }
  }
  // else compute_image_size(): nothing to parse

  // render_size()
  frame_size_with_refs->render_size = ParseRenderSize(bit_buffer);
  if (frame_size_with_refs->render_size == nullptr) {
    return nullptr;
  }

  return frame_size_with_refs;
}

#ifdef FDUMP_DEFINE
void Vp9FrameSizeParser::FrameSizeState::fdump(FILE* outfp,
                                               int indent_level) const {
  fprintf(outfp, "frame_size {");
  indent_level = indent_level_incr(indent_level);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "frame_width_minus_1: %" PRIu32, frame_width_minus_1);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "frame_height_minus_1: %" PRIu32, frame_height_minus_1);

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}

void Vp9FrameSizeParser::RenderSizeState::fdump(FILE* outfp,
                                                int indent_level) const {
  fprintf(outfp, "render_size {");
  indent_level = indent_level_incr(indent_level);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "render_and_frame_size_different: %" PRIu32,
          render_and_frame_size_different);

  if (render_and_frame_size_different == 1) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "render_width_minus_1: %" PRIu32, render_width_minus_1);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "render_height_minus_1: %" PRIu32, render_height_minus_1);
  }

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}

void Vp9FrameSizeParser::FrameSizeWithRefsState::fdump(FILE* outfp,
                                                       int indent_level) const {
  fprintf(outfp, "frame_size_with_refs {");
  indent_level = indent_level_incr(indent_level);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "found_ref {");
  for (const uint32_t& v : found_ref) {
    fprintf(outfp, " %" PRIu32, v);
  }
  fprintf(outfp, " }");

  if (frame_size != nullptr) {
    fdump_indent_level(outfp, indent_level);
    frame_size->fdump(outfp, indent_level);
  }

  if (render_size != nullptr) {
    fdump_indent_level(outfp, indent_level);
    render_size->fdump(outfp, indent_level);
  }

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}
#endif  // FDUMP_DEFINE

}  // namespace vp9hdr

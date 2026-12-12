/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "vp9_uncompressed_header_parser.h"

#include <stdio.h>

#include <cinttypes>
#include <cstdint>
#include <memory>

#include "vp9_bitstream_parser_state.h"
#include "vp9_common.h"

namespace vp9hdr {

namespace {
// 6.2.7: literal_to_type[4] = { EIGHTTAP_SMOOTH, EIGHTTAP, EIGHTTAP_SHARP,
// BILINEAR }
const uint32_t kLiteralToType[4] = {EIGHTTAP_SMOOTH, EIGHTTAP, EIGHTTAP_SHARP,
                                    BILINEAR};

// 6.2.1 frame_sync_code()
bool ParseFrameSyncCode(
    BitBuffer* bit_buffer,
    Vp9UncompressedHeaderParser::UncompressedHeaderState* uncompressed_header) {
  // frame_sync_byte_0  f(8)
  if (!bit_buffer->ReadBits(8, uncompressed_header->frame_sync_byte_0)) {
    return false;
  }
  // frame_sync_byte_1  f(8)
  if (!bit_buffer->ReadBits(8, uncompressed_header->frame_sync_byte_1)) {
    return false;
  }
  // frame_sync_byte_2  f(8)
  if (!bit_buffer->ReadBits(8, uncompressed_header->frame_sync_byte_2)) {
    return false;
  }
  // 7.2.1: the bytes shall be equal to 0x49, 0x83, and 0x42
  if (uncompressed_header->frame_sync_byte_0 != kFrameSyncByte0 ||
      uncompressed_header->frame_sync_byte_1 != kFrameSyncByte1 ||
      uncompressed_header->frame_sync_byte_2 != kFrameSyncByte2) {
#ifdef FPRINT_ERRORS
    fprintf(stderr,
            "invalid frame_sync_code: 0x%02" PRIx32 " 0x%02" PRIx32
            " 0x%02" PRIx32 "\n",
            uncompressed_header->frame_sync_byte_0,
            uncompressed_header->frame_sync_byte_1,
            uncompressed_header->frame_sync_byte_2);
#endif  // FPRINT_ERRORS
    return false;
  }
  return true;
}

// 6.1.1 trailing_bits()
bool ParseTrailingBits(BitBuffer* bit_buffer) {
  uint32_t bits_tmp;
  size_t byte_offset = 0;
  size_t bit_offset = 0;
  bit_buffer->GetCurrentOffset(&byte_offset, &bit_offset);
  while (bit_offset != 0) {
    // zero_bit  f(1)
    if (!bit_buffer->ReadBits(1, bits_tmp)) {
      return false;
    }
    // 7.1: "zero_bit shall be equal to 0"
    if (bits_tmp != 0) {
#ifdef FPRINT_ERRORS
      fprintf(stderr, "invalid trailing_bits: zero_bit is 1\n");
#endif  // FPRINT_ERRORS
      return false;
    }
    bit_buffer->GetCurrentOffset(&byte_offset, &bit_offset);
  }
  return true;
}
}  // namespace

// Parse uncompressed_header() state from the supplied buffer.
std::unique_ptr<Vp9UncompressedHeaderParser::UncompressedHeaderState>
Vp9UncompressedHeaderParser::ParseUncompressedHeader(const uint8_t* data,
                                                     size_t length) noexcept {
  Vp9BitstreamParserState bitstream_parser_state;
  return ParseUncompressedHeader(data, length, &bitstream_parser_state);
}

std::unique_ptr<Vp9UncompressedHeaderParser::UncompressedHeaderState>
Vp9UncompressedHeaderParser::ParseUncompressedHeader(
    const uint8_t* data, size_t length,
    Vp9BitstreamParserState* bitstream_parser_state) noexcept {
  BitBuffer bit_buffer(data, length);
  return ParseUncompressedHeader(&bit_buffer, bitstream_parser_state);
}

std::unique_ptr<Vp9UncompressedHeaderParser::UncompressedHeaderState>
Vp9UncompressedHeaderParser::ParseUncompressedHeader(
    BitBuffer* bit_buffer,
    Vp9BitstreamParserState* bitstream_parser_state) noexcept {
  // an empty state if the caller did not provide one
  Vp9BitstreamParserState local_bitstream_parser_state;
  if (bitstream_parser_state == nullptr) {
    bitstream_parser_state = &local_bitstream_parser_state;
  }

  // the frame must start at a byte boundary
  size_t start_byte_offset = 0;
  size_t start_bit_offset = 0;
  bit_buffer->GetCurrentOffset(&start_byte_offset, &start_bit_offset);
  if (start_bit_offset != 0) {
#ifdef FPRINT_ERRORS
    fprintf(stderr, "invalid uncompressed_header: not byte aligned\n");
#endif  // FPRINT_ERRORS
    return nullptr;
  }

  // 6.2 uncompressed_header()
  auto uncompressed_header = std::make_unique<UncompressedHeaderState>();

  // frame_marker  f(2)
  if (!bit_buffer->ReadBits(2, uncompressed_header->frame_marker)) {
    return nullptr;
  }
  // 7.2: "frame_marker shall be equal to 2"
  if (uncompressed_header->frame_marker != kFrameMarker) {
#ifdef FPRINT_ERRORS
    fprintf(stderr, "invalid frame_marker: %" PRIu32 "\n",
            uncompressed_header->frame_marker);
#endif  // FPRINT_ERRORS
    return nullptr;
  }

  // profile_low_bit  f(1)
  if (!bit_buffer->ReadBits(1, uncompressed_header->profile_low_bit)) {
    return nullptr;
  }
  // profile_high_bit  f(1)
  if (!bit_buffer->ReadBits(1, uncompressed_header->profile_high_bit)) {
    return nullptr;
  }
  // Profile = (profile_high_bit << 1) + profile_low_bit
  uncompressed_header->profile = (uncompressed_header->profile_high_bit << 1U) +
                                 uncompressed_header->profile_low_bit;
  if (uncompressed_header->profile == 3) {
    // reserved_zero  f(1)
    if (!bit_buffer->ReadBits(1, uncompressed_header->reserved_zero)) {
      return nullptr;
    }
    // 7.2: "reserved_zero shall be equal to 0"
    if (uncompressed_header->reserved_zero != 0) {
#ifdef FPRINT_ERRORS
      fprintf(stderr,
              "invalid uncompressed_header: reserved_zero: %" PRIu32 "\n",
              uncompressed_header->reserved_zero);
#endif  // FPRINT_ERRORS
      return nullptr;
    }
  }

  // show_existing_frame  f(1)
  if (!bit_buffer->ReadBits(1, uncompressed_header->show_existing_frame)) {
    return nullptr;
  }
  if (uncompressed_header->show_existing_frame == 1) {
    // frame_to_show_map_idx  f(3)
    if (!bit_buffer->ReadBits(3, uncompressed_header->frame_to_show_map_idx)) {
      return nullptr;
    }
    // header_size_in_bytes = 0, refresh_frame_flags = 0,
    // loop_filter_level = 0
    uncompressed_header->header_size_in_bytes = 0;
    uncompressed_header->refresh_frame_flags = 0;
    // the shown frame keeps its own size: report it if known
    bitstream_parser_state->GetRefFrameSize(
        uncompressed_header->frame_to_show_map_idx,
        uncompressed_header->frame_width, uncompressed_header->frame_height);
    // 6.1 frame(): trailing_bits()
    if (!ParseTrailingBits(bit_buffer)) {
      return nullptr;
    }
    size_t byte_offset = 0;
    size_t bit_offset = 0;
    bit_buffer->GetCurrentOffset(&byte_offset, &bit_offset);
    uncompressed_header->uncompressed_header_size =
        byte_offset - start_byte_offset;
    return uncompressed_header;
  }

  // frame_type  f(1)
  if (!bit_buffer->ReadBits(1, uncompressed_header->frame_type)) {
    return nullptr;
  }
  // show_frame  f(1)
  if (!bit_buffer->ReadBits(1, uncompressed_header->show_frame)) {
    return nullptr;
  }
  // error_resilient_mode  f(1)
  if (!bit_buffer->ReadBits(1, uncompressed_header->error_resilient_mode)) {
    return nullptr;
  }

  // the color config of the frame: inter frames keep the previous one
  bool has_color_config = bitstream_parser_state->has_color_config;
  if (has_color_config) {
    uncompressed_header->bit_depth = bitstream_parser_state->bit_depth;
    uncompressed_header->color_space = bitstream_parser_state->color_space;
    uncompressed_header->color_range = bitstream_parser_state->color_range;
    uncompressed_header->subsampling_x = bitstream_parser_state->subsampling_x;
    uncompressed_header->subsampling_y = bitstream_parser_state->subsampling_y;
  }
  bool frame_size_known = false;

  if (uncompressed_header->frame_type == KEY_FRAME) {
    // frame_sync_code()
    if (!ParseFrameSyncCode(bit_buffer, uncompressed_header.get())) {
      return nullptr;
    }
    // color_config()
    uncompressed_header->color_config = Vp9ColorConfigParser::ParseColorConfig(
        bit_buffer, uncompressed_header->profile);
    if (uncompressed_header->color_config == nullptr) {
      return nullptr;
    }
    // frame_size()
    uncompressed_header->frame_size =
        Vp9FrameSizeParser::ParseFrameSize(bit_buffer);
    if (uncompressed_header->frame_size == nullptr) {
      return nullptr;
    }
    // render_size()
    uncompressed_header->render_size =
        Vp9FrameSizeParser::ParseRenderSize(bit_buffer);
    if (uncompressed_header->render_size == nullptr) {
      return nullptr;
    }
    // refresh_frame_flags = 0xFF
    uncompressed_header->refresh_frame_flags = 0xFF;
    // FrameIsIntra = 1
    uncompressed_header->frame_is_intra = true;

  } else {
    if (uncompressed_header->show_frame == 0) {
      // intra_only  f(1)
      if (!bit_buffer->ReadBits(1, uncompressed_header->intra_only)) {
        return nullptr;
      }
    } else {
      uncompressed_header->intra_only = 0;
    }
    // FrameIsIntra = intra_only
    uncompressed_header->frame_is_intra = uncompressed_header->intra_only == 1;

    if (uncompressed_header->error_resilient_mode == 0) {
      // reset_frame_context  f(2)
      if (!bit_buffer->ReadBits(2, uncompressed_header->reset_frame_context)) {
        return nullptr;
      }
    } else {
      uncompressed_header->reset_frame_context = 0;
    }

    if (uncompressed_header->intra_only == 1) {
      // frame_sync_code()
      if (!ParseFrameSyncCode(bit_buffer, uncompressed_header.get())) {
        return nullptr;
      }
      if (uncompressed_header->profile > 0) {
        // color_config()
        uncompressed_header->color_config =
            Vp9ColorConfigParser::ParseColorConfig(
                bit_buffer, uncompressed_header->profile);
        if (uncompressed_header->color_config == nullptr) {
          return nullptr;
        }
      } else {
        // color_space = CS_BT_601, subsampling_x = subsampling_y = 1,
        // BitDepth = 8 (color_range keeps its previous value)
        uncompressed_header->bit_depth = 8;
        uncompressed_header->color_space = CS_BT_601;
        uncompressed_header->subsampling_x = 1;
        uncompressed_header->subsampling_y = 1;
        has_color_config = true;
      }
      // refresh_frame_flags  f(8)
      if (!bit_buffer->ReadBits(8, uncompressed_header->refresh_frame_flags)) {
        return nullptr;
      }
      // frame_size()
      uncompressed_header->frame_size =
          Vp9FrameSizeParser::ParseFrameSize(bit_buffer);
      if (uncompressed_header->frame_size == nullptr) {
        return nullptr;
      }
      // render_size()
      uncompressed_header->render_size =
          Vp9FrameSizeParser::ParseRenderSize(bit_buffer);
      if (uncompressed_header->render_size == nullptr) {
        return nullptr;
      }

    } else {
      // refresh_frame_flags  f(8)
      if (!bit_buffer->ReadBits(8, uncompressed_header->refresh_frame_flags)) {
        return nullptr;
      }
      for (uint32_t i = 0; i < kRefsPerFrame; i++) {
        // ref_frame_idx[i]  f(3)
        if (!bit_buffer->ReadBits(3, uncompressed_header->ref_frame_idx[i])) {
          return nullptr;
        }
        // ref_frame_sign_bias[LAST_FRAME + i]  f(1)
        if (!bit_buffer->ReadBits(
                1, uncompressed_header->ref_frame_sign_bias[LAST_FRAME + i])) {
          return nullptr;
        }
      }
      // frame_size_with_refs()
      uncompressed_header->frame_size_with_refs =
          Vp9FrameSizeParser::ParseFrameSizeWithRefs(bit_buffer);
      if (uncompressed_header->frame_size_with_refs == nullptr) {
        return nullptr;
      }
      int32_t found_ref_index =
          uncompressed_header->frame_size_with_refs->found_ref_index;
      if (found_ref_index >= 0) {
        // FrameWidth = RefFrameWidth[ref_frame_idx[i]]
        // FrameHeight = RefFrameHeight[ref_frame_idx[i]]
        uint32_t ref_frame_idx =
            uncompressed_header
                ->ref_frame_idx[static_cast<uint32_t>(found_ref_index)];
        if (!bitstream_parser_state->GetRefFrameSize(
                ref_frame_idx, uncompressed_header->frame_width,
                uncompressed_header->frame_height)) {
#ifdef FPRINT_ERRORS
          fprintf(stderr,
                  "invalid frame_size_with_refs: reference frame %" PRIu32
                  " has no known size\n",
                  ref_frame_idx);
#endif  // FPRINT_ERRORS
          return nullptr;
        }
        frame_size_known = true;
      }
      // allow_high_precision_mv  f(1)
      if (!bit_buffer->ReadBits(1,
                                uncompressed_header->allow_high_precision_mv)) {
        return nullptr;
      }
      // read_interpolation_filter()
      // is_filter_switchable  f(1)
      if (!bit_buffer->ReadBits(1, uncompressed_header->is_filter_switchable)) {
        return nullptr;
      }
      if (uncompressed_header->is_filter_switchable == 1) {
        uncompressed_header->interpolation_filter = SWITCHABLE;
      } else {
        // raw_interpolation_filter  f(2)
        if (!bit_buffer->ReadBits(
                2, uncompressed_header->raw_interpolation_filter)) {
          return nullptr;
        }
        uncompressed_header->interpolation_filter =
            kLiteralToType[uncompressed_header->raw_interpolation_filter];
      }
    }
  }

  // the color config variables of key frames and intra-only frames
  if (uncompressed_header->color_config != nullptr) {
    uncompressed_header->bit_depth =
        uncompressed_header->color_config->bit_depth;
    uncompressed_header->color_space =
        uncompressed_header->color_config->color_space;
    uncompressed_header->color_range =
        uncompressed_header->color_config->color_range;
    uncompressed_header->subsampling_x =
        uncompressed_header->color_config->subsampling_x;
    uncompressed_header->subsampling_y =
        uncompressed_header->color_config->subsampling_y;
    has_color_config = true;
  }

  // FrameWidth, FrameHeight: from frame_size(), either directly or in
  // frame_size_with_refs()
  const Vp9FrameSizeParser::FrameSizeState* frame_size =
      uncompressed_header->frame_size.get();
  const Vp9FrameSizeParser::RenderSizeState* render_size =
      uncompressed_header->render_size.get();
  if (uncompressed_header->frame_size_with_refs != nullptr) {
    frame_size = uncompressed_header->frame_size_with_refs->frame_size.get();
    render_size = uncompressed_header->frame_size_with_refs->render_size.get();
  }
  if (frame_size != nullptr) {
    uncompressed_header->frame_width = frame_size->frame_width;
    uncompressed_header->frame_height = frame_size->frame_height;
    frame_size_known = true;
  }
  if (!frame_size_known) {
    // cannot happen: every path above either sets the frame size or fails
    return nullptr;
  }
  // render size (6.2.4)
  if (render_size != nullptr &&
      render_size->render_and_frame_size_different == 1) {
    uncompressed_header->render_width = render_size->render_width_minus_1 + 1;
    uncompressed_header->render_height = render_size->render_height_minus_1 + 1;
  } else {
    uncompressed_header->render_width = uncompressed_header->frame_width;
    uncompressed_header->render_height = uncompressed_header->frame_height;
  }
  // compute_image_size() (6.2.6)
  uncompressed_header->mi_cols = (uncompressed_header->frame_width + 7) >> 3U;
  uncompressed_header->mi_rows = (uncompressed_header->frame_height + 7) >> 3U;
  uncompressed_header->sb64_cols = (uncompressed_header->mi_cols + 7) >> 3U;
  uncompressed_header->sb64_rows = (uncompressed_header->mi_rows + 7) >> 3U;

  if (uncompressed_header->error_resilient_mode == 0) {
    // refresh_frame_context  f(1)
    if (!bit_buffer->ReadBits(1, uncompressed_header->refresh_frame_context)) {
      return nullptr;
    }
    // frame_parallel_decoding_mode  f(1)
    if (!bit_buffer->ReadBits(
            1, uncompressed_header->frame_parallel_decoding_mode)) {
      return nullptr;
    }
  } else {
    uncompressed_header->refresh_frame_context = 0;
    uncompressed_header->frame_parallel_decoding_mode = 1;
  }

  // frame_context_idx  f(2)
  if (!bit_buffer->ReadBits(2, uncompressed_header->frame_context_idx)) {
    return nullptr;
  }

  // (FrameIsIntra || error_resilient_mode): setup_past_independence() and
  // save_probs(): decoding process only, nothing to parse

  // loop_filter_params()
  uncompressed_header->loop_filter_params =
      Vp9LoopFilterParamsParser::ParseLoopFilterParams(bit_buffer);
  if (uncompressed_header->loop_filter_params == nullptr) {
    return nullptr;
  }

  // quantization_params()
  uncompressed_header->quantization_params =
      Vp9QuantizationParamsParser::ParseQuantizationParams(bit_buffer);
  if (uncompressed_header->quantization_params == nullptr) {
    return nullptr;
  }

  // segmentation_params()
  uncompressed_header->segmentation_params =
      Vp9SegmentationParamsParser::ParseSegmentationParams(bit_buffer);
  if (uncompressed_header->segmentation_params == nullptr) {
    return nullptr;
  }

  // tile_info()
  uncompressed_header->tile_info = Vp9TileInfoParser::ParseTileInfo(
      bit_buffer, uncompressed_header->sb64_cols);
  if (uncompressed_header->tile_info == nullptr) {
    return nullptr;
  }

  // header_size_in_bytes  f(16)
  if (!bit_buffer->ReadBits(16, uncompressed_header->header_size_in_bytes)) {
    return nullptr;
  }

  // 6.1 frame(): trailing_bits()
  if (!ParseTrailingBits(bit_buffer)) {
    return nullptr;
  }
  size_t byte_offset = 0;
  size_t bit_offset = 0;
  bit_buffer->GetCurrentOffset(&byte_offset, &bit_offset);
  uncompressed_header->uncompressed_header_size =
      byte_offset - start_byte_offset;

  // update the bitstream parser state
  if (has_color_config) {
    bitstream_parser_state->UpdateColorConfig(
        uncompressed_header->bit_depth, uncompressed_header->color_space,
        uncompressed_header->color_range, uncompressed_header->subsampling_x,
        uncompressed_header->subsampling_y);
  }
  // 8.10 reference frame update process
  bitstream_parser_state->UpdateRefFrames(
      uncompressed_header->refresh_frame_flags,
      uncompressed_header->frame_width, uncompressed_header->frame_height,
      uncompressed_header->subsampling_x, uncompressed_header->subsampling_y,
      uncompressed_header->bit_depth);

  return uncompressed_header;
}

#ifdef FDUMP_DEFINE
void Vp9UncompressedHeaderParser::UncompressedHeaderState::fdump(
    FILE* outfp, int indent_level) const {
  fprintf(outfp, "uncompressed_header {");
  indent_level = indent_level_incr(indent_level);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "frame_marker: %" PRIu32, frame_marker);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "profile_low_bit: %" PRIu32, profile_low_bit);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "profile_high_bit: %" PRIu32, profile_high_bit);

  if (profile == 3) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "reserved_zero: %" PRIu32, reserved_zero);
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "show_existing_frame: %" PRIu32, show_existing_frame);

  if (show_existing_frame == 1) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "frame_to_show_map_idx: %" PRIu32, frame_to_show_map_idx);

  } else {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "frame_type: %" PRIu32 " (%s)", frame_type,
            FrameTypeToString(frame_type).c_str());

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "show_frame: %" PRIu32, show_frame);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "error_resilient_mode: %" PRIu32, error_resilient_mode);

    if (frame_type != KEY_FRAME) {
      if (show_frame == 0) {
        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "intra_only: %" PRIu32, intra_only);
      }
      if (error_resilient_mode == 0) {
        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "reset_frame_context: %" PRIu32, reset_frame_context);
      }
    }

    if (frame_type == KEY_FRAME || intra_only == 1) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp,
              "frame_sync_code { 0x%02" PRIx32 " 0x%02" PRIx32 " 0x%02" PRIx32
              " }",
              frame_sync_byte_0, frame_sync_byte_1, frame_sync_byte_2);
    }

    if (color_config != nullptr) {
      fdump_indent_level(outfp, indent_level);
      color_config->fdump(outfp, indent_level);
    }

    if (frame_type != KEY_FRAME) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "refresh_frame_flags: 0x%02" PRIx32, refresh_frame_flags);
    }

    if (frame_size != nullptr) {
      fdump_indent_level(outfp, indent_level);
      frame_size->fdump(outfp, indent_level);
    }

    if (render_size != nullptr) {
      fdump_indent_level(outfp, indent_level);
      render_size->fdump(outfp, indent_level);
    }

    if (frame_type != KEY_FRAME && intra_only == 0) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "ref_frame_idx {");
      for (const uint32_t& v : ref_frame_idx) {
        fprintf(outfp, " %" PRIu32, v);
      }
      fprintf(outfp, " }");

      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "ref_frame_sign_bias {");
      for (uint32_t i = LAST_FRAME; i <= ALTREF_FRAME; i++) {
        fprintf(outfp, " %" PRIu32, ref_frame_sign_bias[i]);
      }
      fprintf(outfp, " }");

      if (frame_size_with_refs != nullptr) {
        fdump_indent_level(outfp, indent_level);
        frame_size_with_refs->fdump(outfp, indent_level);
      }

      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "allow_high_precision_mv: %" PRIu32,
              allow_high_precision_mv);

      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "is_filter_switchable: %" PRIu32, is_filter_switchable);

      if (is_filter_switchable == 0) {
        fdump_indent_level(outfp, indent_level);
        fprintf(outfp, "raw_interpolation_filter: %" PRIu32,
                raw_interpolation_filter);
      }

      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "interpolation_filter: %" PRIu32 " (%s)",
              interpolation_filter,
              InterpolationFilterToString(interpolation_filter).c_str());
    }

    if (error_resilient_mode == 0) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "refresh_frame_context: %" PRIu32, refresh_frame_context);

      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "frame_parallel_decoding_mode: %" PRIu32,
              frame_parallel_decoding_mode);
    }

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "frame_context_idx: %" PRIu32, frame_context_idx);

    if (loop_filter_params != nullptr) {
      fdump_indent_level(outfp, indent_level);
      loop_filter_params->fdump(outfp, indent_level);
    }

    if (quantization_params != nullptr) {
      fdump_indent_level(outfp, indent_level);
      quantization_params->fdump(outfp, indent_level);
    }

    if (segmentation_params != nullptr) {
      fdump_indent_level(outfp, indent_level);
      segmentation_params->fdump(outfp, indent_level);
    }

    if (tile_info != nullptr) {
      fdump_indent_level(outfp, indent_level);
      tile_info->fdump(outfp, indent_level);
    }

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "header_size_in_bytes: %" PRIu32, header_size_in_bytes);

    // derived values
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "profile: %" PRIu32, profile);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "bit_depth: %" PRIu32, bit_depth);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "frame_width: %" PRIu32, frame_width);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "frame_height: %" PRIu32, frame_height);
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "uncompressed_header_size: %zu", uncompressed_header_size);

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}
#endif  // FDUMP_DEFINE

}  // namespace vp9hdr

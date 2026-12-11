/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 * SPDX-License-Identifier: BSD-3-Clause
 */

#pragma once

#include <stdio.h>

#include <memory>

#include "rtc_common.h"
#include "vp9_bitstream_parser_state.h"
#include "vp9_color_config_parser.h"
#include "vp9_common.h"
#include "vp9_frame_size_parser.h"
#include "vp9_loop_filter_params_parser.h"
#include "vp9_quantization_params_parser.h"
#include "vp9_segmentation_params_parser.h"
#include "vp9_tile_info_parser.h"

namespace vp9hdr {

// A class for parsing out a VP9 uncompressed header
// (`uncompressed_header()`, as defined in Section 6.2 of the VP9 Bitstream
// & Decoding Process Specification v0.6, followed by `trailing_bits()`,
// Section 6.1.1) from the start of a VP9 frame.
//
// The compressed header that follows (`compressed_header()`, 6.3) is
// bool-coded, and is not parsed: only its size (header_size_in_bytes) and
// its start (uncompressed_header_size) are kept.
class Vp9UncompressedHeaderParser {
 public:
  // The parsed state of the uncompressed_header().
  struct UncompressedHeaderState {
    UncompressedHeaderState() = default;
    ~UncompressedHeaderState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    UncompressedHeaderState(const UncompressedHeaderState&) = delete;
    UncompressedHeaderState(UncompressedHeaderState&&) = delete;
    UncompressedHeaderState& operator=(const UncompressedHeaderState&) = delete;
    UncompressedHeaderState& operator=(UncompressedHeaderState&&) = delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE

    // contents
    uint32_t frame_marker = 0;
    uint32_t profile_low_bit = 0;
    uint32_t profile_high_bit = 0;
    uint32_t reserved_zero = 0;
    uint32_t show_existing_frame = 0;
    uint32_t frame_to_show_map_idx = 0;
    uint32_t frame_type = 0;
    uint32_t show_frame = 0;
    uint32_t error_resilient_mode = 0;
    // frame_sync_code() (6.2.1): key frames and intra-only frames
    uint32_t frame_sync_byte_0 = 0;
    uint32_t frame_sync_byte_1 = 0;
    uint32_t frame_sync_byte_2 = 0;
    // key frames, and intra-only frames with Profile > 0
    std::unique_ptr<struct Vp9ColorConfigParser::ColorConfigState> color_config;
    // key frames and intra-only frames
    std::unique_ptr<struct Vp9FrameSizeParser::FrameSizeState> frame_size;
    std::unique_ptr<struct Vp9FrameSizeParser::RenderSizeState> render_size;
    // non-key frames
    uint32_t intra_only = 0;
    uint32_t reset_frame_context = 0;
    // 0xFF for key frames (inferred)
    uint32_t refresh_frame_flags = 0;
    // inter frames
    uint32_t ref_frame_idx[kRefsPerFrame] = {0, 0, 0};
    // indexed by reference frame (LAST_FRAME..ALTREF_FRAME): element 0
    // (INTRA_FRAME) is never coded
    uint32_t ref_frame_sign_bias[kRefsPerFrame + 1] = {0, 0, 0, 0};
    std::unique_ptr<struct Vp9FrameSizeParser::FrameSizeWithRefsState>
        frame_size_with_refs;
    uint32_t allow_high_precision_mv = 0;
    // read_interpolation_filter() (6.2.7)
    uint32_t is_filter_switchable = 0;
    uint32_t raw_interpolation_filter = 0;
    // inferred (0 and 1) when error_resilient_mode is 1
    uint32_t refresh_frame_context = 0;
    uint32_t frame_parallel_decoding_mode = 0;
    // the coded value (the decoding process resets it to 0 for intra
    // frames and in error resilient mode, after setup_past_independence())
    uint32_t frame_context_idx = 0;
    std::unique_ptr<struct Vp9LoopFilterParamsParser::LoopFilterParamsState>
        loop_filter_params;
    std::unique_ptr<struct Vp9QuantizationParamsParser::QuantizationParamsState>
        quantization_params;
    std::unique_ptr<struct Vp9SegmentationParamsParser::SegmentationParamsState>
        segmentation_params;
    std::unique_ptr<struct Vp9TileInfoParser::TileInfoState> tile_info;
    // size of the compressed header, in bytes (0 for show_existing_frame)
    uint32_t header_size_in_bytes = 0;

    // derived values
    // Profile
    uint32_t profile = 0;
    // FrameIsIntra
    bool frame_is_intra = false;
    // interpolation_filter (SWITCHABLE, or literal_to_type[] of
    // raw_interpolation_filter)
    uint32_t interpolation_filter = 0;
    // the color config variables of the frame: from color_config(), from the
    // intra-only profile 0 defaults, or (inter frames) from the bitstream
    // parser state. bit_depth is 0 when unknown.
    uint32_t bit_depth = 0;
    uint32_t color_space = 0;
    uint32_t color_range = 0;
    uint32_t subsampling_x = 0;
    uint32_t subsampling_y = 0;
    // FrameWidth, FrameHeight, and the render size
    uint32_t frame_width = 0;
    uint32_t frame_height = 0;
    uint32_t render_width = 0;
    uint32_t render_height = 0;
    // compute_image_size() (6.2.6)
    uint32_t mi_cols = 0;
    uint32_t mi_rows = 0;
    uint32_t sb64_cols = 0;
    uint32_t sb64_rows = 0;
    // size of uncompressed_header() plus trailing_bits(), in bytes: the
    // offset of compressed_header() from the start of the frame
    size_t uncompressed_header_size = 0;
  };

  // Parse uncompressed_header() state from the supplied buffer, which must
  // start at the beginning of a frame. The first version uses an empty
  // bitstream parser state, so it can only parse frames that do not need
  // a previous one (e.g. key frames).
  static std::unique_ptr<UncompressedHeaderState> ParseUncompressedHeader(
      const uint8_t* data, size_t length) noexcept;
  static std::unique_ptr<UncompressedHeaderState> ParseUncompressedHeader(
      const uint8_t* data, size_t length,
      Vp9BitstreamParserState* bitstream_parser_state) noexcept;
  // The bit buffer must be at a byte boundary at the start of the frame.
  // bitstream_parser_state is updated with the color config and the
  // reference frame slots of a frame that parses, and left untouched
  // otherwise.
  static std::unique_ptr<UncompressedHeaderState> ParseUncompressedHeader(
      BitBuffer* bit_buffer,
      Vp9BitstreamParserState* bitstream_parser_state) noexcept;
};

}  // namespace vp9hdr

/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 * SPDX-License-Identifier: BSD-3-Clause
 */

#pragma once

#include <stdio.h>

#include <memory>
#include <vector>

#include "vp9_bitstream_parser_state.h"
#include "vp9_common.h"
#include "vp9_superframe_index_parser.h"
#include "vp9_uncompressed_header_parser.h"

namespace vp9hdr {

// A class for parsing out a chunk of VP9 data, i.e. a compressed sample
// as stored by a container (an IVF frame, or an MP4 sample). A chunk holds
// either one frame (6.1 frame()), or a superframe (Annex B) with several
// frames and an index. This parses the uncompressed header of each frame,
// and locates its compressed header and tile data.
class Vp9FrameParser {
 public:
  // The parsed state of one frame in the chunk.
  struct FrameHeaderState {
    FrameHeaderState() = default;
    ~FrameHeaderState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    FrameHeaderState(const FrameHeaderState&) = delete;
    FrameHeaderState(FrameHeaderState&&) = delete;
    FrameHeaderState& operator=(const FrameHeaderState&) = delete;
    FrameHeaderState& operator=(FrameHeaderState&&) = delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level,
               ParsingOptions parsing_options) const;
#endif  // FDUMP_DEFINE

    // position of the frame: offset from the start of the parsed buffer
    // (the chunk for ParseFrame(), the file for the bitstream parser), and
    // length (sz), in bytes
    size_t offset = 0;
    size_t length = 0;
    // nullptr if the uncompressed header does not parse
    std::unique_ptr<struct Vp9UncompressedHeaderParser::UncompressedHeaderState>
        uncompressed_header;

    // derived values (from the start of the frame, in bytes)
    // compressed_header(): starts after uncompressed_header() and
    // trailing_bits(), and is header_size_in_bytes long
    size_t compressed_header_offset = 0;
    size_t compressed_header_size = 0;
    // decode_tiles(): the rest of the frame (empty for a frame with
    // show_existing_frame, where the rest is padding)
    size_t tile_data_offset = 0;
    size_t tile_data_size = 0;
  };

  // The parsed state of the chunk.
  struct FrameState {
    FrameState() = default;
    ~FrameState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    FrameState(const FrameState&) = delete;
    FrameState(FrameState&&) = delete;
    FrameState& operator=(const FrameState&) = delete;
    FrameState& operator=(FrameState&&) = delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level,
               ParsingOptions parsing_options) const;
#endif  // FDUMP_DEFINE

    // nullptr if the chunk is not a superframe
    std::unique_ptr<struct Vp9SuperframeIndexParser::SuperframeIndexState>
        superframe_index;
    // the frames in the chunk (one if the chunk is not a superframe)
    std::vector<std::unique_ptr<struct FrameHeaderState>> frame_headers;

    // whether every frame in the chunk parsed
    bool IsParsed() const;
  };

  // Parse a chunk. Returns nullptr if the chunk is empty, or its superframe
  // index is not valid. A frame whose uncompressed header does not parse
  // is kept, with a null uncompressed_header.
  static std::unique_ptr<FrameState> ParseFrame(
      const uint8_t* data, size_t length,
      Vp9BitstreamParserState* bitstream_parser_state,
      ParsingOptions parsing_options) noexcept;
  // Parse a chunk (internal bitstream parser state, default options).
  static std::unique_ptr<FrameState> ParseFrame(const uint8_t* data,
                                                size_t length) noexcept;
};

}  // namespace vp9hdr

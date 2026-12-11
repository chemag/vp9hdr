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
#include "vp9_frame_parser.h"
#include "vp9_ivf_parser.h"

namespace vp9hdr {

// A class for parsing out a VP9 bitstream in an IVF file.
class Vp9BitstreamParser {
 public:
  // One IVF frame: a chunk of VP9 data (one frame, or a superframe).
  struct ChunkState {
    ChunkState() = default;
    ~ChunkState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    ChunkState(const ChunkState&) = delete;
    ChunkState(ChunkState&&) = delete;
    ChunkState& operator=(const ChunkState&) = delete;
    ChunkState& operator=(ChunkState&&) = delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level,
               ParsingOptions parsing_options) const;
#endif  // FDUMP_DEFINE

    // offset of the chunk in the file, and its length
    size_t offset = 0;
    size_t length = 0;
    std::unique_ptr<struct Vp9IvfParser::IvfFrameHeaderState> ivf_frame_header;
    // the frames in the chunk, with offsets from the start of the file.
    // nullptr if the chunk has an invalid superframe index.
    std::unique_ptr<struct Vp9FrameParser::FrameState> frame;
  };

  // The parsed state of the bitstream.
  struct BitstreamState {
    BitstreamState() = default;
    ~BitstreamState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    BitstreamState(const BitstreamState&) = delete;
    BitstreamState(BitstreamState&&) = delete;
    BitstreamState& operator=(const BitstreamState&) = delete;
    BitstreamState& operator=(BitstreamState&&) = delete;

#ifdef FDUMP_DEFINE
    // dump the IVF file header and each chunk, one per line in one-line
    // mode (indent_level -1)
    void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE

    // the number of frames (in all the chunks) that did not parse, plus
    // the chunks that did not split into frames
    size_t GetUnparsedFrameCount() const;

    struct ParsingOptions parsing_options_;
    std::unique_ptr<struct Vp9IvfParser::IvfFileHeaderState> ivf_file_header;
    std::vector<std::unique_ptr<struct ChunkState>> chunks;
    // true if the file ends in an incomplete IVF frame
    bool truncated = false;
  };

  // Parse an IVF file. Returns nullptr if the file header does not parse,
  // or the FourCC is not "VP90".
  static std::unique_ptr<BitstreamState> ParseBitstream(
      const uint8_t* data, size_t length,
      Vp9BitstreamParserState* bitstream_parser_state,
      ParsingOptions parsing_options) noexcept;
  // Parse an IVF file (internal bitstream parser state).
  static std::unique_ptr<BitstreamState> ParseBitstream(
      const uint8_t* data, size_t length,
      ParsingOptions parsing_options) noexcept;
};

}  // namespace vp9hdr

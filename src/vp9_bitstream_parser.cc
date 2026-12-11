/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "vp9_bitstream_parser.h"

#include <stdio.h>

#include <cinttypes>
#include <cstdint>
#include <memory>
#include <vector>

#include "vp9_common.h"

namespace vp9hdr {

size_t Vp9BitstreamParser::BitstreamState::GetUnparsedFrameCount() const {
  size_t unparsed = 0;
  for (const auto& chunk : chunks) {
    if (chunk->frame == nullptr) {
      unparsed += 1;
      continue;
    }
    for (const auto& frame_header : chunk->frame->frame_headers) {
      if (frame_header->uncompressed_header == nullptr) {
        unparsed += 1;
      }
    }
  }
  return unparsed;
}

std::unique_ptr<Vp9BitstreamParser::BitstreamState>
Vp9BitstreamParser::ParseBitstream(const uint8_t* data, size_t length,
                                   ParsingOptions parsing_options) noexcept {
  Vp9BitstreamParserState bitstream_parser_state;
  return ParseBitstream(data, length, &bitstream_parser_state, parsing_options);
}

std::unique_ptr<Vp9BitstreamParser::BitstreamState>
Vp9BitstreamParser::ParseBitstream(
    const uint8_t* data, size_t length,
    Vp9BitstreamParserState* bitstream_parser_state,
    ParsingOptions parsing_options) noexcept {
  // an empty state if the caller did not provide one
  Vp9BitstreamParserState local_bitstream_parser_state;
  if (bitstream_parser_state == nullptr) {
    bitstream_parser_state = &local_bitstream_parser_state;
  }

  // 1. split the IVF file in chunks
  auto ivf = Vp9IvfParser::ParseIvf(data, length);
  if (ivf == nullptr) {
    return nullptr;
  }
  if (ivf->file_header->fourcc != "VP90") {
#ifdef FPRINT_ERRORS
    fprintf(stderr, "invalid IVF file: not VP9 (FourCC is not \"VP90\")\n");
#endif  // FPRINT_ERRORS
    return nullptr;
  }

  auto bitstream = std::make_unique<BitstreamState>();
  bitstream->parsing_options_ = parsing_options;
  bitstream->ivf_file_header = std::move(ivf->file_header);
  bitstream->truncated = ivf->truncated;

  // 2. parse each chunk
  for (auto& ivf_frame : ivf->frames) {
    auto chunk = std::make_unique<ChunkState>();
    chunk->offset = ivf_frame->offset;
    chunk->length = ivf_frame->length;
    chunk->ivf_frame_header = std::move(ivf_frame->frame_header);
    chunk->frame =
        Vp9FrameParser::ParseFrame(data + chunk->offset, chunk->length,
                                   bitstream_parser_state, parsing_options);
    if (chunk->frame != nullptr) {
      // make the frame offsets relative to the start of the file
      for (auto& frame_header : chunk->frame->frame_headers) {
        frame_header->offset += chunk->offset;
      }
    }
    bitstream->chunks.push_back(std::move(chunk));
  }

  return bitstream;
}

#ifdef FDUMP_DEFINE
void Vp9BitstreamParser::ChunkState::fdump(
    FILE* outfp, int indent_level, ParsingOptions parsing_options) const {
  fprintf(outfp, "chunk {");
  indent_level = indent_level_incr(indent_level);

  if (parsing_options.add_offset) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "offset: 0x%08zx", offset);
  }

  if (parsing_options.add_length) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "length: %zu", length);
  }

  if (ivf_frame_header != nullptr) {
    fdump_indent_level(outfp, indent_level);
    ivf_frame_header->fdump(outfp, indent_level);
  }

  fdump_indent_level(outfp, indent_level);
  if (frame != nullptr) {
    frame->fdump(outfp, indent_level, parsing_options);
  } else {
    fprintf(outfp, "superframe_index { invalid }");
  }

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}

void Vp9BitstreamParser::BitstreamState::fdump(FILE* outfp,
                                               int indent_level) const {
  if (ivf_file_header != nullptr) {
    ivf_file_header->fdump(outfp, indent_level);
    fprintf(outfp, "\n");
  }
  for (const auto& chunk : chunks) {
    chunk->fdump(outfp, indent_level, parsing_options_);
    fprintf(outfp, "\n");
  }
}
#endif  // FDUMP_DEFINE

}  // namespace vp9hdr

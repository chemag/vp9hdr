/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "vp9_frame_parser.h"

#include <stdio.h>

#include <cinttypes>
#include <cstdint>
#include <memory>
#include <vector>

#include "vp9_common.h"

namespace vp9hdr {

bool Vp9FrameParser::FrameState::IsParsed() const {
  for (const auto& frame_header : frame_headers) {
    if (frame_header->uncompressed_header == nullptr) {
      return false;
    }
  }
  return !frame_headers.empty();
}

std::unique_ptr<Vp9FrameParser::FrameState> Vp9FrameParser::ParseFrame(
    const uint8_t* data, size_t length) noexcept {
  Vp9BitstreamParserState bitstream_parser_state;
  ParsingOptions parsing_options;
  return ParseFrame(data, length, &bitstream_parser_state, parsing_options);
}

std::unique_ptr<Vp9FrameParser::FrameState> Vp9FrameParser::ParseFrame(
    const uint8_t* data, size_t length,
    Vp9BitstreamParserState* bitstream_parser_state,
    ParsingOptions parsing_options) noexcept {
  (void)parsing_options;
  if (data == nullptr || length == 0) {
    return nullptr;
  }
  auto frame = std::make_unique<FrameState>();

  // Annex B.4: a superframe, or a single frame
  std::vector<size_t> frame_sizes;
  if (Vp9SuperframeIndexParser::HasSuperframeIndex(data, length)) {
    frame->superframe_index =
        Vp9SuperframeIndexParser::ParseSuperframeIndex(data, length);
    if (frame->superframe_index == nullptr) {
      return nullptr;
    }
    for (const uint32_t& frame_size : frame->superframe_index->frame_sizes) {
      frame_sizes.push_back(frame_size);
    }
  } else {
    frame_sizes.push_back(length);
  }

  // 6.1 frame(sz), for each frame in the chunk
  size_t offset = 0;
  for (const size_t& frame_size : frame_sizes) {
    auto frame_header = std::make_unique<FrameHeaderState>();
    frame_header->offset = offset;
    frame_header->length = frame_size;
    frame_header->uncompressed_header =
        Vp9UncompressedHeaderParser::ParseUncompressedHeader(
            data + offset, frame_size, bitstream_parser_state);
    if (frame_header->uncompressed_header != nullptr) {
      size_t uncompressed_header_size =
          frame_header->uncompressed_header->uncompressed_header_size;
      size_t header_size_in_bytes =
          frame_header->uncompressed_header->header_size_in_bytes;
      // the compressed header must fit in the frame
      if (header_size_in_bytes > frame_size - uncompressed_header_size) {
#ifdef FPRINT_ERRORS
        fprintf(stderr,
                "invalid frame: header_size_in_bytes (%zu) larger than the "
                "%zu bytes after the uncompressed header\n",
                header_size_in_bytes, frame_size - uncompressed_header_size);
#endif  // FPRINT_ERRORS
        frame_header->uncompressed_header = nullptr;
      } else {
        frame_header->compressed_header_offset = uncompressed_header_size;
        frame_header->compressed_header_size = header_size_in_bytes;
        if (frame_header->uncompressed_header->show_existing_frame == 0) {
          frame_header->tile_data_offset =
              uncompressed_header_size + header_size_in_bytes;
          frame_header->tile_data_size =
              frame_size - frame_header->tile_data_offset;
        }
      }
    }
    frame->frame_headers.push_back(std::move(frame_header));
    offset += frame_size;
  }

  return frame;
}

#ifdef FDUMP_DEFINE
void Vp9FrameParser::FrameHeaderState::fdump(
    FILE* outfp, int indent_level, ParsingOptions parsing_options) const {
  fprintf(outfp, "frame {");
  indent_level = indent_level_incr(indent_level);

  if (parsing_options.add_offset) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "offset: 0x%08zx", offset);
  }

  if (parsing_options.add_length) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "length: %zu", length);
  }

  if (uncompressed_header != nullptr) {
    fdump_indent_level(outfp, indent_level);
    uncompressed_header->fdump(outfp, indent_level);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "compressed_header { offset: %zu size: %zu }",
            compressed_header_offset, compressed_header_size);

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "tile_data { offset: %zu size: %zu }", tile_data_offset,
            tile_data_size);
  } else {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "uncompressed_header { invalid }");
  }

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}

void Vp9FrameParser::FrameState::fdump(FILE* outfp, int indent_level,
                                       ParsingOptions parsing_options) const {
  // the superframe index (if any) and the frames, as siblings
  bool first = true;
  if (superframe_index != nullptr) {
    superframe_index->fdump(outfp, indent_level);
    first = false;
  }
  for (const auto& frame_header : frame_headers) {
    if (!first) {
      fdump_indent_level(outfp, indent_level);
    }
    frame_header->fdump(outfp, indent_level, parsing_options);
    first = false;
  }
}
#endif  // FDUMP_DEFINE

}  // namespace vp9hdr

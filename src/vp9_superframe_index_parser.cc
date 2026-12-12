/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "vp9_superframe_index_parser.h"

#include <stdio.h>

#include <cinttypes>
#include <cstdint>
#include <memory>
#include <vector>

#include "vp9_common.h"

namespace vp9hdr {

namespace {
// B.4: the size of the superframe index described by a superframe header
// byte (SzIndex = 2 + NumFrames * SzBytes)
size_t GetIndexSize(uint8_t marker_byte) {
  // (marker_byte is promoted to int: take its bits as unsigned)
  const uint32_t marker = marker_byte;
  size_t sz_bytes = static_cast<size_t>((marker >> 3U) & 0x3U) + 1;
  size_t num_frames = static_cast<size_t>(marker & 0x7U) + 1;
  return 2 + num_frames * sz_bytes;
}
}  // namespace

bool Vp9SuperframeIndexParser::HasSuperframeIndex(const uint8_t* data,
                                                  size_t length) noexcept {
  if (data == nullptr || length == 0) {
    return false;
  }
  // 1. the final byte of the chunk has superframe_marker equal to 0b110
  uint8_t marker_byte = data[length - 1];
  if ((static_cast<uint32_t>(marker_byte) >> 5U) != kSuperframeMarker) {
    return false;
  }
  // 2. SzIndex = 2 + NumFrames * SzBytes
  size_t index_size = GetIndexSize(marker_byte);
  if (index_size > length) {
    return false;
  }
  // 3. the first byte of the superframe_index matches the final byte
  return data[length - index_size] == marker_byte;
}

std::unique_ptr<Vp9SuperframeIndexParser::SuperframeIndexState>
Vp9SuperframeIndexParser::ParseSuperframeIndex(const uint8_t* data,
                                               size_t length) noexcept {
  if (!HasSuperframeIndex(data, length)) {
    return nullptr;
  }
  size_t index_size = GetIndexSize(data[length - 1]);
  BitBuffer bit_buffer(data + (length - index_size), index_size);
  auto superframe_index = ParseSuperframeIndex(&bit_buffer);
  if (superframe_index == nullptr) {
    return nullptr;
  }

  // the frames come before the index, and must fit there
  size_t available = length - index_size;
  for (const uint32_t& frame_size : superframe_index->frame_sizes) {
    if (frame_size > available) {
#ifdef FPRINT_ERRORS
      fprintf(stderr,
              "invalid superframe_index: frame sizes add up to more than "
              "the %zu bytes before the index\n",
              length - index_size);
#endif  // FPRINT_ERRORS
      return nullptr;
    }
    available -= frame_size;
  }

  return superframe_index;
}

std::unique_ptr<Vp9SuperframeIndexParser::SuperframeIndexState>
Vp9SuperframeIndexParser::ParseSuperframeIndex(BitBuffer* bit_buffer) noexcept {
  // B.2.1 superframe_index()
  auto superframe_index = std::make_unique<SuperframeIndexState>();

  // superframe_header()
  // superframe_marker  f(3)
  if (!bit_buffer->ReadBits(3, superframe_index->superframe_marker)) {
    return nullptr;
  }
  if (superframe_index->superframe_marker != kSuperframeMarker) {
#ifdef FPRINT_ERRORS
    fprintf(stderr, "invalid superframe_marker: 0x%" PRIx32 "\n",
            superframe_index->superframe_marker);
#endif  // FPRINT_ERRORS
    return nullptr;
  }
  // bytes_per_framesize_minus_1  f(2)
  if (!bit_buffer->ReadBits(2, superframe_index->bytes_per_framesize_minus_1)) {
    return nullptr;
  }
  // frames_in_superframe_minus_1  f(3)
  if (!bit_buffer->ReadBits(3,
                            superframe_index->frames_in_superframe_minus_1)) {
    return nullptr;
  }
  // SzBytes = bytes_per_framesize_minus_1 + 1
  superframe_index->sz_bytes =
      superframe_index->bytes_per_framesize_minus_1 + 1;
  // NumFrames = frames_in_superframe_minus_1 + 1
  superframe_index->num_frames =
      superframe_index->frames_in_superframe_minus_1 + 1;
  superframe_index->index_size =
      2 + static_cast<size_t>(superframe_index->num_frames) *
              superframe_index->sz_bytes;

  for (uint32_t i = 0; i < superframe_index->num_frames; i++) {
    // frame_sizes[i]  f(SzBytes)
    // The spec writes the descriptor as f(SzBytes), but the frame sizes are
    // SzBytes bytes, in little-endian order (as libvpx writes them).
    uint32_t frame_size = 0;
    for (uint32_t j = 0; j < superframe_index->sz_bytes; j++) {
      uint8_t byte = 0;
      if (!bit_buffer->ReadUInt8(byte)) {
        return nullptr;
      }
      frame_size |= static_cast<uint32_t>(byte) << (8 * j);
    }
    superframe_index->frame_sizes.push_back(frame_size);
  }

  // superframe_header()
  // superframe_marker  f(3)
  if (!bit_buffer->ReadBits(3, superframe_index->last_superframe_marker)) {
    return nullptr;
  }
  // bytes_per_framesize_minus_1  f(2)
  if (!bit_buffer->ReadBits(
          2, superframe_index->last_bytes_per_framesize_minus_1)) {
    return nullptr;
  }
  // frames_in_superframe_minus_1  f(3)
  if (!bit_buffer->ReadBits(
          3, superframe_index->last_frames_in_superframe_minus_1)) {
    return nullptr;
  }
  // B.4: both copies of the superframe header must match
  if (superframe_index->last_superframe_marker !=
          superframe_index->superframe_marker ||
      superframe_index->last_bytes_per_framesize_minus_1 !=
          superframe_index->bytes_per_framesize_minus_1 ||
      superframe_index->last_frames_in_superframe_minus_1 !=
          superframe_index->frames_in_superframe_minus_1) {
#ifdef FPRINT_ERRORS
    fprintf(stderr,
            "invalid superframe_index: the two superframe headers differ\n");
#endif  // FPRINT_ERRORS
    return nullptr;
  }

  return superframe_index;
}

std::vector<size_t> Vp9SuperframeIndexParser::GetFrameSizes(
    const uint8_t* data, size_t length) noexcept {
  std::vector<size_t> frame_sizes;
  if (!HasSuperframeIndex(data, length)) {
    // B.4: "the whole chunk is passed to the decoding process"
    frame_sizes.push_back(length);
    return frame_sizes;
  }
  auto superframe_index = ParseSuperframeIndex(data, length);
  if (superframe_index == nullptr) {
    return frame_sizes;
  }
  for (const uint32_t& frame_size : superframe_index->frame_sizes) {
    frame_sizes.push_back(frame_size);
  }
  return frame_sizes;
}

#ifdef FDUMP_DEFINE
void Vp9SuperframeIndexParser::SuperframeIndexState::fdump(
    FILE* outfp, int indent_level) const {
  fprintf(outfp, "superframe_index {");
  indent_level = indent_level_incr(indent_level);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "superframe_marker: %" PRIu32, superframe_marker);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "bytes_per_framesize_minus_1: %" PRIu32,
          bytes_per_framesize_minus_1);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "frames_in_superframe_minus_1: %" PRIu32,
          frames_in_superframe_minus_1);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "frame_sizes {");
  for (const uint32_t& v : frame_sizes) {
    fprintf(outfp, " %" PRIu32, v);
  }
  fprintf(outfp, " }");

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}
#endif  // FDUMP_DEFINE

}  // namespace vp9hdr

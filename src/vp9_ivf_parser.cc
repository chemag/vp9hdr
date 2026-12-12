/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "vp9_ivf_parser.h"

#include <stdio.h>

#include <cinttypes>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "vp9_common.h"

namespace vp9hdr {

namespace {
// little-endian readers on top of the (big-endian) bit buffer
bool ReadLe(BitBuffer* bit_buffer, size_t num_bytes, uint64_t& value) {
  value = 0;
  for (size_t i = 0; i < num_bytes; i++) {
    uint8_t byte = 0;
    if (!bit_buffer->ReadUInt8(byte)) {
      return false;
    }
    value |= static_cast<uint64_t>(byte) << (8 * i);
  }
  return true;
}

bool ReadLe32(BitBuffer* bit_buffer, uint32_t& value) {
  uint64_t value_tmp = 0;
  if (!ReadLe(bit_buffer, 4, value_tmp)) {
    return false;
  }
  value = static_cast<uint32_t>(value_tmp);
  return true;
}

bool ReadLe16(BitBuffer* bit_buffer, uint32_t& value) {
  uint64_t value_tmp = 0;
  if (!ReadLe(bit_buffer, 2, value_tmp)) {
    return false;
  }
  value = static_cast<uint32_t>(value_tmp);
  return true;
}

bool ReadFourcc(BitBuffer* bit_buffer, std::string& value) {
  value.clear();
  for (size_t i = 0; i < 4; i++) {
    uint8_t byte = 0;
    if (!bit_buffer->ReadUInt8(byte)) {
      return false;
    }
    value.push_back(static_cast<char>(byte));
  }
  return true;
}

#ifdef FDUMP_DEFINE
// print a FourCC, escaping the non-printable bytes
void fdump_fourcc(FILE* outfp, const std::string& fourcc) {
  for (const char& c : fourcc) {
    if (c >= 0x20 && c < 0x7f) {
      fprintf(outfp, "%c", c);
    } else {
      fprintf(outfp, "\\x%02x", static_cast<unsigned int>(c) & 0xffU);
    }
  }
}
#endif  // FDUMP_DEFINE
}  // namespace

std::unique_ptr<Vp9IvfParser::IvfFileHeaderState>
Vp9IvfParser::ParseIvfFileHeader(const uint8_t* data, size_t length) noexcept {
  BitBuffer bit_buffer(data, length);
  return ParseIvfFileHeader(&bit_buffer);
}

std::unique_ptr<Vp9IvfParser::IvfFileHeaderState>
Vp9IvfParser::ParseIvfFileHeader(BitBuffer* bit_buffer) noexcept {
  auto file_header = std::make_unique<IvfFileHeaderState>();

  // signature  4 bytes ("DKIF")
  if (!ReadFourcc(bit_buffer, file_header->signature)) {
    return nullptr;
  }
  if (file_header->signature != "DKIF") {
#ifdef FPRINT_ERRORS
    fprintf(stderr, "invalid IVF file: bad signature\n");
#endif  // FPRINT_ERRORS
    return nullptr;
  }
  // version  le16
  if (!ReadLe16(bit_buffer, file_header->version)) {
    return nullptr;
  }
  // header_size  le16
  if (!ReadLe16(bit_buffer, file_header->header_size)) {
    return nullptr;
  }
  if (file_header->header_size < kIvfFileHeaderSize) {
#ifdef FPRINT_ERRORS
    fprintf(stderr, "invalid IVF file: header size %" PRIu32 " < %zu\n",
            file_header->header_size, kIvfFileHeaderSize);
#endif  // FPRINT_ERRORS
    return nullptr;
  }
  // fourcc  4 bytes
  if (!ReadFourcc(bit_buffer, file_header->fourcc)) {
    return nullptr;
  }
  // width  le16
  if (!ReadLe16(bit_buffer, file_header->width)) {
    return nullptr;
  }
  // height  le16
  if (!ReadLe16(bit_buffer, file_header->height)) {
    return nullptr;
  }
  // timebase_denominator  le32
  if (!ReadLe32(bit_buffer, file_header->timebase_denominator)) {
    return nullptr;
  }
  // timebase_numerator  le32
  if (!ReadLe32(bit_buffer, file_header->timebase_numerator)) {
    return nullptr;
  }
  // number_of_frames  le32
  if (!ReadLe32(bit_buffer, file_header->number_of_frames)) {
    return nullptr;
  }
  // unused  le32
  if (!ReadLe32(bit_buffer, file_header->unused)) {
    return nullptr;
  }
  // skip any header bytes past the 32 we know
  if (!bit_buffer->ConsumeBytes(file_header->header_size -
                                kIvfFileHeaderSize)) {
    return nullptr;
  }

  return file_header;
}

std::unique_ptr<Vp9IvfParser::IvfFrameHeaderState>
Vp9IvfParser::ParseIvfFrameHeader(const uint8_t* data, size_t length) noexcept {
  BitBuffer bit_buffer(data, length);
  return ParseIvfFrameHeader(&bit_buffer);
}

std::unique_ptr<Vp9IvfParser::IvfFrameHeaderState>
Vp9IvfParser::ParseIvfFrameHeader(BitBuffer* bit_buffer) noexcept {
  auto frame_header = std::make_unique<IvfFrameHeaderState>();

  // frame_size  le32
  if (!ReadLe32(bit_buffer, frame_header->frame_size)) {
    return nullptr;
  }
  // timestamp  le64
  if (!ReadLe(bit_buffer, 8, frame_header->timestamp)) {
    return nullptr;
  }

  return frame_header;
}

std::unique_ptr<Vp9IvfParser::IvfState> Vp9IvfParser::ParseIvf(
    const uint8_t* data, size_t length) noexcept {
  auto ivf = std::make_unique<IvfState>();
  if (data == nullptr) {
    return nullptr;
  }

  // file header
  ivf->file_header = ParseIvfFileHeader(data, length);
  if (ivf->file_header == nullptr) {
    return nullptr;
  }

  // frames
  size_t offset = ivf->file_header->header_size;
  while (offset < length) {
    if (length - offset < kIvfFrameHeaderSize) {
      ivf->truncated = true;
      break;
    }
    auto frame = std::make_unique<IvfFrameState>();
    frame->frame_header =
        ParseIvfFrameHeader(data + offset, kIvfFrameHeaderSize);
    if (frame->frame_header == nullptr) {
      ivf->truncated = true;
      break;
    }
    offset += kIvfFrameHeaderSize;
    if (frame->frame_header->frame_size > length - offset) {
      ivf->truncated = true;
      break;
    }
    frame->offset = offset;
    frame->length = frame->frame_header->frame_size;
    offset += frame->length;
    ivf->frames.push_back(std::move(frame));
  }

#ifdef FPRINT_ERRORS
  if (ivf->truncated) {
    fprintf(stderr, "warning: truncated IVF file: last frame at 0x%08zx\n",
            offset);
  }
#endif  // FPRINT_ERRORS

  return ivf;
}

#ifdef FDUMP_DEFINE
void Vp9IvfParser::IvfFileHeaderState::fdump(FILE* outfp,
                                             int indent_level) const {
  fprintf(outfp, "ivf_file_header {");
  indent_level = indent_level_incr(indent_level);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "signature: ");
  fdump_fourcc(outfp, signature);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "version: %" PRIu32, version);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "header_size: %" PRIu32, header_size);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "fourcc: ");
  fdump_fourcc(outfp, fourcc);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "width: %" PRIu32, width);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "height: %" PRIu32, height);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "timebase_denominator: %" PRIu32, timebase_denominator);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "timebase_numerator: %" PRIu32, timebase_numerator);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "number_of_frames: %" PRIu32, number_of_frames);

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}

void Vp9IvfParser::IvfFrameHeaderState::fdump(FILE* outfp,
                                              int indent_level) const {
  fprintf(outfp, "ivf_frame_header {");
  indent_level = indent_level_incr(indent_level);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "frame_size: %" PRIu32, frame_size);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "timestamp: %" PRIu64, timestamp);

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}
#endif  // FDUMP_DEFINE

}  // namespace vp9hdr

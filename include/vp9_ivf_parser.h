/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 * SPDX-License-Identifier: BSD-3-Clause
 */

#pragma once

#include <stdio.h>

#include <memory>
#include <string>
#include <vector>

#include "rtc_common.h"

namespace vp9hdr {

// A class for parsing out an IVF file: the simple container that libvpx
// (vpxenc/vpxdec) and ffmpeg (-f ivf) use for VP8, VP9, and AV1. All the
// fields are little-endian.
//
// File header (32 bytes):
//   bytes 0-3    signature: "DKIF"
//   bytes 4-5    version (0)
//   bytes 6-7    length of the header, in bytes (32)
//   bytes 8-11   codec FourCC (e.g. "VP90")
//   bytes 12-13  width, in pixels
//   bytes 14-15  height, in pixels
//   bytes 16-19  time base denominator (frame rate)
//   bytes 20-23  time base numerator (time scale)
//   bytes 24-27  number of frames
//   bytes 28-31  unused
// Frame header (12 bytes), followed by the frame:
//   bytes 0-3    frame size, in bytes (not including the frame header)
//   bytes 4-11   timestamp (presentation time, in time base units)
class Vp9IvfParser {
 public:
  const static size_t kIvfFileHeaderSize = 32;
  const static size_t kIvfFrameHeaderSize = 12;

  // The parsed state of the IVF file header.
  struct IvfFileHeaderState {
    IvfFileHeaderState() = default;
    ~IvfFileHeaderState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    IvfFileHeaderState(const IvfFileHeaderState&) = delete;
    IvfFileHeaderState(IvfFileHeaderState&&) = delete;
    IvfFileHeaderState& operator=(const IvfFileHeaderState&) = delete;
    IvfFileHeaderState& operator=(IvfFileHeaderState&&) = delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE

    // contents
    std::string signature;
    uint32_t version = 0;
    uint32_t header_size = 0;
    std::string fourcc;
    uint32_t width = 0;
    uint32_t height = 0;
    uint32_t timebase_denominator = 0;
    uint32_t timebase_numerator = 0;
    uint32_t number_of_frames = 0;
    uint32_t unused = 0;
  };

  // The parsed state of an IVF frame header.
  struct IvfFrameHeaderState {
    IvfFrameHeaderState() = default;
    ~IvfFrameHeaderState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    IvfFrameHeaderState(const IvfFrameHeaderState&) = delete;
    IvfFrameHeaderState(IvfFrameHeaderState&&) = delete;
    IvfFrameHeaderState& operator=(const IvfFrameHeaderState&) = delete;
    IvfFrameHeaderState& operator=(IvfFrameHeaderState&&) = delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE

    // contents
    uint32_t frame_size = 0;
    uint64_t timestamp = 0;
  };

  // One IVF frame: its header, and where its data is in the file.
  struct IvfFrameState {
    IvfFrameState() = default;
    ~IvfFrameState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    IvfFrameState(const IvfFrameState&) = delete;
    IvfFrameState(IvfFrameState&&) = delete;
    IvfFrameState& operator=(const IvfFrameState&) = delete;
    IvfFrameState& operator=(IvfFrameState&&) = delete;

    std::unique_ptr<struct IvfFrameHeaderState> frame_header;
    // offset of the frame data (after the frame header) in the file, and
    // its length (frame_size)
    size_t offset = 0;
    size_t length = 0;
  };

  // The parsed state of the IVF file.
  struct IvfState {
    IvfState() = default;
    ~IvfState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    IvfState(const IvfState&) = delete;
    IvfState(IvfState&&) = delete;
    IvfState& operator=(const IvfState&) = delete;
    IvfState& operator=(IvfState&&) = delete;

    std::unique_ptr<struct IvfFileHeaderState> file_header;
    std::vector<std::unique_ptr<struct IvfFrameState>> frames;
    // true if the file ends in an incomplete frame header or frame (which
    // is not in frames)
    bool truncated = false;
  };

  // Parse the IVF file header from the supplied buffer.
  static std::unique_ptr<IvfFileHeaderState> ParseIvfFileHeader(
      const uint8_t* data, size_t length) noexcept;
  static std::unique_ptr<IvfFileHeaderState> ParseIvfFileHeader(
      BitBuffer* bit_buffer) noexcept;

  // Parse an IVF frame header from the supplied buffer.
  static std::unique_ptr<IvfFrameHeaderState> ParseIvfFrameHeader(
      const uint8_t* data, size_t length) noexcept;
  static std::unique_ptr<IvfFrameHeaderState> ParseIvfFrameHeader(
      BitBuffer* bit_buffer) noexcept;

  // Parse a whole IVF file. Returns nullptr if the file header does not
  // parse. The number_of_frames field is not trusted (writers often leave
  // it 0, or wrong): the frames are read until the end of the file.
  static std::unique_ptr<IvfState> ParseIvf(const uint8_t* data,
                                            size_t length) noexcept;
};

}  // namespace vp9hdr

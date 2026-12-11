/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 * SPDX-License-Identifier: BSD-3-Clause
 */

#pragma once

#include <stdio.h>

#include <memory>
#include <vector>

#include "rtc_common.h"

namespace vp9hdr {

// A class for parsing out a VP9 superframe index (`superframe_index()`, as
// defined in Annex B.2 of the VP9 Bitstream & Decoding Process
// Specification v0.6) from the end of a chunk of VP9 data.
class Vp9SuperframeIndexParser {
 public:
  // B.3: superframe_marker is equal to 0b110
  const static uint32_t kSuperframeMarker = 0x6;

  // The parsed state of the superframe_index().
  struct SuperframeIndexState {
    SuperframeIndexState() = default;
    ~SuperframeIndexState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    SuperframeIndexState(const SuperframeIndexState&) = delete;
    SuperframeIndexState(SuperframeIndexState&&) = delete;
    SuperframeIndexState& operator=(const SuperframeIndexState&) = delete;
    SuperframeIndexState& operator=(SuperframeIndexState&&) = delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE

    // contents
    // superframe_header() (B.2.2), first copy
    uint32_t superframe_marker = 0;
    uint32_t bytes_per_framesize_minus_1 = 0;
    uint32_t frames_in_superframe_minus_1 = 0;
    // frame_sizes[i]  (SzBytes bytes each, little-endian)
    std::vector<uint32_t> frame_sizes;
    // superframe_header() (B.2.2), second copy
    uint32_t last_superframe_marker = 0;
    uint32_t last_bytes_per_framesize_minus_1 = 0;
    uint32_t last_frames_in_superframe_minus_1 = 0;

    // derived values
    // SzBytes
    uint32_t sz_bytes = 0;
    // NumFrames
    uint32_t num_frames = 0;
    // SzIndex: the size of the superframe_index(), in bytes
    size_t index_size = 0;
  };

  // B.4: Check whether a chunk ends in a superframe index, i.e. whether its
  // final byte is a superframe header, and the first byte of the index that
  // it describes matches it.
  static bool HasSuperframeIndex(const uint8_t* data, size_t length) noexcept;

  // Parse the superframe_index() state at the end of the supplied chunk.
  // Returns nullptr if the chunk does not end in a superframe index, or if
  // the frame sizes do not fit in the chunk.
  static std::unique_ptr<SuperframeIndexState> ParseSuperframeIndex(
      const uint8_t* data, size_t length) noexcept;
  // Parse the superframe_index() state at the current position of the bit
  // buffer, which must be byte aligned at the start of the index.
  static std::unique_ptr<SuperframeIndexState> ParseSuperframeIndex(
      BitBuffer* bit_buffer) noexcept;

  // Get the sizes of the frames in a chunk: the superframe index frame
  // sizes if the chunk is a superframe, or the whole chunk as one frame
  // otherwise. Returns an empty vector if the chunk ends in a superframe
  // index that is not valid.
  static std::vector<size_t> GetFrameSizes(const uint8_t* data,
                                           size_t length) noexcept;
};

}  // namespace vp9hdr

/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 * SPDX-License-Identifier: BSD-3-Clause
 */

#pragma once

#include <stdio.h>

#include <memory>

#include "rtc_common.h"
#include "vp9_common.h"

namespace vp9hdr {

// A class for parsing out a VP9 loop filter params (`loop_filter_params()`,
// as defined in Section 6.2.8 of the VP9 Bitstream & Decoding Process
// Specification v0.6) from a VP9 uncompressed header.
class Vp9LoopFilterParamsParser {
 public:
  // The parsed state of the loop_filter_params().
  struct LoopFilterParamsState {
    LoopFilterParamsState() = default;
    ~LoopFilterParamsState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    LoopFilterParamsState(const LoopFilterParamsState&) = delete;
    LoopFilterParamsState(LoopFilterParamsState&&) = delete;
    LoopFilterParamsState& operator=(const LoopFilterParamsState&) = delete;
    LoopFilterParamsState& operator=(LoopFilterParamsState&&) = delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE

    // contents
    uint32_t loop_filter_level = 0;
    uint32_t loop_filter_sharpness = 0;
    uint32_t loop_filter_delta_enabled = 0;
    uint32_t loop_filter_delta_update = 0;
    // Note that a delta that is not updated keeps its previous value
    // (7.2.8), which is not tracked here: loop_filter_ref_deltas[i] and
    // loop_filter_mode_deltas[i] only hold the coded values, and are 0
    // where update_ref_delta[i] or update_mode_delta[i] is 0.
    uint32_t update_ref_delta[kLoopFilterRefDeltas] = {0, 0, 0, 0};
    int32_t loop_filter_ref_deltas[kLoopFilterRefDeltas] = {0, 0, 0, 0};
    uint32_t update_mode_delta[kLoopFilterModeDeltas] = {0, 0};
    int32_t loop_filter_mode_deltas[kLoopFilterModeDeltas] = {0, 0};
  };

  // Parse loop_filter_params() state from the supplied buffer.
  static std::unique_ptr<LoopFilterParamsState> ParseLoopFilterParams(
      const uint8_t* data, size_t length) noexcept;
  static std::unique_ptr<LoopFilterParamsState> ParseLoopFilterParams(
      BitBuffer* bit_buffer) noexcept;
};

}  // namespace vp9hdr

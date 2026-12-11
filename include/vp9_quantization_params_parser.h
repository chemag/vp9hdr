/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 * SPDX-License-Identifier: BSD-3-Clause
 */

#pragma once

#include <stdio.h>

#include <memory>

#include "rtc_common.h"

namespace vp9hdr {

// A class for parsing out a VP9 quantization params
// (`quantization_params()`, as defined in Section 6.2.9 of the VP9
// Bitstream & Decoding Process Specification v0.6, including the
// `read_delta_q()` calls of Section 6.2.10) from a VP9 uncompressed header.
class Vp9QuantizationParamsParser {
 public:
  // The parsed state of the quantization_params().
  struct QuantizationParamsState {
    QuantizationParamsState() = default;
    ~QuantizationParamsState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    QuantizationParamsState(const QuantizationParamsState&) = delete;
    QuantizationParamsState(QuantizationParamsState&&) = delete;
    QuantizationParamsState& operator=(const QuantizationParamsState&) = delete;
    QuantizationParamsState& operator=(QuantizationParamsState&&) = delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE

    // contents
    uint32_t base_q_idx = 0;
    // read_delta_q() for delta_q_y_dc: delta_coded and delta_q
    uint32_t delta_coded_y_dc = 0;
    int32_t delta_q_y_dc = 0;
    // read_delta_q() for delta_q_uv_dc
    uint32_t delta_coded_uv_dc = 0;
    int32_t delta_q_uv_dc = 0;
    // read_delta_q() for delta_q_uv_ac
    uint32_t delta_coded_uv_ac = 0;
    int32_t delta_q_uv_ac = 0;

    // derived values
    // Lossless
    bool lossless = false;
  };

  // Parse quantization_params() state from the supplied buffer.
  static std::unique_ptr<QuantizationParamsState> ParseQuantizationParams(
      const uint8_t* data, size_t length) noexcept;
  static std::unique_ptr<QuantizationParamsState> ParseQuantizationParams(
      BitBuffer* bit_buffer) noexcept;

 private:
  // 6.2.10 read_delta_q()
  static bool ReadDeltaQ(BitBuffer* bit_buffer, uint32_t& delta_coded,
                         int32_t& delta_q) noexcept;
};

}  // namespace vp9hdr

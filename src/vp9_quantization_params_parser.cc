/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "vp9_quantization_params_parser.h"

#include <stdio.h>

#include <cinttypes>
#include <cstdint>
#include <memory>

#include "vp9_common.h"

namespace vp9hdr {

// Parse quantization_params() state from the supplied buffer.
std::unique_ptr<Vp9QuantizationParamsParser::QuantizationParamsState>
Vp9QuantizationParamsParser::ParseQuantizationParams(const uint8_t* data,
                                                     size_t length) noexcept {
  BitBuffer bit_buffer(data, length);
  return ParseQuantizationParams(&bit_buffer);
}

bool Vp9QuantizationParamsParser::ReadDeltaQ(BitBuffer* bit_buffer,
                                             uint32_t& delta_coded,
                                             int32_t& delta_q) noexcept {
  // 6.2.10 read_delta_q()
  // delta_coded  f(1)
  if (!bit_buffer->ReadBits(1, delta_coded)) {
    return false;
  }
  if (delta_coded == 1) {
    // delta_q  s(4)
    if (!read_signed_integer(bit_buffer, 4, delta_q)) {
      return false;
    }
  } else {
    delta_q = 0;
  }
  return true;
}

std::unique_ptr<Vp9QuantizationParamsParser::QuantizationParamsState>
Vp9QuantizationParamsParser::ParseQuantizationParams(
    BitBuffer* bit_buffer) noexcept {
  // 6.2.9 quantization_params()
  auto quantization_params = std::make_unique<QuantizationParamsState>();

  // base_q_idx  f(8)
  if (!bit_buffer->ReadBits(8, quantization_params->base_q_idx)) {
    return nullptr;
  }

  // delta_q_y_dc = read_delta_q()
  if (!ReadDeltaQ(bit_buffer, quantization_params->delta_coded_y_dc,
                  quantization_params->delta_q_y_dc)) {
    return nullptr;
  }

  // delta_q_uv_dc = read_delta_q()
  if (!ReadDeltaQ(bit_buffer, quantization_params->delta_coded_uv_dc,
                  quantization_params->delta_q_uv_dc)) {
    return nullptr;
  }

  // delta_q_uv_ac = read_delta_q()
  if (!ReadDeltaQ(bit_buffer, quantization_params->delta_coded_uv_ac,
                  quantization_params->delta_q_uv_ac)) {
    return nullptr;
  }

  // Lossless = base_q_idx == 0 && delta_q_y_dc == 0 && delta_q_uv_dc == 0 &&
  //     delta_q_uv_ac == 0
  quantization_params->lossless = quantization_params->base_q_idx == 0 &&
                                  quantization_params->delta_q_y_dc == 0 &&
                                  quantization_params->delta_q_uv_dc == 0 &&
                                  quantization_params->delta_q_uv_ac == 0;

  return quantization_params;
}

#ifdef FDUMP_DEFINE
void Vp9QuantizationParamsParser::QuantizationParamsState::fdump(
    FILE* outfp, int indent_level) const {
  fprintf(outfp, "quantization_params {");
  indent_level = indent_level_incr(indent_level);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "base_q_idx: %" PRIu32, base_q_idx);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "delta_coded_y_dc: %" PRIu32, delta_coded_y_dc);
  if (delta_coded_y_dc == 1) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "delta_q_y_dc: %" PRIi32, delta_q_y_dc);
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "delta_coded_uv_dc: %" PRIu32, delta_coded_uv_dc);
  if (delta_coded_uv_dc == 1) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "delta_q_uv_dc: %" PRIi32, delta_q_uv_dc);
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "delta_coded_uv_ac: %" PRIu32, delta_coded_uv_ac);
  if (delta_coded_uv_ac == 1) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "delta_q_uv_ac: %" PRIi32, delta_q_uv_ac);
  }

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "lossless: %i", lossless ? 1 : 0);

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}
#endif  // FDUMP_DEFINE

}  // namespace vp9hdr

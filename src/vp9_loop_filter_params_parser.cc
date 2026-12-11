/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "vp9_loop_filter_params_parser.h"

#include <stdio.h>

#include <cinttypes>
#include <cstdint>
#include <memory>

#include "vp9_common.h"

namespace vp9hdr {

// Parse loop_filter_params() state from the supplied buffer.
std::unique_ptr<Vp9LoopFilterParamsParser::LoopFilterParamsState>
Vp9LoopFilterParamsParser::ParseLoopFilterParams(const uint8_t* data,
                                                 size_t length) noexcept {
  BitBuffer bit_buffer(data, length);
  return ParseLoopFilterParams(&bit_buffer);
}

std::unique_ptr<Vp9LoopFilterParamsParser::LoopFilterParamsState>
Vp9LoopFilterParamsParser::ParseLoopFilterParams(
    BitBuffer* bit_buffer) noexcept {
  // 6.2.8 loop_filter_params()
  auto loop_filter_params = std::make_unique<LoopFilterParamsState>();

  // loop_filter_level  f(6)
  if (!bit_buffer->ReadBits(6, loop_filter_params->loop_filter_level)) {
    return nullptr;
  }

  // loop_filter_sharpness  f(3)
  if (!bit_buffer->ReadBits(3, loop_filter_params->loop_filter_sharpness)) {
    return nullptr;
  }

  // loop_filter_delta_enabled  f(1)
  if (!bit_buffer->ReadBits(1, loop_filter_params->loop_filter_delta_enabled)) {
    return nullptr;
  }

  if (loop_filter_params->loop_filter_delta_enabled == 1) {
    // loop_filter_delta_update  f(1)
    if (!bit_buffer->ReadBits(1,
                              loop_filter_params->loop_filter_delta_update)) {
      return nullptr;
    }

    if (loop_filter_params->loop_filter_delta_update == 1) {
      for (uint32_t i = 0; i < kLoopFilterRefDeltas; i++) {
        // update_ref_delta  f(1)
        if (!bit_buffer->ReadBits(1, loop_filter_params->update_ref_delta[i])) {
          return nullptr;
        }
        if (loop_filter_params->update_ref_delta[i] == 1) {
          // loop_filter_ref_deltas[i]  s(6)
          if (!read_signed_integer(
                  bit_buffer, 6,
                  loop_filter_params->loop_filter_ref_deltas[i])) {
            return nullptr;
          }
        }
      }

      for (uint32_t i = 0; i < kLoopFilterModeDeltas; i++) {
        // update_mode_delta  f(1)
        if (!bit_buffer->ReadBits(1,
                                  loop_filter_params->update_mode_delta[i])) {
          return nullptr;
        }
        if (loop_filter_params->update_mode_delta[i] == 1) {
          // loop_filter_mode_deltas[i]  s(6)
          if (!read_signed_integer(
                  bit_buffer, 6,
                  loop_filter_params->loop_filter_mode_deltas[i])) {
            return nullptr;
          }
        }
      }
    }
  }

  return loop_filter_params;
}

#ifdef FDUMP_DEFINE
void Vp9LoopFilterParamsParser::LoopFilterParamsState::fdump(
    FILE* outfp, int indent_level) const {
  fprintf(outfp, "loop_filter_params {");
  indent_level = indent_level_incr(indent_level);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "loop_filter_level: %" PRIu32, loop_filter_level);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "loop_filter_sharpness: %" PRIu32, loop_filter_sharpness);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "loop_filter_delta_enabled: %" PRIu32,
          loop_filter_delta_enabled);

  if (loop_filter_delta_enabled == 1) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "loop_filter_delta_update: %" PRIu32,
            loop_filter_delta_update);

    if (loop_filter_delta_update == 1) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "update_ref_delta {");
      for (const uint32_t& v : update_ref_delta) {
        fprintf(outfp, " %" PRIu32, v);
      }
      fprintf(outfp, " }");

      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "loop_filter_ref_deltas {");
      for (const int32_t& v : loop_filter_ref_deltas) {
        fprintf(outfp, " %" PRIi32, v);
      }
      fprintf(outfp, " }");

      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "update_mode_delta {");
      for (const uint32_t& v : update_mode_delta) {
        fprintf(outfp, " %" PRIu32, v);
      }
      fprintf(outfp, " }");

      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "loop_filter_mode_deltas {");
      for (const int32_t& v : loop_filter_mode_deltas) {
        fprintf(outfp, " %" PRIi32, v);
      }
      fprintf(outfp, " }");
    }
  }

  indent_level = indent_level_decr(indent_level);
  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "}");
}
#endif  // FDUMP_DEFINE

}  // namespace vp9hdr

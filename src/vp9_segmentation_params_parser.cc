/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "vp9_segmentation_params_parser.h"

#include <stdio.h>

#include <cinttypes>
#include <cstdint>
#include <memory>

#include "vp9_common.h"

namespace vp9hdr {

namespace {
// 6.2.11: segmentation_feature_bits[SEG_LVL_MAX] = { 8, 6, 2, 0 }
const uint32_t kSegmentationFeatureBits[kSegLvlMax] = {8, 6, 2, 0};
// 6.2.11: segmentation_feature_signed[SEG_LVL_MAX] = { 1, 1, 0, 0 }
const uint32_t kSegmentationFeatureSigned[kSegLvlMax] = {1, 1, 0, 0};
}  // namespace

// Parse segmentation_params() state from the supplied buffer.
std::unique_ptr<Vp9SegmentationParamsParser::SegmentationParamsState>
Vp9SegmentationParamsParser::ParseSegmentationParams(const uint8_t* data,
                                                     size_t length) noexcept {
  BitBuffer bit_buffer(data, length);
  return ParseSegmentationParams(&bit_buffer);
}

bool Vp9SegmentationParamsParser::ReadProb(BitBuffer* bit_buffer,
                                           uint32_t& prob_coded,
                                           uint32_t& prob) noexcept {
  // 6.2.12 read_prob()
  // prob_coded  f(1)
  if (!bit_buffer->ReadBits(1, prob_coded)) {
    return false;
  }
  if (prob_coded == 1) {
    // prob  f(8)
    if (!bit_buffer->ReadBits(8, prob)) {
      return false;
    }
  } else {
    prob = 255;
  }
  return true;
}

std::unique_ptr<Vp9SegmentationParamsParser::SegmentationParamsState>
Vp9SegmentationParamsParser::ParseSegmentationParams(
    BitBuffer* bit_buffer) noexcept {
  // 6.2.11 segmentation_params()
  auto segmentation_params = std::make_unique<SegmentationParamsState>();

  // segmentation_enabled  f(1)
  if (!bit_buffer->ReadBits(1, segmentation_params->segmentation_enabled)) {
    return nullptr;
  }
  if (segmentation_params->segmentation_enabled == 0) {
    return segmentation_params;
  }

  // segmentation_update_map  f(1)
  if (!bit_buffer->ReadBits(1, segmentation_params->segmentation_update_map)) {
    return nullptr;
  }
  if (segmentation_params->segmentation_update_map == 1) {
    for (uint32_t i = 0; i < kSegmentationTreeProbs; i++) {
      // segmentation_tree_probs[i] = read_prob()
      if (!ReadProb(bit_buffer,
                    segmentation_params->segmentation_tree_probs_coded[i],
                    segmentation_params->segmentation_tree_probs[i])) {
        return nullptr;
      }
    }

    // segmentation_temporal_update  f(1)
    if (!bit_buffer->ReadBits(
            1, segmentation_params->segmentation_temporal_update)) {
      return nullptr;
    }
    for (uint32_t i = 0; i < kSegmentationPredProbs; i++) {
      // segmentation_pred_prob[i] = segmentation_temporal_update ?
      //     read_prob() : 255
      if (segmentation_params->segmentation_temporal_update == 1) {
        if (!ReadProb(bit_buffer,
                      segmentation_params->segmentation_pred_prob_coded[i],
                      segmentation_params->segmentation_pred_prob[i])) {
          return nullptr;
        }
      } else {
        segmentation_params->segmentation_pred_prob[i] = 255;
      }
    }
  }

  // segmentation_update_data  f(1)
  if (!bit_buffer->ReadBits(1, segmentation_params->segmentation_update_data)) {
    return nullptr;
  }
  if (segmentation_params->segmentation_update_data == 1) {
    // segmentation_abs_or_delta_update  f(1)
    if (!bit_buffer->ReadBits(
            1, segmentation_params->segmentation_abs_or_delta_update)) {
      return nullptr;
    }
    for (uint32_t i = 0; i < kMaxSegments; i++) {
      for (uint32_t j = 0; j < kSegLvlMax; j++) {
        // feature_enabled  f(1)
        if (!bit_buffer->ReadBits(1,
                                  segmentation_params->feature_enabled[i][j])) {
          return nullptr;
        }
        if (segmentation_params->feature_enabled[i][j] == 1) {
          // feature_value  f(bits_to_read)
          uint32_t bits_to_read = kSegmentationFeatureBits[j];
          if (bits_to_read > 0 &&
              !bit_buffer->ReadBits(bits_to_read,
                                    segmentation_params->feature_value[i][j])) {
            return nullptr;
          }
          if (kSegmentationFeatureSigned[j] == 1) {
            // feature_sign  f(1)
            if (!bit_buffer->ReadBits(
                    1, segmentation_params->feature_sign[i][j])) {
              return nullptr;
            }
          }
        }
        // FeatureData[i][j] = feature_value (negated if feature_sign)
        // feature_value has at most 8 bits, so it fits in an int32_t
        int32_t feature_data =
            static_cast<int32_t>(segmentation_params->feature_value[i][j]);
        segmentation_params->feature_data[i][j] =
            (segmentation_params->feature_sign[i][j] == 1) ? -feature_data
                                                           : feature_data;
      }
    }
  }

  return segmentation_params;
}

#ifdef FDUMP_DEFINE
void Vp9SegmentationParamsParser::SegmentationParamsState::fdump(
    FILE* outfp, int indent_level) const {
  fprintf(outfp, "segmentation_params {");
  indent_level = indent_level_incr(indent_level);

  fdump_indent_level(outfp, indent_level);
  fprintf(outfp, "segmentation_enabled: %" PRIu32, segmentation_enabled);

  if (segmentation_enabled == 1) {
    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "segmentation_update_map: %" PRIu32,
            segmentation_update_map);

    if (segmentation_update_map == 1) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "segmentation_tree_probs {");
      for (const uint32_t& v : segmentation_tree_probs) {
        fprintf(outfp, " %" PRIu32, v);
      }
      fprintf(outfp, " }");

      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "segmentation_temporal_update: %" PRIu32,
              segmentation_temporal_update);

      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "segmentation_pred_prob {");
      for (const uint32_t& v : segmentation_pred_prob) {
        fprintf(outfp, " %" PRIu32, v);
      }
      fprintf(outfp, " }");
    }

    fdump_indent_level(outfp, indent_level);
    fprintf(outfp, "segmentation_update_data: %" PRIu32,
            segmentation_update_data);

    if (segmentation_update_data == 1) {
      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "segmentation_abs_or_delta_update: %" PRIu32,
              segmentation_abs_or_delta_update);

      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "feature_enabled {");
      for (uint32_t i = 0; i < kMaxSegments; i++) {
        fprintf(outfp, " {");
        for (uint32_t j = 0; j < kSegLvlMax; j++) {
          fprintf(outfp, " %" PRIu32, feature_enabled[i][j]);
        }
        fprintf(outfp, " }");
      }
      fprintf(outfp, " }");

      fdump_indent_level(outfp, indent_level);
      fprintf(outfp, "feature_data {");
      for (uint32_t i = 0; i < kMaxSegments; i++) {
        fprintf(outfp, " {");
        for (uint32_t j = 0; j < kSegLvlMax; j++) {
          fprintf(outfp, " %" PRIi32, feature_data[i][j]);
        }
        fprintf(outfp, " }");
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

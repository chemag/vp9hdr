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

// A class for parsing out a VP9 segmentation params
// (`segmentation_params()`, as defined in Section 6.2.11 of the VP9
// Bitstream & Decoding Process Specification v0.6, including the
// `read_prob()` calls of Section 6.2.12) from a VP9 uncompressed header.
class Vp9SegmentationParamsParser {
 public:
  // 6.2.11: number of segmentation tree probs and prediction probs
  const static uint32_t kSegmentationTreeProbs = 7;
  const static uint32_t kSegmentationPredProbs = 3;

  // The parsed state of the segmentation_params().
  struct SegmentationParamsState {
    SegmentationParamsState() = default;
    ~SegmentationParamsState() = default;
    // disable copy ctor, move ctor, and copy&move assignments
    SegmentationParamsState(const SegmentationParamsState&) = delete;
    SegmentationParamsState(SegmentationParamsState&&) = delete;
    SegmentationParamsState& operator=(const SegmentationParamsState&) = delete;
    SegmentationParamsState& operator=(SegmentationParamsState&&) = delete;

#ifdef FDUMP_DEFINE
    void fdump(FILE* outfp, int indent_level) const;
#endif  // FDUMP_DEFINE

    // contents
    // Note that the segmentation parameters that are not updated keep their
    // values from a previous frame (7.2.10), which is not tracked here: the
    // fields below only hold what the current frame codes.
    uint32_t segmentation_enabled = 0;
    uint32_t segmentation_update_map = 0;
    // read_prob() for segmentation_tree_probs[i]: prob_coded and prob (255
    // when not coded)
    uint32_t segmentation_tree_probs_coded[kSegmentationTreeProbs] = {
        0, 0, 0, 0, 0, 0, 0};
    uint32_t segmentation_tree_probs[kSegmentationTreeProbs] = {
        255, 255, 255, 255, 255, 255, 255};
    uint32_t segmentation_temporal_update = 0;
    // read_prob() for segmentation_pred_prob[i] (255 when
    // segmentation_temporal_update is 0, or when not coded)
    uint32_t segmentation_pred_prob_coded[kSegmentationPredProbs] = {0, 0, 0};
    uint32_t segmentation_pred_prob[kSegmentationPredProbs] = {255, 255, 255};
    uint32_t segmentation_update_data = 0;
    uint32_t segmentation_abs_or_delta_update = 0;
    uint32_t feature_enabled[kMaxSegments][kSegLvlMax] = {};
    uint32_t feature_value[kMaxSegments][kSegLvlMax] = {};
    uint32_t feature_sign[kMaxSegments][kSegLvlMax] = {};

    // derived values
    // FeatureData[i][j]: feature_value with feature_sign applied
    int32_t feature_data[kMaxSegments][kSegLvlMax] = {};
  };

  // Parse segmentation_params() state from the supplied buffer.
  static std::unique_ptr<SegmentationParamsState> ParseSegmentationParams(
      const uint8_t* data, size_t length) noexcept;
  static std::unique_ptr<SegmentationParamsState> ParseSegmentationParams(
      BitBuffer* bit_buffer) noexcept;

 private:
  // 6.2.12 read_prob()
  static bool ReadProb(BitBuffer* bit_buffer, uint32_t& prob_coded,
                       uint32_t& prob) noexcept;
};

}  // namespace vp9hdr

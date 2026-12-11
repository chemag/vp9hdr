/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 * SPDX-License-Identifier: BSD-3-Clause
 */

#pragma once

#include <stdint.h>
#include <stdio.h>

#include <memory>
#include <vector>

namespace vp9hdr {

// A class for unclassified utilities.
class Vp9Utils {
 public:
  static int ReadFile(const char* filename, std::vector<uint8_t>& buffer);
};

}  // namespace vp9hdr

/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 * SPDX-License-Identifier: BSD-3-Clause
 */

// This file was auto-generated using fuzz/converter.py from
// vp9_color_config_parser_unittest.cc.
// Do not edit directly.

#include "vp9_color_config_parser.h"
#include "rtc_common.h"
#include "vp9_common.h"


// libfuzzer infra to test the fuzz target
extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  // the code below is copied verbatim out of a unit test, where it sits
  // inside "namespace vp9hdr", and so refers to the project's types
  // unqualified. This entry point cannot: it has to be extern "C" at
  // global scope. Pull the namespace in rather than qualifying each name,
  // which would mean keeping a list of them here.
  using namespace vp9hdr;  // NOLINT(build/namespaces)
  // a test with no fuzzer::conv markers converts to an empty body
  (void)data;
  (void)size;
  {
  auto color_config =
      Vp9ColorConfigParser::ParseColorConfig(data, size, 0);
  }
  {
  auto color_config =
      Vp9ColorConfigParser::ParseColorConfig(data, size, 1);
  }
  {
  auto color_config =
      Vp9ColorConfigParser::ParseColorConfig(data, size, 2);
  }
  {
  auto color_config =
      Vp9ColorConfigParser::ParseColorConfig(data, size, 3);
  }
  return 0;
}

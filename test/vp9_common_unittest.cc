/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "vp9_common.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "rtc_common.h"

namespace vp9hdr {

class Vp9CommonTest : public ::testing::Test {
 public:
  Vp9CommonTest() {}
  ~Vp9CommonTest() override {}
};

TEST_F(Vp9CommonTest, TestFrameTypeToString) {
  EXPECT_EQ("KEY_FRAME", FrameTypeToString(KEY_FRAME));
  EXPECT_EQ("NON_KEY_FRAME", FrameTypeToString(NON_KEY_FRAME));
  EXPECT_EQ("invalid", FrameTypeToString(2));
}

TEST_F(Vp9CommonTest, TestColorSpaceToString) {
  EXPECT_EQ("CS_UNKNOWN", ColorSpaceToString(CS_UNKNOWN));
  EXPECT_EQ("CS_BT_601", ColorSpaceToString(CS_BT_601));
  EXPECT_EQ("CS_BT_709", ColorSpaceToString(CS_BT_709));
  EXPECT_EQ("CS_SMPTE_170", ColorSpaceToString(CS_SMPTE_170));
  EXPECT_EQ("CS_SMPTE_240", ColorSpaceToString(CS_SMPTE_240));
  EXPECT_EQ("CS_BT_2020", ColorSpaceToString(CS_BT_2020));
  EXPECT_EQ("CS_RESERVED", ColorSpaceToString(CS_RESERVED));
  EXPECT_EQ("CS_RGB", ColorSpaceToString(CS_RGB));
  EXPECT_EQ("invalid", ColorSpaceToString(8));
}

TEST_F(Vp9CommonTest, TestColorRangeToString) {
  EXPECT_EQ("studio_swing", ColorRangeToString(STUDIO_SWING));
  EXPECT_EQ("full_swing", ColorRangeToString(FULL_SWING));
  EXPECT_EQ("invalid", ColorRangeToString(2));
}

TEST_F(Vp9CommonTest, TestInterpolationFilterToString) {
  // 7.2.7: EIGHTTAP is 0, EIGHTTAP_SMOOTH is 1
  EXPECT_EQ("EIGHTTAP", InterpolationFilterToString(0));
  EXPECT_EQ("EIGHTTAP_SMOOTH", InterpolationFilterToString(1));
  EXPECT_EQ("EIGHTTAP_SHARP", InterpolationFilterToString(2));
  EXPECT_EQ("BILINEAR", InterpolationFilterToString(3));
  EXPECT_EQ("SWITCHABLE", InterpolationFilterToString(4));
  EXPECT_EQ("invalid", InterpolationFilterToString(5));
}

TEST_F(Vp9CommonTest, TestUnimplementedCount) {
  reset_unimplemented_count();
  EXPECT_EQ(0, get_unimplemented_count());
  report_unimplemented("foo()", "bar()");
  report_unimplemented("foo()", "bar()");
  EXPECT_EQ(2, get_unimplemented_count());
  reset_unimplemented_count();
  EXPECT_EQ(0, get_unimplemented_count());
}

}  // namespace vp9hdr

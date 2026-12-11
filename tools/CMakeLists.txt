# SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
# SPDX-License-Identifier: BSD-3-Clause

if(VP9HDR_SMALL_FOOTPRINT)
  message(STATUS "tools: small footprint selected")
  add_compile_definitions(SMALL_FOOTPRINT)
else()
  message(STATUS "tools: normal footprint selected")
  add_compile_definitions(FDUMP_DEFINE)
  add_compile_definitions(FPRINT_ERRORS)
endif()

add_executable(vp9hdr-bin vp9hdr.cc)
target_include_directories(vp9hdr-bin PUBLIC ../src)
target_link_libraries(vp9hdr-bin PUBLIC vp9hdr)
# rename executable using target properties
set_target_properties(vp9hdr-bin PROPERTIES OUTPUT_NAME vp9hdr)

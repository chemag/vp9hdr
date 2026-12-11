# SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
# SPDX-License-Identifier: BSD-3-Clause

option(VP9HDR_SMALL_FOOTPRINT "small footprint build" OFF)

if(VP9HDR_SMALL_FOOTPRINT)
  message(STATUS "src: small footprint selected")
  add_compile_definitions(SMALL_FOOTPRINT)
else()
  message(STATUS "src: normal footprint selected")
  add_compile_definitions(FDUMP_DEFINE)
  add_compile_definitions(FPRINT_ERRORS)
endif()

add_library(vp9hdr
    rtc_common.cc
    vp9_common.cc
    vp9_utils.cc
    vp9_color_config_parser.cc
    vp9_frame_size_parser.cc
    vp9_loop_filter_params_parser.cc
    vp9_quantization_params_parser.cc
    vp9_segmentation_params_parser.cc
    vp9_tile_info_parser.cc
    vp9_bitstream_parser_state.cc
    vp9_uncompressed_header_parser.cc
    vp9_superframe_index_parser.cc
    vp9_frame_parser.cc
    vp9_ivf_parser.cc
    vp9_bitstream_parser.cc
)

target_include_directories(vp9hdr PUBLIC ../include/)
if (WIN32)
  target_link_libraries(vp9hdr PUBLIC wsock32 ws2_32)
endif()

# https://cmake.org/cmake/help/latest/guide/tutorial/index.html#adding-a-version-number-and-configured-header-file
configure_file(config.h.in config.h)

# this allows the 'config.h' file to be used throughout the program
target_include_directories(vp9hdr PUBLIC "${CMAKE_CURRENT_BINARY_DIR}")

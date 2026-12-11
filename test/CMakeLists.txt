# SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
# SPDX-License-Identifier: BSD-3-Clause

find_package(GTest REQUIRED)

include_directories(PUBLIC ../src)

# MacOS requirements
include_directories(PUBLIC /usr/local/include)
link_directories(/usr/local/lib)

# the tests see the same headers as the library they link against
if(VP9HDR_SMALL_FOOTPRINT)
  add_compile_definitions(SMALL_FOOTPRINT)
else()
  add_compile_definitions(FDUMP_DEFINE)
  add_compile_definitions(FPRINT_ERRORS)
endif()

function(add_vp9_test NAME)
  add_executable(${NAME} ${NAME}.cc)
  add_test(${NAME} ${NAME})
  target_link_libraries(${NAME} PUBLIC vp9hdr)
  target_link_libraries(${NAME} PUBLIC GTest::gtest GTest::gtest_main)
endfunction()

add_vp9_test(vp9_common_unittest)
add_vp9_test(vp9_color_config_parser_unittest)
add_vp9_test(vp9_frame_size_parser_unittest)
add_vp9_test(vp9_loop_filter_params_parser_unittest)
add_vp9_test(vp9_quantization_params_parser_unittest)
add_vp9_test(vp9_segmentation_params_parser_unittest)
add_vp9_test(vp9_tile_info_parser_unittest)
add_vp9_test(vp9_uncompressed_header_parser_unittest)
add_vp9_test(vp9_superframe_index_parser_unittest)
add_vp9_test(vp9_frame_parser_unittest)
add_vp9_test(vp9_ivf_parser_unittest)
add_vp9_test(vp9_bitstream_parser_unittest)

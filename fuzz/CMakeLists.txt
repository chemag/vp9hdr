# SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
# SPDX-License-Identifier: BSD-3-Clause

include_directories(PUBLIC ../include)

include_directories(PUBLIC ../src)

# MacOS requirements
include_directories(PUBLIC /usr/local/include)
link_directories(/usr/local/lib)

# the fuzzers see the same headers as the library they link against
if(VP9HDR_SMALL_FOOTPRINT)
  add_compile_definitions(SMALL_FOOTPRINT)
else()
  add_compile_definitions(FDUMP_DEFINE)
  add_compile_definitions(FPRINT_ERRORS)
endif()

# the top level CMakeLists.txt instruments everything, including the
# library, with -fsanitize=address,undefined -fsanitize=fuzzer-no-link.
# Only the libFuzzer entry point is added here, where the targets are.
add_link_options(-fsanitize=fuzzer)

function(add_fuzzer TARGET SOURCE)
  if(NOT WIN32)
    add_executable(${TARGET} ${SOURCE})
    target_link_libraries(${TARGET} PUBLIC vp9hdr)
  endif()
endfunction()

add_fuzzer(vp9_color_config_parser_fuzzer vp9_color_config_parser_fuzzer.cc)

add_fuzzer(vp9_frame_size_parser_fuzzer vp9_frame_size_parser_fuzzer.cc)

add_fuzzer(vp9_loop_filter_params_parser_fuzzer vp9_loop_filter_params_parser_fuzzer.cc)

add_fuzzer(vp9_quantization_params_parser_fuzzer vp9_quantization_params_parser_fuzzer.cc)

add_fuzzer(vp9_segmentation_params_parser_fuzzer vp9_segmentation_params_parser_fuzzer.cc)

add_fuzzer(vp9_tile_info_parser_fuzzer vp9_tile_info_parser_fuzzer.cc)

add_fuzzer(vp9_uncompressed_header_parser_fuzzer vp9_uncompressed_header_parser_fuzzer.cc)

add_fuzzer(vp9_superframe_index_parser_fuzzer vp9_superframe_index_parser_fuzzer.cc)

add_fuzzer(vp9_frame_parser_fuzzer vp9_frame_parser_fuzzer.cc)

add_fuzzer(vp9_ivf_parser_fuzzer vp9_ivf_parser_fuzzer.cc)

add_fuzzer(vp9_bitstream_parser_fuzzer vp9_bitstream_parser_fuzzer.cc)


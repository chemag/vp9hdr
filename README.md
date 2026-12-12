# vp9hdr

# Summary

vp9hdr is a C++ library and command-line tool that parses the headers of
VP9 bitstreams. It follows the design of
[h264nal](https://github.com/chemag/h264nal) and h265nal: one parser per
syntax structure, each producing an immutable state, with optional dumps.

It parses the whole `uncompressed_header()` of each frame (section 6.2 of
the VP9 Bitstream & Decoding Process Specification v0.6), the superframe
index (Annex B), and the IVF container. It does not parse the bool-coded
compressed header or the tile data: it only locates them.

Similar projects include [h264nal](https://github.com/chemag/h264nal),
[h265nal](https://github.com/chemag/h265nal),
[h266nal](https://github.com/chemag/h266nal),
[av1obu](https://github.com/chemag/av1obu), and
[av2obu](https://github.com/chemag/av2obu).


# 1. Features

* IVF files: file header, frame headers, and frames (`Vp9IvfParser`).
* Superframes: the superframe index at the end of a chunk, and the frames
  it delimits (`Vp9SuperframeIndexParser`, Annex B).
* Frames: the whole `uncompressed_header()` and `trailing_bits()`, plus
  the location of `compressed_header()` and of the tile data
  (`Vp9FrameParser`, `Vp9UncompressedHeaderParser`), including:
  * `frame_sync_code()` and `color_config()` (6.2.1, 6.2.2).
  * `frame_size()`, `render_size()`, and `frame_size_with_refs()` (6.2.3
    to 6.2.5).
  * `read_interpolation_filter()` (6.2.7).
  * `loop_filter_params()` (6.2.8).
  * `quantization_params()` and `read_delta_q()` (6.2.9, 6.2.10).
  * `segmentation_params()` and `read_prob()` (6.2.11, 6.2.12).
  * `tile_info()` (6.2.13, with the 6.2.14 tile size calculation).
  * `header_size_in_bytes`.
* Inter frames: a `Vp9BitstreamParserState` carries the reference frame
  slots (sizes, subsampling, and bit depth, per the 8.10 reference frame
  update process) and the color config across frames, so that an inter
  frame that takes its size from a reference frame gets its FrameWidth,
  FrameHeight, and Sb64Cols (which `tile_info()` needs).
* Profiles 0 to 3, 8, 10, and 12 bits, all the chroma subsampling modes,
  intra-only frames, `show_existing_frame` frames, and error resilient
  mode.


# 2. Building

vp9hdr uses CMake, and needs a C++14 compiler and (for the unittests)
googletest.

```
$ cmake -S . -B build
$ cmake --build build --parallel 8
$ ctest --test-dir build
```

CMake options:

* `-DBUILD_VP9_TESTS=OFF`: Do not build the unittests.
* `-DBUILD_CLANG_FUZZER=ON`: Build the fuzzers (clang only), with the
  library instrumented with sanitizers (see [fuzz/README.md](fuzz/README.md)).
* `-DVP9HDR_SMALL_FOOTPRINT=ON`: Build without the `fdump()` methods and
  the error messages.

The Makefile has a few shortcuts:

* `make check-debug` builds in Debug mode with both gcc and clang (with
  `-Werror` and the warning set in CMakeLists.txt, which includes
  `-Wsign-conversion`, and `-Wextra-semi-stmt` for clang), and runs the
  unittests. `JOBS=8` sets the build parallelism.
* `make format` runs `clang-format -style=google` on the sources.

The tool is not built on Windows, as it needs `getopt_long()`.


# 3. Using the Tool

    $ ./build/tools/vp9hdr media/vp9_p0_16x16.ivf
    ivf_file_header { signature: DKIF version: 0 header_size: 32 fourcc: VP90 width: 16 height: 16 ... }
    chunk { ivf_frame_header { frame_size: 109 timestamp: 0 } frame { uncompressed_header { frame_marker: 2 ... } compressed_header { offset: 18 size: 3 } tile_data { offset: 21 size: 88 } } }
    ...

Each line after the IVF file header is a chunk (an IVF frame): its IVF
frame header, the superframe index if there is one, and each frame in
it.

Options:

* `-i <file>` (or the file as the only argument, `-` for stdin), and
  `-o <file>` (stdout by default).
* `--no-as-one-line`: Indent the output, one syntax element per line.
* `--add-offset` and `--add-length`: Add the offset and length of each
  chunk and frame.
* `--frame`: Parse the input as one raw chunk (a frame or a superframe,
  without IVF framing). Note that an inter frame needs the state of the
  previous frames, so only a key frame (or intra-only frame) parses this
  way.
* `-d`/`-q`, `--version`, `-h`.

The exit code is 0 when every frame parsed, 1 when the input or a frame
did not parse (or the IVF file is truncated), and 2 when the bitstream
uses syntax that vp9hdr does not parse.


# 4. Using the Library

```
#include "vp9_bitstream_parser.h"

vp9hdr::ParsingOptions parsing_options;
vp9hdr::Vp9BitstreamParserState state;
auto bitstream = vp9hdr::Vp9BitstreamParser::ParseBitstream(
    data, length, &state, parsing_options);
for (const auto& chunk : bitstream->chunks) {
  for (const auto& frame_header : chunk->frame->frame_headers) {
    const auto& header = frame_header->uncompressed_header;
    // header->frame_type, header->frame_width, header->bit_depth, ...
  }
}
```

For chunks that come from another container (e.g. MP4 samples), call
`vp9hdr::Vp9FrameParser::ParseFrame()` on each sample, in decoding
order, with one `Vp9BitstreamParserState`.

Every parser has a `Parse...(const uint8_t* data, size_t length, ...)`
and a `Parse...(BitBuffer* bit_buffer, ...)` version (the container
level ones only the first), returns a `std::unique_ptr` to its state, or
`nullptr` on error, and never throws.


# 5. Notes on the Specification

The parsers follow the VP9 Bitstream & Decoding Process Specification
v0.6 (2016-03-31). Some points needed a decision:

* Superframe frame sizes: Annex B.2.1 gives `frame_sizes[i]` the
  descriptor `f(SzBytes)`, which would read SzBytes bits. They are
  SzBytes bytes, little-endian (that is what libvpx writes, and ffmpeg
  reads).
* Interpolation filter: The semantics (7.2.7) give `interpolation_filter`
  0 as EIGHTTAP and 1 as EIGHTTAP_SMOOTH, so `literal_to_type[]` (6.2.7)
  maps `raw_interpolation_filter` 0 to EIGHTTAP_SMOOTH and 1 to
  EIGHTTAP.
* Conformance requirements that make a header invalid here: a
  `frame_marker` other than 2, a wrong `frame_sync_code()`, a nonzero
  `reserved_zero`, CS_RGB with `profile_low_bit` 0, 4:2:0 subsampling
  with `profile_low_bit` 1, and a nonzero trailing bit.
* State across frames: The loop filter deltas and the segmentation
  parameters that a frame does not update keep their previous values
  (7.2.8, 7.2.10). vp9hdr only reports what each frame codes. It tracks
  the state that header parsing needs (reference frame sizes, color
  config).
* `frame_context_idx` is the coded value: the decoding process resets it
  to 0 for intra frames and in error resilient mode.


# 6. Testing

Every parser has a gtest unittest in `test/`, with inputs taken from the
real encodes in [media/](media/README.md) (cross-checked against ffprobe
and the ffmpeg `trace_headers` bitstream filter), plus hand-crafted cases
for the syntax that the encodes do not use (intra-only frames,
`show_existing_frame`, render sizes, delta quantizers, tile rows).

The fuzzers in `fuzz/` are generated from the unittests (see
[fuzz/README.md](fuzz/README.md)).


# 7. Limitations

* The compressed header (6.3) and the tile data (6.4) are not parsed.
* The tool is not built on Windows (TODO: add a getopt port).
* Only IVF is supported as a container; other containers can feed chunks
  to `Vp9FrameParser`.

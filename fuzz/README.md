---
type: "reference"
title: "vp9hdr Fuzzers"
description: "How the vp9hdr fuzzers and their seed corpus are generated from the unittests, and how to build and run them."
tags: ["vp9hdr", "fuzzing", "libfuzzer"]
author: "Chema Gonzalez"
generated_by: "Metamate"
date: "2026-12-11"
---


# Summary

The vp9hdr fuzzers are generated from the unittests, as in h264nal: the
`converter.py` script turns the code that a unittest marks with
`// fuzzer::conv: begin` and `// fuzzer::conv: end` into a libFuzzer
`LLVMFuzzerTestOneInput()` function, and writes every buffer that a
unittest marks with `// fuzzer::conv: data` as a seed in
`corpus/<fuzzer>/unittest.NN.bin`. `corpus/` is the `fuzz/corpus` submodule:
the [vp9hdr-fuzzcorpus](https://github.com/chemag/vp9hdr-fuzzcorpus) repo,
with the seeds plus the coverage the fuzzing campaigns found. It is not
checked out by default: get it with
`git submodule update --init --checkout --depth 1 -- fuzz/corpus`.


# 1. Marking a Unittest

The code to fuzz goes between the begin and end markers. The converter
replaces every `buffer, arraysize(buffer)` argument pair (for any buffer
name) with the fuzzer input (`data, size`), so the code must be
self-contained: declare anything else it uses (e.g. a
`Vp9BitstreamParserState`) between the markers too.

    // fuzzer::conv: data
    const uint8_t buffer[] = {0x40, 0x0a, 0xf0, 0x08};
    // fuzzer::conv: begin
    auto color_config =
        Vp9ColorConfigParser::ParseColorConfig(buffer, arraysize(buffer), 0);
    // fuzzer::conv: end

A buffer marked with `// fuzzer::conv: data` ends at the first line that
ends in `};`. Unlike the h264nal converter, this one does not need the
closing brace on a line of its own, as clang-format puts it on the line
of the last bytes when they fit.


# 2. Generating the Fuzzers

    $ cd fuzz
    $ make

This runs `./converter.py ../test/<name>_unittest.cc ./` for each fuzzer
whose unittest changed, which rewrites `<name>_fuzzer.cc` and its seeds.


# 3. Building and Running

The fuzzers need clang:

    $ cmake -S . -B build -DCMAKE_C_COMPILER=clang \
        -DCMAKE_CXX_COMPILER=clang++ -DBUILD_CLANG_FUZZER=ON
    $ cmake --build build

Then, from `fuzz/`:

* `make replay` runs every seed once through its fuzzer, and exits. This
  is a quick regression check, not a fuzzing campaign.
* `RUNS=1000000 make -j -Oline fuzz` runs a campaign (see the comments in
  the [Makefile](Makefile) for fork mode, seeds, and artifacts), and
  `make fuzz-report` lists its findings. Campaigns are heavy: run them on
  a build machine, not on a desktop.


# 4. UBSan Suppressions

The fuzz build (`-DBUILD_CLANG_FUZZER=ON`) enables UBSan's
unsigned-integer-overflow and implicit-conversion checks, which are
recoverable: a report is printed, and the run goes on. libstdc++ has some
unsigned arithmetic that wraps on purpose, and the checks flag it inside
its own headers, e.g. `std::__do_uninit_fill_n()` (`stl_uninitialized.h`),
which every `std::vector(n, value)` and `assign(n, value)` reaches. These
are not vp9hdr bugs. [ubsan.supp](ubsan.supp) suppresses them (one entry
per libstdc++ header, with the reason). Run the fuzzers, and the
instrumented unit tests, with it:

    $ UBSAN_OPTIONS=suppressions=fuzz/ubsan.supp build/fuzz/<name>_fuzzer ...

The path is relative to the current directory: from `fuzz/`, use
`UBSAN_OPTIONS=suppressions=ubsan.supp`. Add other options with `:` (e.g.
`suppressions=fuzz/ubsan.supp:halt_on_error=1` to stop at the first
report). UBSan applies suppressions to recoverable checks only. Add a
header to the file only after checking that the report is inside the
library's own code, not a wrap in vp9hdr passed in.

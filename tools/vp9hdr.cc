/*
 * SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 * SPDX-License-Identifier: BSD-3-Clause
 *
 * A VP9 header parser. It can operate in 2x modes:
 * (1) By default, it parses an IVF file (`Vp9BitstreamParser::
 *   ParseBitstream()`), and dumps the IVF file header and each chunk (one
 *   per IVF frame, with its superframe index and frames).
 * (2) With --frame, it parses the input as one raw chunk (a frame or a
 *   superframe, with no IVF framing), using `Vp9FrameParser::ParseFrame()`.
 */

#include <getopt.h>
#include <stdio.h>
#include <stdlib.h>

#include <cinttypes>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <vector>

#include "config.h"
#include "vp9_bitstream_parser.h"
#include "vp9_bitstream_parser_state.h"
#include "vp9_common.h"
#include "vp9_frame_parser.h"
#include "vp9_utils.h"

extern int optind;

// exit codes: tell a bitstream we do not support from a broken one
constexpr int kExitOk = 0;
constexpr int kExitInvalidBitstream = 1;
constexpr int kExitUnimplemented = 2;

typedef struct arg_options {
  int debug;
  bool as_one_line;
  bool add_offset;
  bool add_length;
  bool frame_mode;
  char* infile;
  char* outfile;
} arg_options;

// default option values
arg_options DEFAULT_OPTIONS{
    .debug = 0,
    .as_one_line = true,
    .add_offset = false,
    .add_length = false,
    .frame_mode = false,
    .infile = nullptr,
    .outfile = nullptr,
};

void usage(char* name) {
  fprintf(stderr, "usage: %s [options] [infile]\n", name);
  fprintf(stderr, "where options are:\n");
  fprintf(stderr, "\t-d:\t\tIncrease debug verbosity [default: %i]\n",
          DEFAULT_OPTIONS.debug);
  fprintf(stderr, "\t-q:\t\tZero debug verbosity\n");
  fprintf(stderr,
          "\t-i <infile>:\t\tVP9 file to parse (IVF, or a raw chunk with "
          "--frame) [default: stdin]\n");
  fprintf(stderr, "\t-o <output>:\t\tVP9 parsing output [default: stdout]\n");
  fprintf(stderr, "\t--as-one-line:\tSet as_one_line flag%s\n",
          DEFAULT_OPTIONS.as_one_line ? " [default]" : "");
  fprintf(stderr, "\t--no-as-one-line:\tReset as_one_line flag%s\n",
          !DEFAULT_OPTIONS.as_one_line ? " [default]" : "");
  fprintf(stderr, "\t--add-offset:\tSet add_offset flag%s\n",
          DEFAULT_OPTIONS.add_offset ? " [default]" : "");
  fprintf(stderr, "\t--no-add-offset:\tReset add_offset flag%s\n",
          !DEFAULT_OPTIONS.add_offset ? " [default]" : "");
  fprintf(stderr, "\t--add-length:\tSet add_length flag%s\n",
          DEFAULT_OPTIONS.add_length ? " [default]" : "");
  fprintf(stderr, "\t--no-add-length:\tReset add_length flag%s\n",
          !DEFAULT_OPTIONS.add_length ? " [default]" : "");
  fprintf(stderr,
          "\t--frame:\tParse the input as one raw chunk (a frame or a "
          "superframe), not as an IVF file%s\n",
          DEFAULT_OPTIONS.frame_mode ? " [default]" : "");
  fprintf(stderr, "\t--version:\t\tDump version number\n");
  fprintf(stderr, "\t-h:\t\tHelp\n");
  exit(-1);
}

// long options with no equivalent short option
enum {
  QUIET_OPTION = CHAR_MAX + 1,
  AS_ONE_LINE_FLAG_OPTION,
  NO_AS_ONE_LINE_FLAG_OPTION,
  ADD_OFFSET_FLAG_OPTION,
  NO_ADD_OFFSET_FLAG_OPTION,
  ADD_LENGTH_FLAG_OPTION,
  NO_ADD_LENGTH_FLAG_OPTION,
  FRAME_OPTION,
  VERSION_OPTION,
  HELP_OPTION
};

int parse_args(int argc, char** argv, arg_options* options) {
  int c;

  // set default options
  *options = DEFAULT_OPTIONS;

  // getopt_long stores the option index here
  int optindex = 0;

  // long options
  static struct option longopts[] = {
      // matching options to short options
      {"debug", no_argument, NULL, 'd'},
      {"infile", required_argument, NULL, 'i'},
      {"outfile", required_argument, NULL, 'o'},
      // options without a short option
      {"quiet", no_argument, NULL, QUIET_OPTION},
      {"as-one-line", no_argument, NULL, AS_ONE_LINE_FLAG_OPTION},
      {"no-as-one-line", no_argument, NULL, NO_AS_ONE_LINE_FLAG_OPTION},
      {"add-offset", no_argument, NULL, ADD_OFFSET_FLAG_OPTION},
      {"no-add-offset", no_argument, NULL, NO_ADD_OFFSET_FLAG_OPTION},
      {"add-length", no_argument, NULL, ADD_LENGTH_FLAG_OPTION},
      {"no-add-length", no_argument, NULL, NO_ADD_LENGTH_FLAG_OPTION},
      {"frame", no_argument, NULL, FRAME_OPTION},
      {"version", no_argument, NULL, VERSION_OPTION},
      {"help", no_argument, NULL, HELP_OPTION},
      {NULL, 0, NULL, 0}};

  // parse arguments
  while ((c = getopt_long(argc, argv, "dqi:o:h", longopts, &optindex)) != -1) {
    switch (c) {
      case 0:
        // long options that define flag
        // if this option set a flag, do nothing else now
        if (longopts[optindex].flag != NULL) {
          break;
        }
        fprintf(stdout, "option %s", longopts[optindex].name);
        if (optarg) {
          fprintf(stdout, " with arg %s", optarg);
        }
        break;

      case 'd':
        options->debug += 1;
        break;

      case 'q':
      case QUIET_OPTION:
        options->debug = 0;
        break;

      case 'i':
        options->infile = optarg;
        break;

      case 'o':
        options->outfile = optarg;
        break;

      case AS_ONE_LINE_FLAG_OPTION:
        options->as_one_line = true;
        break;

      case NO_AS_ONE_LINE_FLAG_OPTION:
        options->as_one_line = false;
        break;

      case ADD_OFFSET_FLAG_OPTION:
        options->add_offset = true;
        break;

      case NO_ADD_OFFSET_FLAG_OPTION:
        options->add_offset = false;
        break;

      case ADD_LENGTH_FLAG_OPTION:
        options->add_length = true;
        break;

      case NO_ADD_LENGTH_FLAG_OPTION:
        options->add_length = false;
        break;

      case FRAME_OPTION:
        options->frame_mode = true;
        break;

      case VERSION_OPTION:
        fprintf(stdout, "version: %s\n", PROJECT_VERSION);
        exit(0);
        break;

      case HELP_OPTION:
      case 'h':
        usage(argv[0]);
        break;

      default:
        fprintf(stderr, "Unsupported option: %c\n", c);
        usage(argv[0]);
    }
  }

  // an input file can also be given as the only positional argument
  if (options->infile == nullptr && optind < argc) {
    options->infile = argv[optind];
    optind += 1;
  }
  if (optind < argc) {
    fprintf(stderr, "error: unexpected argument: %s\n", argv[optind]);
    usage(argv[0]);
  }

  // check there is a valid input file to parse
  if (options->infile == nullptr) {
    fprintf(stderr, "error: need an input file to parse\n");
    usage(argv[0]);
  }

  return 0;
}

int main(int argc, char** argv) {
  arg_options options;

  // parse args
  if (parse_args(argc, argv, &options) != 0) {
    usage(argv[0]);
    exit(-1);
  }

  if (options.debug > 1) {
#ifdef SMALL_FOOTPRINT
    printf("vp9hdr: small footprint version\n");
#else
    printf("vp9hdr: original version\n");
#endif
    printf("options.debug = %i\n", options.debug);
    printf("options.infile = %s\n",
           (options.infile == nullptr) ? "null" : options.infile);
    printf("options.outfile = %s\n",
           (options.outfile == nullptr) ? "null" : options.outfile);
  }

  // 1. prepare parsing
  vp9hdr::ParsingOptions parsing_options;
  parsing_options.add_offset = options.add_offset;
  parsing_options.add_length = options.add_length;
  vp9hdr::Vp9BitstreamParserState bitstream_parser_state;

  // 2. read infile into buffer
  std::vector<uint8_t> buffer;
  if (vp9hdr::Vp9Utils::ReadFile(options.infile, buffer) < 0) {
    return -1;
  }

  // 3. parse buffer
  vp9hdr::reset_unimplemented_count();
  std::unique_ptr<vp9hdr::Vp9BitstreamParser::BitstreamState> bitstream;
  std::unique_ptr<vp9hdr::Vp9FrameParser::FrameState> frame;
  if (options.frame_mode) {
    frame = vp9hdr::Vp9FrameParser::ParseFrame(
        buffer.data(), buffer.size(), &bitstream_parser_state, parsing_options);
  } else {
    bitstream = vp9hdr::Vp9BitstreamParser::ParseBitstream(
        buffer.data(), buffer.size(), &bitstream_parser_state, parsing_options);
  }

#ifdef FDUMP_DEFINE
  // 4. dump parsed output

  // 4.1. get outfile file descriptor
  FILE* outfp;
  bool must_close_fp = false;
  if (options.outfile == nullptr ||
      (strlen(options.outfile) == 1 && options.outfile[0] == '-')) {
    // use stdout
    outfp = stdout;
  } else {
    must_close_fp = true;
    outfp = fopen(options.outfile, "wb");
    if (outfp == nullptr) {
      // did not work
      fprintf(stderr, "Could not open output file: \"%s\"\n", options.outfile);
      return -1;
    }
  }

  // 4.2. dump the contents
  int indent_level = (options.as_one_line) ? -1 : 0;
  if (frame != nullptr) {
    frame->fdump(outfp, indent_level, parsing_options);
    fprintf(outfp, "\n");
  }
  if (bitstream != nullptr) {
    bitstream->fdump(outfp, indent_level);
  }

  // clean-up FD
  if (must_close_fp) {
    fclose(outfp);
  }
#endif  // FDUMP_DEFINE

  // 5. report how the parse went
  //   kExitOk: every frame parsed
  //   kExitInvalidBitstream: the input, or at least one frame, did not parse
  //   kExitUnimplemented: the bitstream needs syntax we do not support yet
  if (options.frame_mode && frame == nullptr) {
    fprintf(stderr, "error: cannot parse the input as a VP9 chunk\n");
    return kExitInvalidBitstream;
  }
  if (!options.frame_mode && bitstream == nullptr) {
    fprintf(stderr, "error: cannot parse the input as a VP9 IVF file\n");
    return kExitInvalidBitstream;
  }
  size_t unparsed_frames = 0;
  if (frame != nullptr) {
    for (const auto& frame_header : frame->frame_headers) {
      if (frame_header->uncompressed_header == nullptr) {
        unparsed_frames += 1;
      }
    }
  }
  if (bitstream != nullptr) {
    unparsed_frames = bitstream->GetUnparsedFrameCount();
  }
  uint32_t unimplemented = vp9hdr::get_unimplemented_count();
  if (unimplemented > 0) {
    fprintf(stderr,
            "error: bitstream uses %" PRIu32
            " unimplemented syntax structure(s), %zu frame(s) left "
            "unparsed\n",
            unimplemented, unparsed_frames);
    return kExitUnimplemented;
  }
  if (unparsed_frames > 0) {
    fprintf(stderr, "error: %zu frame(s) left unparsed\n", unparsed_frames);
    return kExitInvalidBitstream;
  }
  if (bitstream != nullptr && bitstream->truncated) {
    fprintf(stderr, "error: truncated IVF file\n");
    return kExitInvalidBitstream;
  }
  return kExitOk;
}

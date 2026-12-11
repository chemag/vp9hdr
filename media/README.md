---
type: "reference"
title: "vp9hdr Test Media"
description: "Small VP9 IVF files used to build the vp9hdr unittests."
tags: ["vp9", "ivf", "test-media", "vp9hdr"]
author: "Chema Gonzalez"
generated_by: "Metamate"
date: "2026-12-11"
---


# Summary

This directory holds a few tiny VP9 IVF files, encoded with ffmpeg
(libvpx-vp9) from the `testsrc` pattern. The unittests embed bytes taken
from these files, and their parsed values were cross-checked against
`ffprobe -show_streams` and the ffmpeg `trace_headers` bitstream filter.


# 1. Files

| File                             | Profile | Format       | Size    | Frames | Notes                                         |
|----------------------------------|---------|--------------|---------|--------|-----------------------------------------------|
| `vp9_p0_420_8bit.ivf`            | 0       | 8-bit 4:2:0  | 176x144 | 20     | 2-pass, alt-ref (superframes), BT.709, tv     |
| `vp9_p1_444_8bit.ivf`            | 1       | 8-bit 4:4:4  | 176x144 | 10     | BT.709, tv                                    |
| `vp9_p2_420_10bit.ivf`           | 2       | 10-bit 4:2:0 | 176x144 | 10     | BT.709, pc                                    |
| `vp9_p0_16x16.ivf`               | 0       | 8-bit 4:2:0  | 16x16   | 12     | crf 63, small enough to embed whole           |
| `vp9_p0_512x64_er_seg_tiles.ivf` | 0       | 8-bit 4:2:0  | 512x64  | 6      | error resilient, segmentation, 2 tile columns |

The `vp9_p0_420_8bit.ivf` file has two superframes (packets 1 and 15),
each holding a hidden alt-ref frame (`show_frame = 0`) followed by a shown
inter frame.

The `vp9_p0_512x64_er_seg_tiles.ivf` file uses error resilient mode in
every frame, segmentation (libvpx cyclic refresh, `-aq-mode 3`) in the
inter frames, and 2 tile columns (`tile_cols_log2 = 1`).


# 2. Regenerating the Files

See the [Makefile](Makefile) for the exact ffmpeg command lines:

* `make` regenerates every file.
* `make <file>.ivf.bsf` writes the ffmpeg `trace_headers` dump of a file,
  for comparison with the `vp9hdr` tool output (`--no-as-one-line`).

The encodes are deterministic for a given ffmpeg and libvpx version
(ffmpeg N-129364-gd57572b699 here), but a different version can produce
different bytes. If the files are regenerated, the byte arrays in the
unittests have to be updated too.

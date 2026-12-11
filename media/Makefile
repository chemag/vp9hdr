# SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
# SPDX-License-Identifier: BSD-3-Clause

# Regenerate the VP9 test media. The unittests embed bytes taken from the
# files committed here: an encode with a different libvpx version produces
# different bytes, so regenerating the media means updating the unittests.

FFMPEG ?= ffmpeg
PASSLOG ?= /tmp/vp9hdr-media-passlog

COLOR_709 = -color_primaries bt709 -color_trc bt709 -colorspace bt709

all: \
    vp9_p0_420_8bit.ivf \
    vp9_p1_444_8bit.ivf \
    vp9_p2_420_10bit.ivf \
    vp9_p0_16x16.ivf \
    vp9_p0_512x64_er_seg_tiles.ivf

# profile 0, 8-bit 4:2:0, 2-pass with alt-ref frames (superframes and hidden
# frames), BT.709 limited range
vp9_p0_420_8bit.ivf:
	$(FFMPEG) -y -f lavfi -i testsrc=size=176x144:rate=30 -frames:v 20 \
	    -c:v libvpx-vp9 -pix_fmt yuv420p -b:v 100k -cpu-used 4 \
	    -deadline good -auto-alt-ref 1 -lag-in-frames 16 $(COLOR_709) \
	    -color_range tv -pass 1 -passlogfile $(PASSLOG) -f ivf /dev/null
	$(FFMPEG) -y -f lavfi -i testsrc=size=176x144:rate=30 -frames:v 20 \
	    -c:v libvpx-vp9 -pix_fmt yuv420p -b:v 100k -cpu-used 4 \
	    -deadline good -auto-alt-ref 1 -lag-in-frames 16 $(COLOR_709) \
	    -color_range tv -pass 2 -passlogfile $(PASSLOG) -f ivf $@
	\rm -f $(PASSLOG)-0.log

# profile 1, 8-bit 4:4:4, BT.709 limited range
vp9_p1_444_8bit.ivf:
	$(FFMPEG) -y -f lavfi -i testsrc=size=176x144:rate=30 -frames:v 10 \
	    -c:v libvpx-vp9 -pix_fmt yuv444p -b:v 100k -cpu-used 4 \
	    $(COLOR_709) -color_range tv -f ivf $@

# profile 2, 10-bit 4:2:0, BT.709 full range
vp9_p2_420_10bit.ivf:
	$(FFMPEG) -y -f lavfi -i testsrc=size=176x144:rate=30 -frames:v 10 \
	    -c:v libvpx-vp9 -pix_fmt yuv420p10le -b:v 100k -cpu-used 4 \
	    $(COLOR_709) -color_range pc -f ivf $@

# profile 0, 8-bit 4:2:0, 16x16, minimum quality: small enough to embed as
# a whole file in the bitstream parser unittest
vp9_p0_16x16.ivf:
	$(FFMPEG) -y -f lavfi -i testsrc=size=16x16:rate=30 -frames:v 12 \
	    -c:v libvpx-vp9 -pix_fmt yuv420p -crf 63 -b:v 0 -cpu-used 4 \
	    -f ivf $@

# profile 0, 8-bit 4:2:0, 512x64, error resilient mode, segmentation
# (cyclic refresh, aq-mode 3, which needs the realtime deadline), and 2 tile
# columns
vp9_p0_512x64_er_seg_tiles.ivf:
	$(FFMPEG) -y -f lavfi -i testsrc=size=512x64:rate=30 -frames:v 6 \
	    -c:v libvpx-vp9 -pix_fmt yuv420p -b:v 50k -deadline realtime \
	    -cpu-used 8 -aq-mode 3 -error-resilient 1 -tile-columns 1 -f ivf $@

# ffmpeg's own parse of each file, to cross-check the vp9hdr output
%.ivf.bsf: %.ivf
	$(FFMPEG) -hide_banner -loglevel trace -i $< -c:v copy \
	    -bsf:v trace_headers -f null - 2>&1 | grep trace_headers > $@

clean:
	\rm -f *.ivf *.ivf.bsf

.PHONY: all clean

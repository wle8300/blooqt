#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
source tools/env.sh
command -v ffmpeg >/dev/null || { echo 'The optional video encoder requires FFmpeg.' >&2;exit 2; }
BQT_TOUR=1 ./tests/metal.sh | ffmpeg -nostdin -hide_banner -v error -y \
    -f rawvideo -pixel_format bgra -video_size 1120x644 -framerate 30 -i pipe:0 \
    -an -c:v libx264 -threads 2 -preset veryfast -crf 16 -pix_fmt yuv420p -movflags +faststart "$scratch/tour.mp4"
mv "$scratch/tour.mp4" build/tour.mp4

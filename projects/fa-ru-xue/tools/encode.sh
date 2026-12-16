#!/usr/bin/env bash
set -euo pipefail
start=$1
end=$2
dest=$3
tmp="${dest%.mp4}.partial.mp4"
build/movie "$start" "$end" 2>"$dest.log" |
  ffmpeg -hide_banner -loglevel warning -nostdin \
    -f rawvideo -pixel_format yuv420p -video_size 3840x2160 -framerate 30 -i pipe:0 \
    -c:v libx264 -threads 3 -preset ultrafast -crf 18.8 -maxrate 29M -bufsize 58M -g 120 \
    -x264-params "subme=2:aq-mode=1:aq-strength=0.6:cabac=1:8x8dct=1:deblock=-1,-1" \
    -color_range tv -colorspace bt709 -color_primaries bt709 -color_trc bt709 \
    -pix_fmt yuv420p -an -y "$tmp"
actual=$(ffprobe -v error -select_streams v:0 -show_entries stream=nb_frames -of csv=p=0 "$tmp")
test "$actual" -eq "$((end-start))"
mv "$tmp" "$dest"

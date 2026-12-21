#!/usr/bin/env bash
set -euo pipefail
ffmpeg -nostdin -xerror -v error -stats_period 15 -stats -i "${1:?Input master MP4}" -map 0:v:0 -map 0:a:0 -map 0:s:0 -c:s copy -disposition:s:0 0 -vf scale=1280:720:flags=lanczos -c:v libx264 -threads 3 -preset veryfast -pix_fmt yuv420p -crf 18 -maxrate 2190k -bufsize 4400k -g 90 -color_range tv -colorspace bt709 -color_trc bt709 -color_primaries bt709 -c:a copy -movflags +faststart -n "${2:-QiLiXiang-Studio-720p.mp4}"

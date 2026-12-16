#!/usr/bin/env bash
set -euo pipefail
master=build/FaRuXue-4K.mp4
case "$1" in
  master)
    ffmpeg -hide_banner -nostdin -loglevel warning -xerror \
      -i build/visual-4k.mp4 -i "${AUDIO:-input/music.mp3}" -map 0:v:0 -map 1:a:0 \
      -c:v copy -c:a aac -profile:a aac_low -b:a 320k -ar 44100 -ac 2 \
      -metadata title="发如雪" -metadata artist="周杰伦" -metadata album="十一月的萧邦" \
      -metadata:s:a:0 language=zho -movflags +faststart -y build/master.partial.mp4
    mv build/master.partial.mp4 "$master" ;;
  preview)
    ffmpeg -nostdin -v warning -stats_period 10 -stats -xerror -threads 3 -i "$master" \
      -map 0:v:0 -map 0:a:0 \
      -vf 'scale=1280:720:in_color_matrix=bt709:out_color_matrix=bt709:flags=area,setsar=1' \
      -c:v libx264 -threads 3 -pix_fmt yuv420p -preset veryfast -crf 19 \
      -maxrate 3500k -bufsize 5500k -g 90 -colorspace bt709 -color_trc bt709 \
      -color_primaries bt709 -color_range tv -c:a copy -movflags +faststart -y build/small.partial.mp4
    mv build/small.partial.mp4 build/FaRuXue-720p.mp4 ;;
  *) exit 2 ;;
esac

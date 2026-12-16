#!/usr/bin/env bash
set -euo pipefail
# Use bash on Linux or WSL2. Arguments 4 and 5 can select a frame range [first,last).
cd -- "$(dirname -- "$0")"
case "${1:-2K}" in
 720|720p|720P) W=1280; B=5500 ;;
 1080|1080p|1080P) W=1920; B=11000 ;;
 1440|1440p|2k|2K) W=2560; B=20500 ;;
 2160|2160p|4k|4K) W=3840; B=40000 ;;
 *) echo "Use 720p / 1080p / 2K / 4K" >&2;exit 1 ;;
esac
H=$((W*9/16))
AUDIO="${2:-track.mp3}"; OUT="${3:-AiCuo-${H}p.mp4}"
FIRST="${4:-0}";LAST="${5:-$(awk '$2=="END"{print int($1*24+.5)}' timeline.txt)}"
if [[ ! -f "$AUDIO" || -e "$OUT" || "$LAST" -le "$FIRST" ]]; then
 echo "Check input audio, unused output path and frame range." >&2; exit 1
fi
mkdir -p cache
python3 graphics.py
g++ -std=c++17 -mavx2 -mfma -O3 -ffast-math -fopenmp-simd -DWIDTH=$W film.cpp -o cache/film$W
start=$(awk -v a=$FIRST 'BEGIN{printf "%.9f",a/24}')
duration=$(awk -v a=$FIRST -v b=$LAST 'BEGIN{printf "%.9f",(b-a)/24}')
# For exact CBR and a gapless tail use FDK when available.
sound=(-ss "$start" -i "$AUDIO")
audio_opts=(-af "apad=whole_dur=$duration" -ar 44100 -ac 2 -c:a aac -b:a 320k)
if command -v fdkaac >/dev/null && (( FIRST == 0 )); then
 tmpaudio=$(mktemp -p cache score.XXXXXXXX.m4a)
 trap 'rm -f -- "$tmpaudio"' EXIT
 ffmpeg -v error -i "$AUDIO" -vn -af "apad=whole_dur=$duration" -t "$duration" -ar 44100 -ac 2 -f s16le - | fdkaac -S -R -b 320000 -G 1 -o "$tmpaudio" -
 sound=(-i "$tmpaudio")
 audio_opts=(-c:a copy)
fi
cache/film$W "$FIRST" "$LAST" | ffmpeg -v warning -nostdin -hide_banner -f rawvideo -pix_fmt yuv420p -s "${W}x${H}" -r 24 -i pipe:0 \
 "${sound[@]}" -map 0:v:0 -map 1:a:0 -map_metadata -1 -t "$duration" \
 -c:v libx264 -threads "${THREADS:-3}" -preset ultrafast -g 96 -keyint_min 24 -pix_fmt yuv420p \
 -b:v "${B}k" -minrate "${B}k" -maxrate "${B}k" -bufsize "$((2*B))k" \
 -x264-params 'nal-hrd=cbr:force-cfr=1:subme=2:aq-mode=1:aq-strength=0.65:cabac=1:8x8dct=1:deblock=-1,-1:scenecut=35' \
 -color_range tv -colorspace bt709 -color_trc bt709 -color_primaries bt709 \
 "${audio_opts[@]}" \
 -metadata title='爱错 · 爱的代价' -movflags +faststart -n "$OUT"

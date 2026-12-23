#!/usr/bin/env bash
# Invoked by make. The local audio and any optional subtitle file stay private.
set -euo pipefail
W=${1:?need width}
mode=${2:?sound or silent}
case "$W" in
  1280) B=5500 ;;
  1920) B=11000 ;;
  2560) B=19000 ;;
  3840) B=40000 ;;
  *) echo "Choose W=1280, 1920, 2560 or 3840" >&2; exit 2 ;;
esac
H=$((W*9/16))
OUT="build/QiLiXiang-Studio-${H}p-${mode}.mp4"
if [[ -e "$OUT" ]]; then echo "Move $OUT before rendering again" >&2; exit 1; fi
args=(-an)
if [[ "$mode" == sound ]]; then
  test -f "$AUDIO" || { echo 'Set AUDIO to a local track' >&2; exit 2; }
  samples=$(ffmpeg -v error -nostdin -i "$AUDIO" -map 0:a:0 -ac 1 -ar 44100 -f s16le - | wc -c)
  if (( samples < 26386500 || samples > 26392380 )); then
    echo "Expected decoded length near 299.2 s. Check the edition." >&2; exit 2
  fi
  if command -v fdkaac >/dev/null; then
    tmp=$(mktemp -p build track.XXXXXXXX.m4a)
    trap 'rm -f -- "$tmp"' EXIT
    ffmpeg -v error -nostdin -i "$AUDIO" -map 0:a:0 -af apad=whole_dur=299.2 -t 299.2 -ar 44100 -ac 2 -f s16le - | fdkaac -S -R -b 320000 -G 1 -o "$tmp" -
    args=(-i "$tmp" -map 0:v:0 -map 1:a:0 -c:a copy)
  else
    args=(-i "$AUDIO" -map 0:v:0 -map 1:a:0 -af apad=whole_dur=299.2 -ar 44100 -ac 2 -c:a aac -b:a 320k)
  fi
  if [[ -n "${SUBTITLES:-}" ]]; then
    args=( "${args[@]:0:2}" -i "$SUBTITLES" "${args[@]:2}" -map 2:s:0 -c:s mov_text -metadata:s:s:0 language=zho -disposition:s:0 0 )
  fi
elif [[ "$mode" != silent ]]; then exit 2; fi
"build/film-$W" 0 8976 | ffmpeg -v warning -nostdin -hide_banner -stats_period 20 -stats \
  -f rawvideo -pix_fmt yuv420p -s "${W}x${H}" -r 30 -i pipe:0 "${args[@]}" -map_metadata -1 -t 299.2 \
  -c:v libx264 -threads 3 -preset ultrafast -g 120 -keyint_min 30 -pix_fmt yuv420p \
  -b:v "${B}k" -minrate "${B}k" -maxrate "${B}k" -bufsize "$((B*2))k" \
  -x264-params 'nal-hrd=cbr:force-cfr=1:subme=2:aq-mode=1:aq-strength=0.65:cabac=1:8x8dct=1:deblock=-1,-1:scenecut=35' \
  -color_range tv -colorspace bt709 -color_trc bt709 -color_primaries bt709 \
  -metadata title='七里香 · 录音室版' -movflags +faststart -n "$OUT"
check=()
if [[ "$mode" == silent ]]; then check=(--silent); fi
python3 tools/inspect_movie.py "$OUT" "${check[@]}"

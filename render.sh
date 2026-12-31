#!/usr/bin/env bash
# ASCII Bloom - run from a terminal, using bash.
set -euo pipefail
cd "$(dirname "$0")"
mode="${1:-render}"
case "$mode" in
  check|preview|render|silent) ;;
  *) echo "Usage: bash render.sh [check|preview|render|silent]" >&2; exit 2 ;;
esac

fail() { echo "Error: $*" >&2; exit 1; }
compiler="${CXX:-c++}"
command -v "$compiler" >/dev/null || fail "Install a C++17 compiler. See page 2."
command -v ffmpeg >/dev/null || fail "Install FFmpeg. See page 2."
encoders="$(ffmpeg -hide_banner -encoders 2>/dev/null)"
[[ "$encoders" == *" libx264 "* ]] || fail "Install FFmpeg with libx264 support."
for file in assets/atlas.raw assets/code.raw src/garden.cpp src/settings.h src/finish.h src/wings.h; do
  [[ -s "$file" ]] || fail "Missing $file. Extract the complete package."
done
mkdir -p build output
echo "Compiling the renderer..."
"$compiler" -O3 -ffast-math -std=c++17 src/garden.cpp -o build/bloom
if [[ "$mode" == check ]]; then
  echo "Compiler, FFmpeg and assets are ready."
  exit 0
fi
# The executable reads its two raw text resources from the assets directory.
frames() { (cd assets && ../build/bloom "$@"); }
input=(-hide_banner -loglevel error -n -f rawvideo -pixel_format rgb24 -video_size 1080x1920 -framerate 60 -i pipe:0)
base="output/Bloom-$(date +%Y%m%d-%H%M%S)"
if [[ "$mode" == preview ]]; then
  frames 852 853 | ffmpeg "${input[@]}" -frames:v 1 -update 1 "$base.png"
  echo "Saved $base.png"
  exit 0
fi
sound=(-an)
common=(-c:v libx264 -preset veryfast -threads 2 -g 120 -color_primaries bt709 -colorspace bt709 -color_trc bt709 -t 40 -movflags +faststart)
# Both resolutions share the same stream of 2400 procedurally rendered frames.
frames | ffmpeg "${input[@]}" \
  -filter_complex_threads 1 -filter_complex '[0:v]split=2[a][b];[a]scale=out_color_matrix=bt709:flags=accurate_rnd+full_chroma_int,format=yuv420p[v];[b]scale=720:1280:out_color_matrix=bt709:flags=lanczos,format=yuv420p[m]' \
  -map '[v]' "${sound[@]}" "${common[@]}" -crf 15 -maxrate 15900k -bufsize 21400k "$base-1080p.mp4" \
  -map '[m]' "${sound[@]}" "${common[@]}" -crf 19 -maxrate 4300k -bufsize 6000k "$base-720p.mp4"
echo "Saved $base-1080p.mp4 and $base-720p.mp4"

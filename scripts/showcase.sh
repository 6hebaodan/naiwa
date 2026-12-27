#!/usr/bin/env bash
# Build a silent sample and a short looping montage from locally rendered files.
set -euo pipefail
cd -- "$(dirname -- "$0")/.."
out=campuses/ncepu
source_video=output/NCEPU_Gate_Mobile.mp4
if [[ ! -s "$source_video" || ! -s output/preview.jpg ]]; then
    echo "Run bash render.sh preview and bash render.sh mobile first." >&2
    exit 1
fi
mkdir -p build
scratch=$(mktemp -d build/demo.XXXXXXXX)
trap 'rm -rf -- "$scratch"' EXIT
ffmpeg -v error -nostdin -i "$source_video" -map 0:v:0 -an -sn -dn \
    -map_metadata -1 -c:v copy -movflags +faststart "$scratch/dance.mp4"
ffmpeg -v error -nostdin -i "$scratch/dance.mp4" -an -filter_complex_threads 3 \
    -filter_complex "[0:v]select='between(n,9,86)+between(n,158,181)+between(n,370,425)+between(n,565,606)+between(n,683,745)',setpts=N/(30*TB),fps=15,scale=360:480:flags=lanczos,split[a][b];[a]palettegen=stats_mode=full:reserve_transparent=1[p];[b][p]paletteuse=dither=bayer:bayer_scale=3:diff_mode=rectangle[out]" \
    -map '[out]' -loop 0 "$scratch/preview.gif"
cp output/preview.jpg "$scratch/storyboard.jpg"
mv "$scratch"/{dance.mp4,preview.gif,storyboard.jpg} "$out/"

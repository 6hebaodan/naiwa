#!/usr/bin/env bash
set -euo pipefail
cd -- "$(dirname -- "$0")"
target="${1:-preview}"
workers="${WORKERS:-6}"
aa="${AA:-2}"
audio="${AUDIO:-}"
if [[ -z "$audio" && -f local/audio.m4a ]]; then audio=local/audio.m4a; fi
if [[ "$audio" == none ]]; then audio=""; fi
if [[ -n "$audio" && ! -f "$audio" ]]; then echo "Missing audio source $audio" >&2; exit 1; fi
mkdir -p build output
if command -v magick >/dev/null 2>&1; then decoder=magick; else decoder=convert; fi
size=$("$decoder" campuses/ncepu/gate.webp -format '%wx%h' info:)
if [[ "$size" != 1152x1536 ]]; then echo "The gate photo must be 1152x1536." >&2; exit 1; fi
"$decoder" campuses/ncepu/gate.webp -depth 8 rgb:build/gate.raw
[[ $(wc -c < build/gate.raw) -eq 5308416 ]] || exit 1
for source in src/*.cpp src/*.h campuses/ncepu/*.h render.sh; do
    if [[ ! -x build/naiwa || "$source" -nt build/naiwa ]]; then
        "${CXX:-g++}" -std=c++17 -Ofast -march=native -fopenmp src/scene.cpp -o build/naiwa
        break
    fi
done
raw=( -v error -nostdin -y -filter_threads 2 -f rawvideo -pix_fmt rgb24 -video_size 1152x1536 )
colors=( -colorspace bt709 -color_trc bt709 -color_primaries bt709 )
master=output/NCEPU_Gate_60fps.mp4
mobile=output/NCEPU_Gate_Mobile.mp4
classic=output/NCEPU_Gate_Classic.mp4

preview() {
    ./build/naiwa coat "$workers" "$aa" 20 82 171 413 577 697 |
        ffmpeg "${raw[@]}" -i - -vf 'scale=384:512:flags=lanczos,tile=3x2:padding=3:color=white' \
        -frames:v 1 -q:v 2 output/preview.jpg
}
movie() {
    local outfit="$1" fps="$2" out="$3"
    local soundtrack=(-map 0:v:0 -an)
    if [[ -n "$audio" ]]; then
        soundtrack=(-i "$audio" -map 0:v:0 -map 1:a:0 -c:a copy -t 24.866667)
    fi
    echo "Rendering $out" >&2
    ./build/naiwa "$outfit" "$workers" "$aa" "${fps}fps" |
        ffmpeg "${raw[@]}" -framerate "$fps" -i - "${soundtrack[@]}" -map_metadata -1 \
        -vf 'scale=iw:ih:flags=accurate_rnd+full_chroma_int+full_chroma_inp:out_color_matrix=bt709:out_range=tv,format=yuv420p,setsar=1' \
        -c:v libx264 -preset veryfast -profile:v high -crf 14.8 -threads 4 "${colors[@]}" \
        -g "$((fps * 3))" -movflags +faststart "build/${out##*/}"
    mv "build/${out##*/}" "$out"
}
make_mobile() {
    if [[ ! -f "$master" ]]; then movie coat 60 "$master"; fi
    echo "Transcoding $mobile" >&2
    ffmpeg -v error -nostdin -y -threads 3 -filter_threads 2 -i "$master" \
        -map 0:v:0 -map '0:a:0?' -map_metadata -1 -c:a copy \
        -vf 'select=not(mod(n\,2)),setpts=N/(30*TB),scale=720:960:flags=lanczos,format=yuv420p,setsar=1' \
        -r 30 -fps_mode cfr -c:v libx264 -crf 19 -preset fast -threads 4 -profile:v high -level 3.1 \
        "${colors[@]}" -movflags +faststart "build/${mobile##*/}"
    mv "build/${mobile##*/}" "$mobile"
}
case "$target" in
    preview) preview ;;
    main) movie coat 60 "$master" ;;
    classic) movie plain 30 "$classic" ;;
    mobile) make_mobile ;;
    all) movie coat 60 "$master"; make_mobile; movie plain 30 "$classic" ;;
    *) echo 'Usage: bash render.sh [preview|main|classic|mobile|all]' >&2; exit 2 ;;
esac

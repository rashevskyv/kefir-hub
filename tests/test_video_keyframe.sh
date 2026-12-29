#!/bin/sh
# sphaira/source/video/video_keyframe.hpp on real files. Needs ffmpeg and its headers, else it is skipped.
set -e
if ! command -v ffmpeg > /dev/null || ! pkg-config --exists libavformat libavcodec libavutil 2> /dev/null; then
    echo "skip  video_keyframe: no ffmpeg or no libavformat headers here"
    exit 0
fi
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
clip() {
    out="$1"; shift
    ffmpeg -nostdin -v error -y -f lavfi -i testsrc2=s=320x180:r=25:d=60 -f lavfi -i sine=d=60 -g 250 "$@" "$tmp/$out"
}
clip a.ts -c:v libx264 -preset ultrafast -keyint_min 250 -sc_threshold 0 -bf 2 -c:a aac &
clip a.m2ts -c:v libx264 -preset ultrafast -keyint_min 250 -sc_threshold 0 -c:a ac3 &
clip a.mpg -c:v mpeg2video -sc_threshold 1000000000 -bf 2 -c:a mp2 &
clip a.vob -c:v mpeg2video -sc_threshold 1000000000 -c:a ac3 -f vob &
wait
# shellcheck disable=SC2046
g++ -std=c++20 -Wall -Wextra -Werror tests/video_keyframe_check.cpp $(pkg-config --cflags --libs libavformat libavcodec libavutil) -o "$tmp/check"
"$tmp/check" "$tmp/a.ts" "$tmp/a.m2ts" "$tmp/a.mpg" "$tmp/a.vob"

#!/bin/sh
# sphaira/source/video/video_still.hpp on real files. Needs ffmpeg and its headers, else it is skipped.
set -e
if ! command -v ffmpeg > /dev/null || ! pkg-config --exists libavformat libavcodec libavutil libswscale 2> /dev/null; then
    echo "skip  video_still: no ffmpeg or no FFmpeg headers here"
    exit 0
fi
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
# shellcheck disable=SC2046
g++ -std=c++20 -Wall -Wextra -Werror tests/video_still_check.cpp $(pkg-config --cflags --libs libavformat libavcodec libavutil libswscale) -o "$tmp/check" &
build=$!
cd "$tmp"
ff() { ffmpeg -nostdin -v error -y "$@"; }
# red up to 3 s, green up to 30 s, blue up to 60 s
film='color=red:s=320x180:r=25:d=3[a];color=lime:s=320x180:r=25:d=27[b];color=blue:s=320x180:r=25:d=30[c];[a][b][c]concat=n=3'
x264='-c:v libx264 -preset ultrafast -pix_fmt yuv420p'
# shellcheck disable=SC2086
{
    ff -f lavfi -i "$film" $x264 -g 100000 -sc_threshold 0 -bf 2 one_key.mp4 &
    ff -f lavfi -i "$film" $x264 -g 50 -bf 2 keys.mkv &
    ff -f lavfi -i "$film" $x264 -g 50 -bf 2 keys.ts &
    # left half red, right half blue
    ff -f lavfi -i 'color=red:s=160x180:r=25:d=2[a];color=blue:s=160x180:r=25:d=2[b];[a][b]hstack' $x264 halves.mp4 &
    ff -f lavfi -i 'color=red:s=320x180:r=25:d=2,setsar=2' $x264 wide.mp4 &
    ff -f lavfi -i 'color=red:s=640x400' -frames:v 1 cover.png &
    ff -f lavfi -i 'sine=d=2' plain.wav &
}
wait
ff -display_rotation:v:0 90 -i halves.mp4 -c copy turned.mp4
ff -i plain.wav -i cover.png -map 0:a -map 1:v -c:v copy -c:a libmp3lame -disposition:v attached_pic song.mp3
ff -i plain.wav -i cover.png -map 0:a -map 1:v -c:v copy -c:a flac -disposition:v attached_pic song.flac
ff -i plain.wav -i cover.png -map 0:a -map 1:v -c:v mjpeg -c:a aac -disposition:v attached_pic song.m4a
ff -i keys.mkv -c copy -attach cover.png -metadata:s:t mimetype=image/png -metadata:s:t filename=cover.png covered.mkv
echo "not a film" > broken.mp4
wait "$build" 2> /dev/null || true
./check "$tmp"

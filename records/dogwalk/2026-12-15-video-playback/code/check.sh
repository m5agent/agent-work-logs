#!/bin/bash
set -euo pipefail
m=$1
out=$2
mkdir -p "$out"
ffprobe -v error -show_entries 'format=duration,size,start_time:stream=codec_name,width,height,pix_fmt,r_frame_rate,sample_rate,color_space,color_transfer,color_primaries,channels,duration,nb_frames' -of json "$m" > "$out/probe.json"
ffmpeg -nostdin -v error -xerror -i "$m" -map 0:v -map 0:a -f null -
ffmpeg -nostdin -nostats -hide_banner -i "$m" -vn -af 'ebur128=peak=true:framelog=verbose' -f null - 2>&1 | grep -E '^ +((I|LRA):|Peak:)' > "$out/loudness.txt"
ffmpeg -nostdin -v error -i "$m" -an -vf 'scale=90:160:flags=area,format=gray' -pix_fmt gray -f rawvideo - | python3 "$(dirname "$0")/frames.py" "$out/probe.json" "$m" > "$out/frames.json"
node "$(dirname "$0")/play.cjs" "$m" > "$out/playback.json"

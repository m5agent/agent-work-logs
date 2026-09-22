#!/bin/zsh
set -e
# soft synth pad: Am - F - C - G, 4 x 13.33s = 53.33s
make_chord () {
  local out="$1"; shift
  local d="$1"; shift
  local ins=()
  local fc=""
  local n=0
  for f in "$@"; do
    ins+=(-f lavfi -i "sine=frequency=${f}:duration=${d}")
    fc="${fc}[${n}]"
    n=$((n+1))
  done
  fc="${fc}amix=inputs=${n}:normalize=1,volume=0.5,lowpass=f=1400,tremolo=f=0.17:d=0.35,aecho=0.8:0.85:70|160:0.28|0.18,afade=t=in:d=1.4,afade=t=out:st=$(python3 -c "print(${d}-1.6)"):d=1.6"
  ffmpeg -y -hide_banner -loglevel error "${ins[@]}" -filter_complex "$fc" -ar 48000 -ac 2 "$out"
}
make_chord bgm_c1.wav 13.35 220.00 261.63 329.63   # Am
make_chord bgm_c2.wav 13.35 174.61 220.00 261.63   # F
make_chord bgm_c3.wav 13.35 261.63 329.63 392.00   # C
make_chord bgm_c4.wav 13.35 196.00 246.94 293.66   # G
printf "file '%s'\n" bgm_c1.wav bgm_c2.wav bgm_c3.wav bgm_c4.wav > bgm_list.txt
ffmpeg -y -hide_banner -loglevel error -f concat -safe 0 -i bgm_list.txt -c copy bgm.wav
# duck the bed under the narration
ffmpeg -y -hide_banner -loglevel error -i audio/narration.wav -i bgm.wav -filter_complex \
 "[1]volume=0.16[bg];[bg][0]sidechaincompress=threshold=0.02:ratio=12:attack=15:release=600[duck];[0][duck]amix=inputs=2:normalize=0:duration=longest,alimiter=limit=0.95[out]" \
 -map "[out]" -ar 48000 -ac 2 audio/soundtrack.wav
ffprobe -v error -show_entries format=duration -of default=nw=1:nk=1 audio/soundtrack.wav

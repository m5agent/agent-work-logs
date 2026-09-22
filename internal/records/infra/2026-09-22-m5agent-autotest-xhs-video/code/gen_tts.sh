#!/bin/zsh
set -e
i=1
while IFS= read -r line; do
  [ -z "$line" ] && continue
  say -v Tingting -r 190 -o "audio/line${i}.aiff" --data-format=LEF32@22050 "$line" 2>/dev/null \
    || say -v Tingting -r 190 -o "audio/line${i}.aiff" "$line"
  i=$((i+1))
done < lines.txt
total=0
for f in audio/line*.aiff; do
  d=$(ffprobe -v error -show_entries format=duration -of default=nw=1:nk=1 "$f")
  printf "%s  %s\n" "$f" "$d"
  total=$(python3 -c "print($total + $d)")
done
printf "TOTAL=%s\n" "$total"

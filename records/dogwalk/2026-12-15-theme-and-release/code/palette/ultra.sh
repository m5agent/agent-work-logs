#!/bin/bash
set -euo pipefail
repo=$(cd "$1" && pwd)
here=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$2"; out=$(cd "$2" && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cd "$tmp"
cp "$here/../../evidence/palette/"{奶茶,敦煌,prompt}.txt .
python3 - "$here" <<'PY'
from pathlib import Path
import sys
s=(Path(sys.argv[1])/'Render.swift').read_text()
s=s.replace('        let prompt =','        settings.uiLayout.theme = .ultraNight\n        let prompt =')
s=s.replace('Text("遛狗、定位与设备").foregroundStyle(palette.primaryText)','Text("遛狗、定位与设备").foregroundStyle(palette.secondaryText)').replace('Text("文字与背景").foregroundStyle(palette.primaryText)','Text("文字与背景").foregroundStyle(palette.secondaryText)')
s=s.replace('["薄荷","赛博","奶茶","星空","樱花","敦煌","森林","极夜"]','["奶茶","敦煌"]')
Path('ultra.swift').write_text(s)
PY
git -C "$repo" show 21b17b198afb0e4e84aa137708b7b618ef1c9213:DogWalk/Theme/DogWalkTheme.swift > baseTheme.swift
swift build --package-path "$repo/Packages/DogWalkCore" >/dev/null
pkg="$repo/Packages/DogWalkCore/.build/debug"
for stage in before after; do
 if test "$stage" = before; then theme=baseTheme.swift; else theme="$repo/DogWalk/Theme/DogWalkTheme.swift"; fi
 swiftc -parse-as-library -swift-version 5 -I "$pkg/Modules" "$pkg"/DogWalkCore.build/*.swift.o "$repo/DogWalk/Services/AppSettingsStore.swift" "$repo/DogWalk/Theme/DogWalkSurfaces.swift" "$theme" ultra.swift -o test-night
 ./test-night "$tmp"
 cp 奶茶.png "$out/ultra-$stage.png"
done

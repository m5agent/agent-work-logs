#!/bin/bash
set -euo pipefail
repo="$(cd "$1" && pwd)"
here="$(cd "$(dirname "$0")" && pwd)"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
cd "$repo"
src=DogWalk/Models/SwiftDataModels.swift
git show 91ca0501f75447b48c494fce29c1370b23c7f452:"$src" > "$tmp/before.swift"
cp "$src" "$tmp/after.swift"
mkdir -p "$tmp/existing" "$tmp/fresh"
for label in before after; do
    python3 - "$tmp" "$here" "$label" <<'PY'
from pathlib import Path
import sys
tmp,here,label = Path(sys.argv[1]), Path(sys.argv[2]), sys.argv[3]
src=(tmp/f"{label}.swift").read_text()
method=src[src.index("    private static func excludeFromBackup("):].split("\n    }\n",1)[0]+"\n    }"
assert "@Attribute(.externalStorage) var encodedRouteData: Data" in src
assert src.count("excludeFromBackup(localHealthURL)")==2 and "excludeFromBackup(fallbackHealthURL)" in src
wrapper="enum Probe {\n"+method+"\n    static func run(_ url: URL) { excludeFromBackup(url) }\n}"
(tmp/"main.swift").write_text((here/"storage.swift").read_text().replace("// EXACT_HELPER",wrapper))
PY
    swiftc "$tmp/main.swift" -o "$tmp/$label"
done
"$tmp/before" "$tmp/existing" before 0
"$tmp/after" "$tmp/existing" upgrade 1
"$tmp/after" "$tmp/existing" reopen 2
"$tmp/after" "$tmp/fresh" firstWrite 0
"$tmp/after" "$tmp/fresh" restart 1

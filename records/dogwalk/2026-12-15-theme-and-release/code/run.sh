#!/bin/bash
# macOS 26, Command Line Tools, Apple Silicon, Node.js + Playwright and Chrome.
# Input is a DogWalk git checkout with the 91ca050 base in its history.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
app=$(cd "$1" && pwd)
mkdir -p "$2"
out=$(cd "$2" && pwd)
base=91ca0501f75447b48c494fce29c1370b23c7f452
mkdir -p "$out/palette"
cp "$here/../evidence/palette/"*.txt "$out/palette/"
bash "$here/test-core.sh" "$app"
(cd "$app/tools/dogwalk-mcp"; PYTHONDONTWRITEBYTECODE=1 python3 -m unittest -v test_dogwalk_mcp.py)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
git -C "$app" archive "$base" Packages/DogWalkCore | tar -xf - -C "$tmp"
bash "$here/parser/run.sh" "$tmp"
bash "$here/parser/run.sh" "$app"
bash "$here/palette/verify.sh" "$app" "$out/palette"
bash "$here/import-ui/verify.sh" "$app" "$out/import-ui"
bash "$here/watch/verify.sh" "$app" "$out/watch"
for test in status storage footprint transfer; do
  bash "$here/review/verify-$test.sh" "$app"
done
bash "$here/weather.sh" "$app"
python3 "$here/review/metadata.py" "$app"
node "$here/review/mobile.cjs" "$app"
bash "$here/guide.sh" "$app" "$out/web"
python3 "$here/inventory.py" "$app"
bash "$here/palette/matrix.sh" "$app" "$out/palette" > "$out/contrast.csv"
python3 "$here/palette/CheckContrast.py" "$out/contrast.csv"
bash "$here/palette/ultra.sh" "$app" "$out"

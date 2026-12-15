#!/bin/bash
set -euo pipefail
repo=$(cd "$1" && pwd)
mkdir -p "$2"
out=$(cd "$2" && pwd)
here=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$out/core" "$out/share"
cp "$here"/core/* "$out/core/"
cp "$here"/share/* "$out/share/"
bash "$out/core/test.sh" "$repo" >"$out/swift.log" 2>&1
tail -1 "$out/swift.log"
export DS_BUILD="$out/core/swift-build/debug" SHARE_BUILD="$out/core/swift-build" IMPORT_CHECK_SCRATCH="$out/core/swift-build"
(cd "$repo/tools/dogwalk-mcp" && python3 -B -m unittest -v) >"$out/python.log" 2>&1
tail -1 "$out/python.log"
bash "$here/mcp.sh" "$repo" | tee "$out/mcp.log"
for round in 1 2; do
 bash "$out/core/model.sh" "$here/../evidence/models/round-$round" | tee "$out/round-$round.log"
done
mkdir -p "$out/cases"
cp "$here"/../evidence/models/round-3/*.txt "$out/cases/"
echo 'No design returned' > "$out/cases/赛博.txt"
rc=0
bash "$out/core/model.sh" "$out/cases" > "$out/round-3.log" || rc=$?
test "$rc" = 1 && grep -q '^FAIL 赛博' "$out/round-3.log" || exit 1
grep '^TOTAL 4 /5 failed 1 missing 0' "$out/round-3.log"
bash "$here/dashboard.sh" "$repo" "$out/dashboard" | tee "$out/dashboard.log"
bash "$here/import/verify.sh" "$repo" "$out/import" >"$out/import.log"
grep '^PASS' "$out/import.log"
bash "$out/share/build.sh" "$repo" | tee "$out/share.log"
python3 "$here/metadata.py" "$repo" > "$out/metadata.log"
node "$here/guide/support.cjs" "$repo" | tee "$out/support.log"
bash "$here/guide/guide.sh" "$repo" "$out/site" | tee "$out/web.log"

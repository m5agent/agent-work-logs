#!/bin/sh
# Rebuild the v3 patch state and the corrected post-patch state from the
# public upstream tree and the retained v3 patch (7aa3c670...).
#
# Usage: ./repro.sh <workdir>
# Requires: git, GNU patch, python3.
set -eu

WORK=${1:?usage: repro.sh <workdir>}
BASE=4f7aeee9fc103ebb03d22cac476bb191ecfb321e
HERE=$(cd "$(dirname "$0")" && pwd)
PATCH="$HERE/../patches/0002-m5ioe1-iio-share-parent-state.patch"

mkdir -p "$WORK"
cd "$WORK"
[ -d repo ] || git clone -q https://github.com/m5stack/m5stack-linux-dtoverlays.git repo
cd repo
git checkout -q "$BASE"
sha256sum modules/m5ioe1-1.0/m5ioe1.c

# 1. retained v3 patch at its intended location (GNU patch uses the line number)
rm -rf ../gnu
mkdir -p ../gnu/modules/m5ioe1-1.0
cp modules/m5ioe1-1.0/m5ioe1.c ../gnu/modules/m5ioe1-1.0/
(cd ../gnu && patch -p1 -s < "$PATCH")
sha256sum ../gnu/modules/m5ioe1-1.0/m5ioe1.c

# 2. corrected state: move the blank line from after the VREF macro to before it.
#    (The corrected patch is a whitespace-only delta of the retained v3 patch.)
python3 - "$HERE" <<'PY'
import hashlib, sys
here = sys.argv[1]
raw = open('../gnu/modules/m5ioe1-1.0/m5ioe1.c', 'rb').read()
lines = raw.split(b'\n')
start = next(i for i, l in enumerate(lines) if l.startswith(b'#define M5IOE1_VREF_CHANNEL'))
block = lines[start:start + 8]          # 7 code lines + trailing blank
assert block[-1] == b''
rest = lines[:start] + lines[start + 8:]
new = rest[:start + 1] + block + rest[start + 1:]
out = b'\n'.join(new)
open('../corrected.c', 'wb').write(out)
h = hashlib.sha256(out).hexdigest()
print(h)
assert h == '2c3e9b438b762887505097322e5d22dd0658466c44e129b0abc6059bc5b1bd96', h
PY

# 3. context-anchored diff of that state, applied to a clean base with git apply
rm -rf ../apply
git init -q ../apply
mkdir -p ../apply/modules/m5ioe1-1.0
cp modules/m5ioe1-1.0/m5ioe1.c ../apply/modules/m5ioe1-1.0/
(cd ../apply && git add -A && git -c user.email=a@b -c user.name=t commit -qm base)
cp ../corrected.c ../apply/modules/m5ioe1-1.0/m5ioe1.c
(cd ../apply && git diff -U3 > "$HERE/../patches/0002-corrected-reconstructed.patch")

rm -rf ../check
git init -q ../check
mkdir -p ../check/modules/m5ioe1-1.0
cp modules/m5ioe1-1.0/m5ioe1.c ../check/modules/m5ioe1-1.0/
(cd ../check && git apply --check "$HERE/../patches/0002-corrected-reconstructed.patch")
(cd ../check && git apply "$HERE/../patches/0002-corrected-reconstructed.patch" && sha256sum modules/m5ioe1-1.0/m5ioe1.c)
grep -n "define M5IOE1_VREF_CHANNEL" ../check/modules/m5ioe1-1.0/m5ioe1.c

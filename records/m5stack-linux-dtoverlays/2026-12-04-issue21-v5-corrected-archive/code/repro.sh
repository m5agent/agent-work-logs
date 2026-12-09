#!/usr/bin/env bash
# Reproduce the 2026-12-04 #21 recheck: re-uploaded archive + 0002/0003 patch chain.
# Usage: code/repro.sh <workdir>
set -euo pipefail

WORK=${1:?usage: repro.sh <workdir>}
mkdir -p "$WORK"
cd "$WORK"

ZIP_URL=https://github.com/user-attachments/files/35853535/m5ioe1-issue21-v3-corrected-20261203.zip
P2_URL=https://github.com/user-attachments/files/35853553/0002-m5ioe1-iio-share-parent-state.patch
P3_URL=https://github.com/user-attachments/files/35853555/0003-m5ioe1-pwm-hold-inactive-level.patch

echo "== fetch attachments"
curl -fsSL -o archive.zip "$ZIP_URL"
curl -fsSL -o 0002.patch "$P2_URL"
curl -fsSL -o 0003.patch "$P3_URL"
shasum -a 256 archive.zip 0002.patch 0003.patch

echo "== unpack (entries use backslash path separators)"
rm -rf ex && mkdir ex
python3 - <<'PY'
import os, zipfile
z = zipfile.ZipFile('archive.zip')
for i in z.infolist():
    if i.is_dir():
        continue
    name = i.filename.replace('\\', '/')
    rel = name.split('/', 1)[1] if '/' in name else name
    out = os.path.join('ex', rel)
    os.makedirs(os.path.dirname(out), exist_ok=True)
    open(out, 'wb').write(z.read(i))
PY

echo "== verify the archive manifest"
python3 - <<'PY'
import hashlib, re
readme = open('ex/README.md').read()
rows = re.findall(r'\| `([^`]+)` \| `([0-9a-f]{64})` \|', readme)
bad = [f for f, h in rows if hashlib.sha256(open('ex/' + f, 'rb').read()).hexdigest() != h]
print(f"{len(rows) - len(bad)}/{len(rows)} manifest hashes match")
assert not bad, bad
PY

echo "== replay the chain on the pinned source"
rm -rf repo && mkdir -p repo/modules/m5ioe1-1.0
cp ex/source/m5ioe1-upstream.c repo/modules/m5ioe1-1.0/m5ioe1.c
cd repo
git init -q .
git add -A
git -c user.email=repro@local -c user.name=repro commit -qm base
echo "base blob $(git hash-object modules/m5ioe1-1.0/m5ioe1.c)  # patch 0002 index: c2fd957"
git apply ../0002.patch
echo "after 0002 blob $(git hash-object modules/m5ioe1-1.0/m5ioe1.c)  # patch 0002 index: 8f94b34"
shasum -a 256 modules/m5ioe1-1.0/m5ioe1.c   # expect 2c3e9b43...
grep -n 'define M5IOE1_VREF_CHANNEL' modules/m5ioe1-1.0/m5ioe1.c  # expect :837
git apply ../0003.patch
shasum -a 256 modules/m5ioe1-1.0/m5ioe1.c   # expect c95cb713...
[ "$(grep -c '^@@' ../0003.patch)" = 1 ]

echo "== module artifact"
file ../ex/build/m5ioe1-corrected-v3-w1.ko
strings -a ../ex/build/m5ioe1-corrected-v3-w1.ko | grep -E '^srcversion=|^vermagic='
objdump -d --triple=aarch64 --disassemble-symbols=m5ioe1_pwm_apply \
  ../ex/build/m5ioe1-corrected-v3-w1.ko | sed -n '/2f8:/,/334:/p'

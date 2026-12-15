#!/bin/bash
# From the record, pass a DogWalk checkout, scratch output and Node modules containing sharp and Playwright.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
repo=$(cd "$1" && pwd)
mkdir -p "$2/raw/iphone-63"
out=$(cd "$2" && pwd)
for key in dogs stats theme import; do
 case "$key" in dogs) n=01;; stats) n=02;; theme) n=03;; import) n=04;; esac
 cp "$here/../evidence/final-phone/$key.png" "$out/raw/iphone-63/$n.png"
done
node "$repo/tools/store-artwork/render.mjs" --devices iphone-63 --config "$here/candidate-titles.json" --raw-dir "$out/raw" --modules-dir "$3" --output-dir "$out/candidate"
python3 - "$out/candidate" <<'PY'
from pathlib import Path
import sys,json,hashlib,struct
base=Path(sys.argv[1])
file=base/'manifest.json'
data=json.loads(file.read_text())
assert data['count']==4
for r in data['artwork']:
 p='iphone-63/'+Path(r['output']).name
 b=(base/p).read_bytes()
 assert hashlib.sha256(b).hexdigest()==r['sha256']
 assert struct.unpack('>IIBB',b[16:26])==(1206,2622,8,2)
 r['output']=p
data.pop('generatedAt',None)
data['note']='候选素材。使用 iPhone 模拟器、带狗去 21b17b1 演示数据与项目模板生成。未提交商店。'
file.write_text(json.dumps(data,ensure_ascii=False,indent=2)+'\n')
PY

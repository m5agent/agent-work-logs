import json,hashlib,struct,sys,collections
from pathlib import Path
root=Path(sys.argv[1])
manifest=json.loads((root/'docs/store-assets/screenshots/manifest.json').read_bytes())
dims=collections.Counter()
for a in manifest['artwork']:
    b=(root/a['output']).read_bytes()
    size=struct.unpack('>II',b[16:24])
    assert hashlib.sha256(b).hexdigest()==a['sha256'] and list(size)==a['pixels'] and b[25]==2
    dims[size]+=1
assert len(manifest['artwork'])==manifest['count']==15
print('PNG SHA-256 + IHDR:',dict(dims))

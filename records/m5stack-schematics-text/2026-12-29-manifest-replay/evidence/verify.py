import json,platform,hashlib
from pathlib import Path
from collections import Counter
def read(p):return json.loads(Path(p).read_text())
def proj(t):return read(Path(__file__).with_name('heads.json'))
def sha(f):return hashlib.sha256(f.read_bytes()).hexdigest()
out=proj('heads')
for name,h in out['files'].items():assert sha(Path(name))==h
products=read('state/product_manifest.json')['products']
active={x['product_id']for x in products}
assert len(active)==len(products)==len({x['output_filename'].casefold()for x in products})==550
extra={f.stem for f in Path('artifacts/facts').glob('*.json')}-active
assert len(extra)==2
a=[]
for v in products:
 k=v['product_id'];fn=v['output_filename']
 f=read('artifacts/facts/'+k+'.json')
 assert k==f['product']['product_id']
 d=read('reports/'+k+'-publish.json')['results'][0]
 assert d['status']=='valid'and not d['errors'] and d['sha256']==sha(Path('generated_docs')/fn)==sha(Path('zh_CN/schematic')/fn),k
 a.append(d['sha256'])
env=dict(arch=platform.machine(),os=platform.system(),python=platform.python_version())
out.update(env=env,matched_reports=len(a),unique=len(set(a)),manifest_absent=sorted(extra),ordered_sha256=hashlib.sha256('\n'.join(a).encode()).hexdigest())
print(json.dumps(out))

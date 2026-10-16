import concurrent.futures as cf, hashlib, json, subprocess, time
from pathlib import Path
root=Path('/Users/m5agent/Documents/Codex/2026-10-16/x')
out=root/'work/audit/root-agents-scan.json'
cache=root/'work/audit/raw/_agents'; cache.mkdir(parents=True,exist_ok=True)
projects=json.loads((root/'work/audit/projects.json').read_text())
HOST='gitlab.m5stack.com'
def check(p):
 pid=int(p['id']); cp=cache/f'{pid}.json'
 if cp.exists():
  try:return json.loads(cp.read_text())
  except Exception:pass
 rec={'id':pid,'path':p.get('path_with_namespace'),'kind':(p.get('namespace') or {}).get('kind'),'last_activity_at':p.get('last_activity_at'),'root_agents':None,'status':'unknown','error':''}
 for attempt in range(3):
  try:
   q=subprocess.run(['glab','api','--hostname',HOST,f'projects/{pid}/repository/tree?per_page=100&page=1'],text=True,capture_output=True,timeout=60)
   if q.returncode!=0:
    err=(q.stderr or q.stdout).strip()[:300]
    if '404' in err or 'empty' in err.lower():
     rec.update(root_agents=False,status='ok'); break
    raise RuntimeError(err)
   data=json.loads(q.stdout)
   names={x.get('name') for x in data if isinstance(x,dict)}
   rec.update(root_agents=('AGENTS.md' in names),status='ok'); break
  except Exception as e:
   rec['error']=str(e)[:300]
   if attempt<2:time.sleep(0.7*(attempt+1))
 cp.write_text(json.dumps(rec,ensure_ascii=False)); return rec
with cf.ThreadPoolExecutor(max_workers=8) as ex:
 rows=list(ex.map(check,projects))
out.write_text(json.dumps(rows,ensure_ascii=False,indent=2))
print('total',len(rows),'ok',sum(r['status']=='ok' for r in rows),'present',sum(r['root_agents'] is True for r in rows),'absent',sum(r['root_agents'] is False for r in rows),'unknown',sum(r['status']!='ok' for r in rows))
for k in ['user','group']:
 x=[r for r in rows if r['kind']==k]
 print(k,len(x),'present',sum(r['root_agents'] is True for r in x),'absent',sum(r['root_agents'] is False for r in x),'unknown',sum(r['status']!='ok' for r in x))

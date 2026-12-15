import sys,time,hashlib,urllib.request,concurrent.futures
from pathlib import Path
repo=Path(sys.argv[1])
files=['theme.html','theme.css','theme.js','index.html','styles.css','privacy.html','support.html','store-metadata.json','privacy-policy.md']
def check(f):
 for i in range(16):
  try:
   target='https://yuyun2000.github.io/dogwalk/'+f
   with urllib.request.urlopen(target+('?review=live-'+str(time.time_ns())+'-'+str(i) if i else ''),timeout=16) as r:
    b=r.read()
   if b==(repo/'docs'/f).read_bytes():
    print(f,len(b),hashlib.sha256(b).hexdigest(),flush=True);return True
  except Exception: pass
  time.sleep(7)
 print('Failed',f,flush=True)
 return False
with concurrent.futures.ThreadPoolExecutor(3) as pool:
 assert all(pool.map(check,files))

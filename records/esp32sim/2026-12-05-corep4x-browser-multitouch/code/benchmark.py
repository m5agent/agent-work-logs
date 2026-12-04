"""Replay the archived paired timing runs using two built esp32sim checkouts."""
import argparse
import hashlib
import json
import pathlib
import re
import statistics
import subprocess

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("candidate", type=pathlib.Path)
parser.add_argument("main", type=pathlib.Path)
parser.add_argument("roms", type=pathlib.Path)
options = parser.parse_args()
root = options.candidate.resolve()

fw=root/'web/wasm/fw'
names={'hello':'','c3-hello':'-c3','c6-hello':'-c6','pocket-tank':''}
for name,suffix in names.items():
    cfg=json.loads((fw/f'{name}.json').read_text())
    args=['--boot','rom','--flash-mb',str(cfg['flash_mb']),'--max-seconds','30','--no-dump']
    if not suffix: args.extend(['--board',cfg['board'],'--psram-mb',str(cfg['psram_mb'])])
    for key,path in cfg['files'].items():
        args.extend(['--'+key,str((options.roms.resolve() if key=='rom' else fw)/path)])
    for off,path in cfg.get('flash_at',{}).items(): args.extend(['--flash-at',f'{off}={fw/path}'])
    results={}
    for pair in range(10):
        order=(['base','candidate'] if pair%2==0 else ['candidate','base']) if pair<5 else ['base-first','base-second']
        for mode in order:
            tree=root if mode=='candidate' else options.main.resolve()
            p=subprocess.run(['nice','/usr/bin/time','-p',str(tree/'target/release'/('esp32sim'+suffix)),*args],capture_output=True,check=True,timeout=180)
            err=p.stderr.decode(errors='replace')
            row=[float(re.search(r'^user ([\d.]+)',err,re.M)[1]),sum(int(part.split()[-1]) for part in re.search(r'— (.+) insns in',err)[1].split(' + ')),hashlib.sha256(p.stdout).hexdigest()]
            print(name,pair,mode,*row,flush=True)
            results.setdefault(mode,[]).append(row)
    print('summary',name,{k:statistics.median(r[0] for r in v) for k,v in results.items()},'unique counts', sorted({r[1] for v in results.values() for r in v}),'unique console hashes',len({r[2] for v in results.values() for r in v}),flush=True)

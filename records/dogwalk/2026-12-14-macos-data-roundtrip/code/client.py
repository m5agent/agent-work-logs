import sys,subprocess,json,pathlib
root=pathlib.Path(sys.argv[2])
walks=[json.loads(p.read_bytes()) for p in (root/'walks').rglob('*.json')]
hk=next(w for w in walks if w['source']=='healthkit')
print('synthetic healthkit record in local folder: route points',len(hk.get('points',[])),'mean',hk.get('averageHeartRate'), 'workout ID present', bool(hk.get('hkWorkoutID')))
reqs=[("initialize",{"protocolVersion":"2024-11-05","capabilities":{},"clientInfo":{"name":"checks","version":"1"}}),("notifications/initialized",{}),("tools/list",{}),("tools/call",{"name":"get_stats","arguments":{"days":7}}),("tools/call",{"name":"propose_ui_layout","arguments":{"theme":"oatLatte"}})]
lines=[dict(jsonrpc="2.0",method=m,params=p,**({} if m.startswith('notifications/') else {'id':i})) for i,(m,p) in enumerate(reqs,1)]
out=subprocess.run([sys.executable,sys.argv[1],str(root)],input="".join(json.dumps(x)+"\n" for x in lines),text=True,check=True,capture_output=True,timeout=30)
resp={r['id']:r['result'] for r in map(json.loads,out.stdout.splitlines())}
stats=json.loads(resp[4]['content'][0]['text'])['totals']
proposals=[json.loads(p.read_bytes()) for p in (root/'inbox').glob('*.json')]
print('MCP stdio tools',len(resp[3]['tools']),'stats',stats,'inbox',len(proposals),'theme',proposals[0]['uiLayout']['theme'])
assert stats==dict(walks=2,activeMinutes=20,distanceKm=1,peeCount=0,poopCount=2)
assert len(proposals)==1 and proposals[0]['uiLayout']['theme']=='oatLatte'
single=next(w for w in walks if w['source']=='phone')
byID=sorted(w['id'] for w in walks)
calls=[('list_dogs',{}),('list_walks',{}),('get_walk',{'walk_id':single['id']})]
batch=[lines[0],lines[1]]+[dict(jsonrpc='2.0',id=i,method='tools/call',params={'name':name,'arguments':a}) for i,(name,a) in enumerate(calls,6)]
out=subprocess.run([sys.executable,sys.argv[1],str(root)],input="".join(json.dumps(x)+"\n" for x in batch),text=True,check=True,capture_output=True,timeout=30)
read={r['id']:json.loads(r['result']['content'][0]['text']) for r in map(json.loads,out.stdout.splitlines()) if r['id']>1}
assert sorted(d['name'] for d in read[6])==['A','B']
assert sorted(w['walkID'] for w in read[7])==byID
assert read[8]['id']==single['id'] and read[8]['activeSeconds']==600 and read[8]['events'][0]['type']=='poop'
print('MCP restart: dogs=2 walk index entries=2 selected detail=600s, 1 stool event')

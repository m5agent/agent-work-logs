import json, sys, time, urllib.request, urllib.error, hashlib, os, uuid

BASE=os.environ.get('DEVICE_SERVICE_API')
if not BASE:
    raise SystemExit('set DEVICE_SERVICE_API to the Device Service /api/v1 base URL')
BASE=BASE.rstrip('/')
label=sys.argv[1]; binpath=sys.argv[2]; outdir=sys.argv[3]
os.makedirs(outdir, exist_ok=True)

def req(method,path,data=None,headers=None,raw=False):
    h=headers or {}
    r=urllib.request.Request(BASE+path,data=data,headers=h,method=method)
    try:
        with urllib.request.urlopen(r,timeout=120) as resp:
            b=resp.read()
            return resp.status, (b if raw else json.loads(b.decode()))
    except urllib.error.HTTPError as e:
        b=e.read()
        raise RuntimeError(f'{method} {path} -> {e.code}: {b[:1000].decode(errors="replace")}')

raw=open(binpath,'rb').read()
local_sha=hashlib.sha256(raw).hexdigest()
print('artifact local sha', local_sha, len(raw))
st,art=req('POST','/artifacts',raw,{'Content-Type':'application/octet-stream','X-Artifact-Name':os.path.basename(binpath)})
print('artifact',st,art.get('artifact_id'),art.get('size'))
st,fw=req('POST','/firmware',json.dumps({'device_id':'stopwatch','kind':'merged','artifact_id':art['artifact_id']}).encode(),{'Content-Type':'application/json'})
fid=fw['firmware_id']
print('firmware',fid,fw.get('sha256'))
payload={'device_id':'stopwatch','firmware_id':fid,'runtime':'esp32sim','ttl_seconds':300,'owner':'m5agent-pr479-'+label,'idempotency_key':str(uuid.uuid4())}
st,ses=req('POST','/sessions',json.dumps(payload).encode(),{'Content-Type':'application/json'})
sid=ses['session_id']
print('session',sid,ses.get('state'))
json.dump(ses,open(os.path.join(outdir,'session-created.json'),'w'),indent=2)

deadline=time.time()+90
cur=None
while time.time()<deadline:
    st,cur=req('GET','/sessions/'+sid)
    if cur['state'] in ('running','failed','stopped'): break
    time.sleep(0.5)
print('state',cur['state'])
json.dump(cur,open(os.path.join(outdir,'session-running.json'),'w'),indent=2)
if cur['state']!='running':
    print('SESSION NOT RUNNING', cur.get('error'))
    sys.exit(1)

full_serial=''
def poll_serial():
    global full_serial
    st,s=req('GET',f'/sessions/{sid}/serial?offset=0&limit=262144')
    d=s.get('data','')
    if len(d)>=len(full_serial):
        full_serial=d
    return full_serial

def save_frame(name):
    st,frame=req('GET',f'/sessions/{sid}/frame.png?max_age_ms=0',raw=True)
    fp=os.path.join(outdir,name)
    open(fp,'wb').write(frame)
    import struct
    w,h=struct.unpack('>II',frame[16:24])
    print('frame',name,len(frame),w,h,hashlib.sha256(frame).hexdigest())
    return {'file':name,'bytes':len(frame),'width':w,'height':h,'sha256':hashlib.sha256(frame).hexdigest()}

frames={}
seen_stage0=False; seen_stage1=False; seen_touch=False
deadline=time.time()+60
while time.time()<deadline:
    txt=poll_serial()
    if 'PR479 STAGE0_DONE' in txt and not seen_stage0:
        time.sleep(0.4); frames['stage0']=save_frame('frame-stage0.png'); seen_stage0=True
    if 'PR479 STAGE1_DONE' in txt and not seen_stage1:
        time.sleep(0.4); frames['stage1']=save_frame('frame-stage1.png'); seen_stage1=True
    if 'PR479 TOUCH_READY' in txt and not seen_touch:
        seen_touch=True
        break
    time.sleep(0.2)

if not seen_touch:
    print('TOUCH_READY not seen; serial tail:')
    print(poll_serial()[-4000:])
    req('DELETE',f'/sessions/{sid}?purge=0&retain_flash=0')
    sys.exit(2)

# touch points (panel coordinates within 466x466)
taps=[(100,150),(233,348),(400,420),(0,465),(465,0)]
receipts=[]
for (x,y) in taps:
    st,rc=req('POST',f'/sessions/{sid}/input',json.dumps({'kind':'touch','x':x,'y':y,'settle_seconds':0.6}).encode(),{'Content-Type':'application/json'})
    receipts.append({'x':x,'y':y,'receipt':rc})
    time.sleep(0.8)
time.sleep(0.5)
poll_serial()
open(os.path.join(outdir,'serial.log'),'w').write(full_serial)
print('SERIAL_TAIL')
print(full_serial[-4000:])

st,cur=req('GET','/sessions/'+sid)
json.dump(cur,open(os.path.join(outdir,'session-at-stop.json'),'w'),indent=2)
summary={'label':label,'session_id':sid,'device_id':'stopwatch','runtime':'esp32sim',
 'firmware_id':fid,'firmware_sha256':fw.get('sha256'),'artifact_local_sha256':local_sha,
 'frames':frames,'touch_receipts':receipts,'serial_bytes':len(full_serial),
 'state_at_stop':cur['state']}
json.dump(summary,open(os.path.join(outdir,'session-summary.json'),'w'),indent=2)
try:
    st,ev=req('GET',f'/sessions/{sid}/evidence',raw=True)
    open(os.path.join(outdir,'evidence.zip'),'wb').write(ev)
    print('evidence bytes',len(ev),hashlib.sha256(ev).hexdigest())
except Exception as e:
    print('evidence fetch error',e)
st,stop=req('DELETE',f'/sessions/{sid}?purge=0&retain_flash=0')
print('stop',st,stop.get('state'))
json.dump(stop,open(os.path.join(outdir,'session-stopped.json'),'w'),indent=2)
print(json.dumps(summary,indent=2))

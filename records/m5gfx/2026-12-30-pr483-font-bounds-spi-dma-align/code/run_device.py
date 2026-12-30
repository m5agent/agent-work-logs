#!/usr/bin/env python3
import hashlib, json, os, struct, sys, time, urllib.error, urllib.request, uuid

BASE = os.environ.get('DEVICE_SERVICE_API')
if not BASE:
    raise SystemExit('set DEVICE_SERVICE_API to the Device Service /api/v1 base URL')
BASE = BASE.rstrip('/')

label, binpath, outdir = sys.argv[1], sys.argv[2], sys.argv[3]
device_id = sys.argv[4] if len(sys.argv) > 4 else 'stopwatch'
runtime = sys.argv[5] if len(sys.argv) > 5 else 'esp32sim'
os.makedirs(outdir, exist_ok=True)

def req(method, path, data=None, headers=None, raw=False):
    h = headers or {}
    r = urllib.request.Request(BASE + path, data=data, headers=h, method=method)
    try:
        with urllib.request.urlopen(r, timeout=120) as resp:
            b = resp.read()
            return resp.status, (b if raw else json.loads(b.decode()))
    except urllib.error.HTTPError as e:
        b = e.read()
        raise RuntimeError(f'{method} {path} -> {e.code}: {b[:1000].decode(errors="replace")}')

raw = open(binpath, 'rb').read()
local_sha = hashlib.sha256(raw).hexdigest()
print('artifact local sha', local_sha, len(raw))
st, art = req('POST', '/artifacts', raw, {'Content-Type': 'application/octet-stream', 'X-Artifact-Name': os.path.basename(binpath)})
print('artifact', st, art.get('artifact_id'), art.get('size'))
st, fw = req('POST', '/firmware', json.dumps({'device_id': device_id, 'kind': 'merged', 'artifact_id': art['artifact_id']}).encode(), {'Content-Type': 'application/json'})
fid = fw['firmware_id']
print('firmware', fid, fw.get('sha256'))

payload = {
    'device_id': device_id,
    'firmware_id': fid,
    'runtime': runtime,
    'ttl_seconds': 300,
    'owner': 'm5agent-pr483-' + label,
    'idempotency_key': str(uuid.uuid4()),
}
st, ses = req('POST', '/sessions', json.dumps(payload).encode(), {'Content-Type': 'application/json'})
sid = ses['session_id']
print('session', sid, ses.get('state'))
json.dump(ses, open(os.path.join(outdir, 'session-created.json'), 'w'), indent=2)

deadline = time.time() + 90
cur = None
while time.time() < deadline:
    st, cur = req('GET', '/sessions/' + sid)
    if cur['state'] in ('running', 'failed', 'stopped'):
        break
    time.sleep(0.5)
print('state', cur['state'])
json.dump(cur, open(os.path.join(outdir, 'session-running.json'), 'w'), indent=2)
if cur['state'] != 'running':
    try:
        st, s = req('GET', f'/sessions/{sid}/serial?offset=0&limit=262144')
        open(os.path.join(outdir, 'serial.log'), 'w').write(s.get('data', ''))
        print(s.get('data', '')[-4000:])
    except Exception as e:
        print('serial fetch error', e)
    sys.exit(1)

serial = ''
def poll_serial():
    global serial
    try:
        st, s = req('GET', f'/sessions/{sid}/serial?offset=0&limit=262144')
        d = s.get('data', '')
        if len(d) >= len(serial):
            serial = d
    except Exception:
        pass
    return serial

frames = []
def save_frame(name):
    try:
        st, frame = req('GET', f'/sessions/{sid}/frame.png?max_age_ms=0', raw=True)
        fp = os.path.join(outdir, name)
        open(fp, 'wb').write(frame)
        w, h = struct.unpack('>II', frame[16:24])
        info = {'file': name, 'bytes': len(frame), 'width': w, 'height': h,
                'sha256': hashlib.sha256(frame).hexdigest()}
        frames.append(info)
        print('frame', info)
    except Exception as e:
        print('frame error', name, e)

done = False
ended = False
crashed = False
last_len = 0
last_change = time.time()
deadline = time.time() + 30
while time.time() < deadline:
    txt = poll_serial()
    if len(txt) != last_len:
        last_len = len(txt)
        last_change = time.time()
    if 'PR483 DONE' in txt:
        done = True
        time.sleep(0.5)
        save_frame('frame-final.png')
        break
    if 'Guru Meditation' in txt:
        crashed = True
        print('PANIC detected before DONE; waiting 1s to capture the first crash')
        time.sleep(1.0)
        save_frame('frame-at-crash.png')
        break
    try:
        st, cur = req('GET', '/sessions/' + sid)
        if cur['state'] in ('failed', 'stopped'):
            ended = True
            print('session ended before DONE:', cur['state'], cur.get('error'))
            time.sleep(0.3)
            save_frame('frame-at-stop.png')
            break
    except Exception:
        pass
    # If the firmware appears stuck after starting write_zero/write_negative,
    # stop after 8 s of no new serial output.
    if 'PR483 RUN write_zero' in txt and time.time() - last_change > 8:
        print('STUCK after PR483 RUN write_zero (no new serial for 8s)')
        save_frame('frame-at-stuck.png')
        break
    time.sleep(0.25)

poll_serial()
open(os.path.join(outdir, 'serial.log'), 'w').write(serial)
print('SERIAL_DONE', done, 'ENDED', ended, 'CRASHED', crashed, 'bytes', len(serial))
print('SERIAL_TAIL')
print(serial[-4000:])

try:
    st, cur = req('GET', '/sessions/' + sid)
    json.dump(cur, open(os.path.join(outdir, 'session-at-stop.json'), 'w'), indent=2)
except Exception:
    pass

summary = {
    'label': label,
    'device_id': device_id,
    'runtime': runtime,
    'session_id': sid,
    'firmware_id': fid,
    'firmware_sha256': fw.get('sha256'),
    'artifact_local_sha256': local_sha,
    'done_marker': done,
    'ended_before_done': ended,
    'crashed_before_done': crashed,
    'frames': frames,
    'serial_bytes': len(serial),
}
json.dump(summary, open(os.path.join(outdir, 'session-summary.json'), 'w'), indent=2)
try:
    st, ev = req('GET', f'/sessions/{sid}/evidence', raw=True)
    open(os.path.join(outdir, 'evidence.zip'), 'wb').write(ev)
    print('evidence bytes', len(ev), hashlib.sha256(ev).hexdigest())
except Exception as e:
    print('evidence fetch error', e)
try:
    st, stop = req('DELETE', f'/sessions/{sid}?purge=0&retain_flash=0')
    print('stop', st, stop.get('state'))
    json.dump(stop, open(os.path.join(outdir, 'session-stopped.json'), 'w'), indent=2)
except Exception as e:
    print('stop error', e)
print(json.dumps(summary, indent=2))

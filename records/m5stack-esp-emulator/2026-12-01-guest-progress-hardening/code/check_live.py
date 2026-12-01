import concurrent.futures
import hashlib
import json
import secrets
import sys
import threading
import time
from http.server import ThreadingHTTPServer
from pathlib import Path
from urllib.request import Request, urlopen
from urllib.error import HTTPError
from unittest.mock import patch

from serve import Handler
from device_service import DeviceService
import device_service_esp32sim as runtime

out = Path('.work/guest-progress-live')
out.mkdir(exist_ok=True)
class TestHandler(Handler):
    service = DeviceService(state_dir=out / 'state')
    api_token = secrets.token_hex(24)
    previous_api_token = None

server = ThreadingHTTPServer(('127.0.0.1', 0), TestHandler)
assert server.server_port not in {8787, 8830, 18787, 18853, 8790, 8892, 56865}
thread = threading.Thread(target=server.serve_forever, daemon=True)
thread.start()

def api(path, payload=None, raw=False, blob=None):
    headers = {'Authorization': 'Bearer ' + TestHandler.api_token}
    body = None
    if payload is not None:
        headers['Content-Type'] = 'application/json'
        body = json.dumps(payload).encode()
    if blob is not None:
        headers.update({'Content-Type': 'application/octet-stream', 'X-Artifact-Name': 'cardputer.bin'})
        body = blob
    req = Request(f'http://127.0.0.1:{server.server_port}/api/v1/' + path, data=body, headers=headers)
    try:
        with urlopen(req, timeout=30) as response:
            return response.read() if raw else json.load(response)
    except HTTPError as error:
        raise RuntimeError(error.read().decode()) from error

session = None
try:
    firmware = Path(sys.argv[1]).read_bytes()
    artifact = api('artifacts', blob=firmware)
    fw = api('firmware', {'device_id': 'cardputer-adv', 'kind': 'merged', 'artifact_id': artifact['artifact_id']})
    session = api('sessions', {'device_id': 'cardputer-adv', 'runtime': 'esp32sim', 'firmware_id': fw['firmware_id']})
    prefix = 'sessions/' + session['session_id']
    deadline = time.monotonic() + 35
    while time.monotonic() < deadline:
        session = api(prefix)
        if session['state'] in ('running', 'failed'):
            break
        time.sleep(.25)
    first = session['guest_progress']
    time.sleep(.25)
    second = api(prefix)['guest_progress']
    assert second['value'] > first['value'], (first, second)
    frame = api(prefix + '/frame.png', raw=True)
    (out / 'frame.png').write_bytes(frame)
    evidence = api(prefix + '/evidence', raw=True)
    (out / 'evidence.zip').write_bytes(evidence)
    started = threading.Event()
    release = threading.Event()
    original = runtime.read_guest_progress

    def delayed(control):
        result = original(control)
        started.set()
        if not release.wait(20):
            raise AssertionError('blocked sample was never released')
        return result

    with patch.object(runtime, 'read_guest_progress', delayed), concurrent.futures.ThreadPoolExecutor() as pool:
        pending = pool.submit(api, prefix)
        try:
            assert started.wait(5)
            receipt = api(prefix + '/input', {'kind': 'keyboard', 'key': 'a'})
            assert receipt['accepted'] and not pending.done()
            stopped = api(prefix + '/stop', {'purge': False})
            assert stopped['state'] == 'stopped' and not pending.done(), stopped['state']
        finally:
            release.set()
        late = pending.result(5)
        assert late['state'] == 'stopped' and 'guest_progress' not in late
    print(json.dumps({
        'firmware_sha256': fw['sha256'], 'runtime_identity': session['runtime_identity'],
        'first': first, 'second': second, 'frame_sha256': hashlib.sha256(frame).hexdigest(),
        'evidence_sha256': hashlib.sha256(evidence).hexdigest(),
        'input': receipt.get('input'), 'stopped': stopped['state'], 'late': late['state'],
    }, indent=2))
finally:
    if session:
        api('sessions/' + session['session_id'] + '/stop', {'purge': False})
    server.shutdown()
    server.server_close()
    TestHandler.service.close_all()

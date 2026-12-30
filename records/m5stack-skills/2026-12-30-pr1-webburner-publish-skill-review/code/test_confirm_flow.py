import importlib.util, json, tempfile, os, pathlib
spec = importlib.util.spec_from_file_location('webburner', 'scripts/webburner.py')
wb = importlib.util.module_from_spec(spec); spec.loader.exec_module(wb)

base = pathlib.Path(tempfile.mkdtemp())
(base/'v1.2.bin').write_bytes(b'BIN')
manifest = base/'m.json'
manifest.write_text(json.dumps({"firmwareName":"Demo","versionName":"v1.2","categoryIds":"1","deviceIds":"2","visibility":"PRIVATE","binFile":"./v1.2.bin"}))

calls = []
class FakeStore:
    def get_password(self, s, u): return 'test-credential'
    def set_password(self, *a): pass
    def delete_password(self, *a): pass
wb.vault = lambda: FakeStore()

def fake_request(host, method, route, *, token=None, **kwargs):
    calls.append((host, method, route, token, kwargs.get('files') is not None))
    if route == '/users/me':
        return {'userId': '42', 'roleKey': 'developer'}
    if method in ('POST','PUT','PATCH'):
        return {'firmwareId': '99'}
    return {'ok': True}
wb.request = fake_request

class A:
    def __init__(self, **kw): self.__dict__.update(kw)
# 1. preview returns confirmation, does not write
args = A(command='upload', action=None, manifest=manifest, confirm=None, public_http=False)
r1 = wb.run(args)
assert r1['submitted'] is False and len(r1['confirmation']) == 64, r1
stamp = r1['confirmation']
assert all(c[1] != 'POST' for c in calls), calls
# 2. wrong confirm rejected, no write
args.confirm = '0'*64
try:
    wb.run(args); raise AssertionError('should fail')
except wb.Problem as e:
    assert 'changed' in str(e), e
assert all(c[1] != 'POST' for c in calls), calls
# 3. right confirm writes with multipart
args.confirm = stamp
r3 = wb.run(args)
assert r3['response'] == {'firmwareId':'99'}, r3
assert any(c[1] == 'POST' and c[2] == '/firmwares' and c[4] for c in calls), calls
print('confirm_flow_ok writes=', sum(1 for c in calls if c[1]=='POST'))
# 4. non-developer rejected before write
wb.request = lambda host, method, route, **kw: {'userId':'42','roleKey':'admin'}
args.confirm = None
try:
    wb.run(args); raise AssertionError('should fail')
except wb.Problem as e:
    assert 'developer' in str(e), e
# 5. userId 1 rejected
wb.request = lambda host, method, route, **kw: {'userId':'1','roleKey':'developer'}
try:
    wb.run(args); raise AssertionError('should fail')
except wb.Problem as e:
    assert 'developer' in str(e), e
print('role_gate_ok')

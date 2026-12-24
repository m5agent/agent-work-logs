import os, json, hashlib, binascii, gc
for path in sorted(os.listdir()):
    if path.endswith('.m5f2'):
        with open(path, 'rb') as f:
            raw=f.read()
        print('M5F2',path,binascii.hexlify(hashlib.sha256(raw).digest()).decode(),json.loads(raw.decode())['type'])
        del raw
        gc.collect()
print('M5F2_END')

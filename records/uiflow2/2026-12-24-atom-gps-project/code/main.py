import json,hashlib,binascii
with open('atoms3_gps_example.m5f2', 'rb') as reader:
    data=reader.read()
project=json.loads(data.decode())
print('ATOMS3_GPS',len(data),binascii.hexlify(hashlib.sha256(data).digest()).decode(),project['type'])
print('GPS_BLOCKS', 'gps' in project['blockly'].lower())

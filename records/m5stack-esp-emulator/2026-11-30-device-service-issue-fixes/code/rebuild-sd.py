"""Rebuild content-level equivalents of the two saved reviewer SD fixtures."""
from pathlib import Path
from hashlib import sha256, file_digest
from unittest.mock import patch
import json
import struct
import subprocess
import sys

from pyfatfs.DosDateTime import DosDateTime
from pyfatfs.PyFatFS import PyFatFS

from sd_image import BYTES_PER_SECTOR, MBR_PARTITION_START, create_fat32_mbr_image

timestamp = DosDateTime(2026, 11, 18, 0, 0, 0)
offset = MBR_PARTITION_START * BYTES_PER_SECTOR
expected = {
    'mp3': '6e7c003e532f2912b5a6841ea24b6ffbe1ca113caf0dd83b26d750d0cbd7f4a0',
    'dictionary': 'f68f5ea7d3a3e3b38ead3a2bdb3327eae356c73ac97e190e73e7ff69189f3b62',
}

def mp3(directory):
    tone = directory/'tone.mp3'
    command = ['ffmpeg','-hide_banner','-loglevel','error','-y','-f','lavfi','-i',
               'sine=frequency=524:sample_rate=44100:duration=12','-map_metadata','-1',
               '-ac','1','-c:a','libmp3lame','-b:a','128k','-write_xing','0',
               '-id3v2_version','0','-write_id3v1','0',str(tone)]
    subprocess.run(command,check=True)
    return {'tone.mp3':tone.read_bytes()}

def dictionary():
    entries = {
        'ambercat': b'A fictional amber-colored cat.',
        'quillfern': b'A fictional fern shaped like a quill.',
        'zorbax': b'MINT CACHE 7319. An invented test word.',
    }
    idx, body = bytearray(), bytearray()
    for word, definition in sorted(entries.items()):
        idx.extend(word.encode()+b'\0'+struct.pack('>II',len(body),len(definition)))
        body.extend(definition)
    info = ("StarDict's dict ifo file\nversion=2.4.2\nwordcount=3\n"
            f"idxfilesize={len(idx)}\nbookname=M5 Fixture\nsametypesequence=m\n")
    return {'dictionaries/ecdict.ifo':info.encode(),
            'dictionaries/ecdict.idx':bytes(idx),'dictionaries/ecdict.dict':bytes(body)}

def create_card(path,files):
    info = create_fat32_mbr_image(path)
    with patch.object(DosDateTime,'now',return_value=timestamp):
        with PyFatFS(str(path),offset=offset) as card:
            if any('/' in name for name in files):
                card.makedir('dictionaries')
            for name,payload in files.items():
                card.writebytes(name,payload)
    with PyFatFS(str(path),offset=offset,read_only=True) as card:
        for name,payload in files.items():
            assert card.readbytes(name)==payload
        if any('/' in name for name in files):
            assert set(card.listdir('dictionaries'))=={'ecdict.ifo','ecdict.idx','ecdict.dict'}
    with path.open('rb') as stream:
        digest=file_digest(stream,'sha256').hexdigest()
    return digest, info

out=Path(sys.argv[1])
out.mkdir(parents=True,exist_ok=False)
results=[]
for case, files in [('mp3',mp3(out)),('dictionary',dictionary())]:
    image=out/(case+'.img')
    digest, geometry=create_card(image,files)
    clone=out/(case+'-repeat.img')
    repeated_files=mp3(out) if case=='mp3' else dictionary()
    copy_digest,_=create_card(clone,repeated_files)
    assert digest==copy_digest
    results.append({'case':case,'original_sha256':expected[case],'rebuilt_sha256':digest,
                    'byte_identical': digest==expected[case], 'repeat_sha256':copy_digest,
                    'geometry':geometry,'files':[{ 'path':k,'sha256':sha256(v).hexdigest(),'bytes':len(v)}
                                                for k,v in files.items()]})
(out/'summary.json').write_text(json.dumps(results,indent=2)+'\n')
print(json.dumps(results))

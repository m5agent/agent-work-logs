from hashlib import sha256
from pathlib import Path
import json
import re
import subprocess
import sys
from PIL import Image

binary, out, roms, images = (Path(arg).resolve() for arg in sys.argv[1:5])
out.mkdir(exist_ok=True)
specs = {
 'glassland3d': ('c7982532f769','corep4x','fe43f09cd65fd2445a6d52e3b0b30c2b203dcc3f12a68e699843c47592451199'),
 'corep4x-1210': ('aa3aed1c52fb','corep4x','b48506ca087aef60db0a2420955d746bf82a68b881862cd9687e9d40494236f8'),
 'corep4x-1213': ('cf29b7ede35a','corep4x','c6891593fb8c1f2871ff3bf5e0646c57242bf0c4f1ca5b14ea4a68732490846d'),
 'tab5-1210': ('e2402b273974','tab5','dd41c81ffab19c642d1680d72854c67e4632051f355b0f93670240954cd1d4d8'),
 'tab5-1213': ('5b31e4fc9a24','tab5','4a3df4bb891b5a95c564a9e3291c9b75b9477d52b74dcf3d4765b3fcb213ecd3'),
}
rom_specs = {
 'corep4x': ('esp32p4_rev300_rom.elf','90e723f71fe4701adee7e40bfab6971d8ecf5e356f4d5a81e77743248abc3a97'),
 'tab5': ('esp32p4_rev0_rom.elf','948f2c7d108d04a9c3a982f9c1c498fb17f2c4a68abc51f87782592034d7ce44'),
}
def digest(path):
    return sha256(path.read_bytes()).hexdigest()

for name in sys.argv[5:]:
    job, board, expected = specs[name]
    image = images / f'{name}.bin'
    assert digest(image)==expected
    rom, rom_sha = rom_specs[board]
    assert digest(roms / rom)==rom_sha
    for mode in ('jit','no-jit'):
        folder = out / f'{name}-{mode}'
        folder.mkdir()
        args = [str(binary), '--flash-image', str(image), '--boot','rom','--board',f'm5stack-{board}',
                '--console','both','--max-seconds','5','--psram-mb','32','--rom',str(roms / rom),
                '--no-dump','--tft-png','frame.png']
        if mode=='no-jit':
            args+=['--no-jit']
        raw=folder/'raw.log'
        with raw.open('wb') as f:
            proc = subprocess.run(args, cwd=folder, stdin=subprocess.DEVNULL, stdout=f, stderr=subprocess.STDOUT,timeout=220)
        log=raw.read_text(errors='replace')
        markers=[line for line in log.splitlines() if re.search(r'grassland3d on|scene ready|Guru Meditation|MEPC\s*:|MTVAL\s*:|MCAUSE\s*:|DSI scans=|MicroPython|>>>|\[emu\] stop:|blocks:',line)]
        path=folder/'frame.png'
        metrics={}
        if path.exists():
            frame=Image.open(path).convert('RGB')
            metrics=dict(size=frame.size,nonblack=sum(p!=(0,0,0) for p in frame.get_flattened_data()),png_sha256=digest(path))
        result=dict(case=name, board=f'm5stack-{board}', mode=mode, exit=proc.returncode,
                    firmware_sha256=expected, firmware_bytes=image.stat().st_size, rom=rom, rom_sha256=rom_sha,
                    runtime_sha256=digest(binary), frame=metrics, markers=markers)
        print(json.dumps(result),flush=True)
        (folder/'summary.json').write_text(json.dumps(result,indent=2)+'\n')
        assert proc.returncode==0

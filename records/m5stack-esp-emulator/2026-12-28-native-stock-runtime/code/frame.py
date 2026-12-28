import json
import subprocess
import sys
from pathlib import Path

from PIL import Image

p = Path(sys.argv[1])
with Image.open(p) as im:
    out = p.with_name("private-ocr.png")
    im.resize((im.width * 4, im.height * 4), Image.Resampling.LANCZOS).save(out)
try:
    res = json.loads(subprocess.check_output(["./frame_status", str(out)]))
finally:
    out.unlink(missing_ok=True)
p.with_name("pairing-observed.json").write_text(json.dumps(res))
print(p.parent.name, res)

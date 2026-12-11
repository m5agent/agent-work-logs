"""Independent checks for Tab5 camera input geometry and RGB565 fixture frames."""
from hashlib import sha256
from itertools import product
import json
from pathlib import Path
import struct
import sys
from zlib import crc32

from PIL import Image, ImageOps

COLOURS = (
    ((200, 64, 48), (52, 192, 64), (48, 60, 216), (188, 168, 48)),
    ((48, 184, 188), (200, 80, 180), (176, 190, 208), (72, 112, 72)),
)
GREY = ((36, 156, 92, 220), (208, 60, 168, 108))

def frame_reference(tiles):
    source = Image.new("RGB", (2, 2))
    source.putdata(tiles)
    raster = source.resize((1600, 1200), Image.Resampling.NEAREST)
    def pack(rgb):
        r, g, b = rgb
        return (r // 16) * 2048 + (g // 8) * 32 + b // 16
    frame = b"".join(
        struct.pack("<H", pack(pixel)) for pixel in raster.get_flattened_data()
    )
    return {"rgb565_crc32": f"{crc32(frame):08x}", "rgb565_sha256": sha256(frame).hexdigest()}

def preview_reference(path, tiles):
    pattern = Image.new("L", (2, 2))
    pattern.putdata(tiles)
    expected = ImageOps.mirror(pattern.transpose(Image.Transpose.ROTATE_270))
    grey = Image.open(path).convert("L")
    boxes = [(x - 86, y - 108, x + 86, y + 108) for y, x in product((350, 860), (184, 536))]
    patch_values = [list(grey.crop(box).get_flattened_data()) for box in boxes]
    means = [sum(pixels) / len(pixels) for pixels in patch_values]
    intensity_order = sorted(range(4), key=list(expected.get_flattened_data()).__getitem__)
    # Rank the observed full patches against the input rank. A fit of the
    # camera's tone curve is unnecessary and the pixel hash is observational.
    assert all(max(patch_values[lo]) < min(patch_values[hi]) for lo, hi in zip(intensity_order, intensity_order[1:]))
    crop = Image.open(path).convert("RGB").crop((90, 220, 630, 1020))
    return {
        "input_orientation": list(expected.get_flattened_data()),
        "pixels_per_patch": len(patch_values[0]),
        "preview_patch_means": means,
        "crop_rgb_sha256": sha256(crop.tobytes()).hexdigest(),
    }

root = Path(sys.argv[1])
for index in range(2):
    result = frame_reference(COLOURS[index])
    preview = root / "stock" / f"pattern-{index}" / "preview-1.png"
    if preview.exists():
        result.update(preview_reference(preview, GREY[index]))
    print(index, json.dumps(result))

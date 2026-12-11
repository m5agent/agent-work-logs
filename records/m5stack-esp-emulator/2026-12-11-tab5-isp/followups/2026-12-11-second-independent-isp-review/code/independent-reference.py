"""Independent raster reference for the declared ISP subset and preview crop."""
from array import array
from collections import Counter
from hashlib import sha256
from itertools import pairwise
import json
from pathlib import Path
import sys
from zlib import crc32

from PIL import Image, ImageOps

COLORS = (
    ((200, 64, 48), (52, 192, 64), (48, 60, 216), (188, 168, 48)),
    ((48, 184, 188), (200, 80, 180), (176, 190, 208), (72, 112, 72)),
)
STOCK_LEVELS = ((36, 156, 92, 220), (208, 60, 168, 108))

def rgb565(color):
    red, green, blue = color
    return (red // 16) * 2048 + (green // 8) * 32 + blue // 16

def intensity(color, scale=1):
    return sum(channel // scale * factor for channel, factor in zip(color, (77, 150, 29))) // 256

def fixture_reference(tiles):
    source = Image.new("RGB", (2, 2))
    source.putdata(tiles)
    raster = source.resize((1600, 1200), Image.Resampling.NEAREST)
    sample = source.resize((800, 600), Image.Resampling.NEAREST)
    packed_colors = {color: rgb565(color) for color in tiles}
    words = array("H", (packed_colors[color] for color in raster.get_flattened_data()))
    if sys.byteorder != "little":
        words.byteswap()
    frame = words.tobytes()
    ppm = b"P6\n2 2\n255\n" + source.tobytes()

    awb = Counter(sample.crop((160, 120, 640, 480)).get_flattened_data())
    # Each of these four tiles passes the guest's public AWB filter with
    # 0..765 RGB sum and the corresponding R/G and B/G maxima.
    assert all(sum(color) <= 765 and 10 * max(color[0], color[2]) <= 39 * color[1] for color in awb)
    awb_data = [4 * awb.total()]
    awb_data.extend(4 * sum(color[i] * count for color, count in awb.items()) for i in range(3))

    raw_luma = {color: intensity(color) for color in tiles}
    gamma_luma = {color: intensity(color, 2) for color in tiles}
    hist = [0] * 16
    ae = None
    # IDF HAL uses 191x143 spans over the central 60 percent of this frame,
    # with one sample per Bayer quad. Count crops of the sampled raster.
    weights = (
        (10, 10, 10, 10, 10),
        (10, 10, 11, 10, 10),
        (10, 11, 12, 11, 10),
        (10, 10, 11, 10, 10),
        (10, 10, 10, 10, 1),
    )
    for row, matrix_row in enumerate(weights):
        for col, weight in enumerate(matrix_row):
            left, upper = 320 + 191 * col, 240 + 143 * row
            bounds = ((left + 1) // 2, (upper + 1) // 2, (left + 192) // 2, (upper + 144) // 2)
            crop = Counter(sample.crop(bounds).get_flattened_data())
            if row == col == 2:
                ae = sum(raw_luma[color] * count for color, count in crop.items()) // crop.total()
            for color, count in crop.items():
                hist[gamma_luma[color] // 16] += 4 * weight * count

    af_image = sample.crop((143, 44, 656, 556))
    af_luma, af_edges = 0, 0
    for row in range(512):
        line = af_image.crop((0, row, 513, row + 1))
        values = [gamma_luma[color] for color in line.get_flattened_data()]
        af_luma += sum(values[1:])
        af_edges += sum(abs(after - before) for before, after in pairwise(values))

    return dict(input_sha256=sha256(ppm).hexdigest(), bytes=len(frame),
                crc32=f"{crc32(frame):08x}", frame_sha256=sha256(frame).hexdigest(),
                stats=dict(ae=ae, awb=awb_data, af=[4 * af_edges, 4 * af_luma],
                           hist=[count // 256 for count in hist]))

def preview_reference(path, source_levels):
    source = Image.frombytes("L", (2, 2), bytes(source_levels))
    expected = list(ImageOps.mirror(source.transpose(Image.Transpose.ROTATE_270)).get_flattened_data())
    order = sorted(range(4), key=expected.__getitem__)
    boxes = [(x - 86, y - 108, x + 86, y + 108) for y in (350, 860) for x in (184, 536)]
    with Image.open(path) as image:
        grey = image.convert("L")
        bounds = [grey.crop(box).getextrema() for box in boxes]
        assert all(bounds[a][1] < bounds[b][0] for a, b in pairwise(order)), bounds
        crop = image.convert("RGB").crop((90, 220, 630, 1020))
    return dict(input_orientation=expected, pixels_per_patch=172 * 216, patch_luma_extrema=bounds,
                crop_rgb_sha256=sha256(crop.tobytes()).hexdigest())

guests = Path(sys.argv[1]) if len(sys.argv) == 2 else None
for index, tiles in enumerate(COLORS):
    reference = fixture_reference(tiles)
    if guests:
        isp = guests / "isp" / f"pattern-{index}"
        console = (isp / "console.log").read_text()
        frame_rows = [line.split() for line in console.splitlines() if line.startswith("TAB5_ISP_FRAME ")]
        assert len(frame_rows) == 3
        for ordinal, frame in enumerate(frame_rows, 1):
            assert frame[1:] == [str(ordinal), f"bytes={reference['bytes']}", f"crc32={reference['crc32']}",
                                 f"sha256={reference['frame_sha256']}"], frame
        stat_rows = [dict(item.split('=', 1) for item in line.split()[1:]) for line in console.splitlines()
                     if line.startswith("TAB5_ISP_STATS ")]
        stats = reference["stats"]
        wanted = dict(flags="17", ae=str(stats["ae"]), **{
            name: ",".join(map(str, stats[name])) for name in ("awb", "af", "hist")
        })
        assert stat_rows == [wanted, wanted], stat_rows
        stock = guests / "stock" / f"pattern-{index}"
        reference["stock_preview"] = [
            preview_reference(stock / f"preview-{number}.png", STOCK_LEVELS[index]) for number in (1, 2)
        ]
    print(json.dumps(reference, sort_keys=True))

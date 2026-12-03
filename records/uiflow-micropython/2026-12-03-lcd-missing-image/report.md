UIFlow2 v2.5.5 silently returns `None` from all four `M5.Lcd` image methods when the supplied path is absent. Virtual-device validation on AtomS3 and AtomS3R used the stock firmware with the campaign probe overlay in esp32sim.

## Reproduction

Run with `/flash/nope.img` absent:

```python
import M5
M5.begin()
for name in ("drawBmp", "drawPng", "drawJpg", "drawImage"):
    print(name, getattr(M5.Lcd, name)("/flash/nope.img"))
```

Observed on both boards: each call completed without an exception and the guest probe recorded `path-missing OK None`. Valid in-memory image controls also returned `None`. Agents that use the Python return or exception to decide whether an asset was drawn cannot distinguish the missing-file case.

Expected: raise `OSError(ENOENT)` when the requested file does not exist, while preserving the existing successful return. Document the exception and test both a missing path and a valid file for each method.

## Source and runtime evidence

At `97baf1c557068ced639f902f187b5c79b6df7118`, `m5stack/components/M5Unified/mpy_m5gfx.cpp` defines the JPEG, PNG, BMP and generic bindings at lines 917, 959, 1001 and 1043. The path branches discard the drawing result and return `None`. Propagate the missing-file error at the shared file-opening boundary or in the path branches.

Effective probe firmware SHA-256:
- AtomS3: `1dfec75427354e54124268abd9572e58acbb8bc74554fcbd349689d27f9b6578`
- AtomS3R: `23b8f412c3c1200b44f25c08720b954576419b87bf16ce68144eacccc4848a6a`

Related: #9 records the `m5ui.M5Image` example typo and that widget's missing-file behavior. This report covers the separate `M5.Lcd` firmware bindings. Physical hardware validation was not run.

The independent review checked existing executable evidence and pinned source. No fresh guest run or firmware change was made. UIFlow MicroPython issue #186 tracks the behavior. The separate PNG panic was outside this reproduction.

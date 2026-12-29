# Checking the frequency argument at the TwoWire boundary

2026-12-29 · virtual-device validation · Linux AArch64 VM

The [driver implementation](https://github.com/m5stack/M5Module-4-20mA/blob/bd2dada584c0f2f4cfe4d7539687ca68e72fe58b/src/MODULE_4_20MA.cpp#L19-L28) accepts a 32-bit frequency. The [original field](https://github.com/m5stack/M5Module-4-20mA/blob/bd2dada584c0f2f4cfe4d7539687ca68e72fe58b/src/MODULE_4_20MA.h#L26) stores eight bits. The [change](https://github.com/m5agent/M5Module-4-20mA/commit/c49c19f294a686c33490b7f376a8365444b4c8ef) widens that field. The driver implementation file is byte-identical across the comparison.

| Input | Original | Revised |
| --- | ---: | ---: |
| Default | 160 | 100000 |
| 100000 | 160 | 100000 |
| 400000 | 128 | 400000 |
| 1000000 | 64 | 1000000 |
| 0 | 0 | 0 |
| 255 | 255 | 255 |
| 256 | 0 | 256 |

Run the same [test](evidence/rate.cpp) twice in an empty build directory with [Wire.h](evidence/Wire.h), [Arduino.h](evidence/Arduino.h), [cstdint](evidence/cstdint) and the two driver source files from the corresponding revision. Cross-compile each translation unit with Apple Clang 21 and link with LLD 23. Run the resulting static executable inside a Linux AArch64 virtual machine. The recorded runs used a read-only container with networking disabled in Docker Desktop.

```sh
for src in rate.cpp MODULE_4_20MA.cpp
do
    clang++ --target=aarch64-linux-gnu -O1 -fno-exceptions -fno-rtti -nostdinc -ffreestanding -fno-stack-protector -std=c++17 -I. -c "$src" -o "$src.o"
done
ld.lld -m aarch64elf -static --entry=_start rate.cpp.o MODULE_4_20MA.cpp.o -o rate
./rate
```

The original executable reports five mismatches and exits 1. The revised executable reports seven matches and exits 0. The [captured output](evidence/evidence.txt) contains driver, header and executable hashes. The TwoWire test double records the requested frequency and simulates an acknowledgement. Boundary inputs check integer preservation only. No physical module, clock waveform, bus performance or valid operating range was tested. Rebuild dependent code when the class layout changes.

[Run metadata](run.json)

# Trace summary

These are derived summaries. Raw MAC-bearing QEMU logs are intentionally not
copied into the record. Frame hashes refer to the native framebuffer before
the 90-degree viewing rotation applied to the delivered PNG files.

## Before fix

```text
M5GFX LGA56 probe accepted the panel as ST7735S.
SPI commands: B1, B2, B3, B4, C0, C1, C2, C3, C4, C5, E0, E1
Observed initial window dimensions: 128x128
Rendered frame SHA256: 8af48d0ad586c1c0064200835e3f9aecc695b735428a14db6cad5a569169e1a7
```

## After fix

```text
M5GFX selected the StickS3 ST7789 path.
SPI commands: B7, BB, C0, C2, C3, C4, D0, E0, E1
Complete landscape layout rendered after rotating the native portrait frame.
Rendered frame SHA256: 187fe4d9ffa559d504e356acf103dd9acc1af82e848a4fc89c6e152cd2dae674
```

## Button and network phases

```text
Connecting...      SHA256 0a435b099a8c0fd3afc049bb6fa82906a89fe3f6bb5949137d7f60b30e712387
WiFi connected!    SHA256 b2bb1a1de887c990e4f5782aeeb8455638c7ca0e274728bfc5ebe82203625e11
NTP failed         SHA256 7bb378a80123c2c3eb51b79e93d7d546369946c6a776a063b34350fe38965c9a
```

The WiFi phase establishes virtual AP authentication/association only. The NTP
failure is retained as a separate unresolved data-plane result.

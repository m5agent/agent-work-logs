# Browser sampling metrics

All rows use firmware SHA-256
`c854d3ac6b958439ad30c5277266575d8765f228febf75de243da5d011904542`
and exported WASM
`5d6c36bdafc1129c2652b5ba9422f3deb5ab170475748cea96fdc4cf9520a993`.

```text
Metal + frame polling:
  state samples: 23
  state interval median: 1.074 s
  frame interval median: 47.36 ms
  frame interval p95: 108.01 ms
  accepted SCS packets: 30

Metal + no frame polling:
  state samples: 23
  state interval median: 1.088 s
  state interval p95: 3.085 s
  accepted SCS packets: 30

SwiftShader + no frame polling:
  state samples: 23
  state interval median: 1.501 s
  state interval p95: 2.383 s
  accepted SCS packets: 30

Historical Metal baseline:
  state samples: 23
  state interval median: 1.659 s
  frame interval median: 33.50 ms
  frame interval p95: 66.87 ms
  accepted SCS packets: 30
```

The 3D joint consumer applies every observed present position with `durationMs: 0`.
No interpolation exists between state snapshots.

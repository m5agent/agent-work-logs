# CoreMatrix default launch and admission controls

The default-selector check on candidate manifest `9fc8e44e278593be4482bdf964a2d0c65c49bbff153f8bddbe90d57f3463d687` matched 35 of 36 entries. CoreMatrix opened under esp32sim with no browser-run badge because startup resolved the device only through the native catalog. CoreMatrix is in the browser-only catalog.

Commit `6721106cdb16abf68054d4f94fa6994308392bd5` adds the exported browser catalog to default engine selection. The required stock test now opens the direct CoreMatrix link without an engine override. The rebuilt manifest is `9bd6829c582c7db692dfeda8d3f06677446fbf2842663107a145b9cfa22257e5`. The local stock guest selected QEMU-WASM, booted unmodified UIFlow2 v2.5.4, executed the USB REPL fixture, showed its 16×16 display patterns, observed input edges and stopped with zero Workers. [PR #296](https://github.com/m5agent/m5stack-esp-emulator/pull/296)

All 16 newly admitted board cases and the Core2 8 MiB PSRAM check passed on the preceding local candidate. Tab5 stock firmware received ESP-Hosted 2.0.13 RPC reply 0x216 to request 0x116 and redrew the ADC selection. Core2 verified HIMEM pages 127, 128 and 255.

Two excluded boards reproduced on the exact final esp32sim WASM in a separate diagnostic-only export. AtomU reached its READY marker before stalling at guest 0.50 s after RGB output. Classic Atom Echo stopped at guest 0.52 s after speaker initialization. JIT and interpreter runs both stopped with zero Workers and failed to produce sustained heartbeats. Both boards remain excluded.

The [admission and guest summary](admission-summary.json) records firmware digests and the observed evidence. The revised candidate's full gates and HTTPS verification are pending. [Revised hosted preview](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/46351979984)

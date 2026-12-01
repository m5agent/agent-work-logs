# CoreS3 Power hold through the original guest callback

Virtual-device validation used the unchanged CoreS3 Button documentation sketch 9fa78aca84138a1fc4e1d4973d12e25be97e84be8a2eda74f8d654c677dd2741 and UIFlow2 v2.5.3 Workbench flash b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49. Its Click callback displays clicked at line 46, and its Hold callback displays hold at line 50. Both bindings are at lines 56–57. [Pinned sketch](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/docs/source/hardware/button.rst#L44-L57)

Browser host 0edbdac8a8574b9b5123757cdb79ba806fc6584d on 3af07dccad513a5004196968bfb2055026c44a1f used fork 22e198350d26498d38f29fc63ecbf55ee8040dfd, manifest dd842bc3824072fe30d7fb077d282b884c417772ebbd35fa1079cdf9dbd5e2c3 and WASM cb1c4c43a04d81812f6e36ba7c67cb3215bf3d7f2c918d7604b8f75081cd5ab2. The CoreS3 Workbench delivers key or pointer duration on the owning release. Pulses are bounded to 200–3,000 ms, and the AXP2101 model measures them in guest time. The default short pulse is 200 ms. Other profiles keep their existing default pulse. The optional WASM duration also has a 200–3,000 ms boundary.

| Input | Browser guest and delivered pulse | Device Service guest |
| --- | --- | --- |
| Short control | clicked, 200 ms | clicked, 200 ms |
| 1,250 ms gesture | hold, 1253 ms | hold, 1,250 ms |
| 2,700 ms gesture | hold, 2702 ms | hold, 2,700 ms |
| Detached input control | unmatched release sent no PMIC pulse, Text unchanged | no input request, Text unchanged |

The browser sessions all acknowledged Interrupt and closed their Worker. Device Service used its checked-out source and official bootstrap with native fork c51955bc06e123b98a371208e12598a0152354ac, service overlay 15f1fdd8a2beec941bcd796982a450d388646b6ac314350586eb6d247c861b8f and executable 95d15ff2794665bd8e1d996c6105f48a144ba814dd86edf5f48c139f21779731. The service applies its normal UART bootstrap to the exact base Flash. Native readback confirmed 1 app regions byte-for-byte against the browser Flash. All native leases retained their evidence ZIP before Stop, and their stopped history was read back. The guest and controller observables are separate for each runtime.

The fork passed 2,163 workspace tests with 35 filtered, strict native and WASM Clippy, source build, byte/instruction sentinels, CoreS3 15/15 and ADV 11/11. Tab5 recorded 25 PASS, one existing Speaker documentation defect and two unavailable originals. The host ran 2,620 tests with 11 skips and passed all four validators, Node contracts, diff and scope.

The earlier published baseline rendered clicked after both browser hold lengths. The first native test request exceeded the source execution timeout limit. A second native attempt compared the service's canonical files-map digest to the raw file digest. The exact replay used the admitted timeout and checked both digests independently. The first full fork gate encountered absent ignored P4 and C6 regression images. The repeated gate used 30 SHA-256 pinned public images and the preserved model fixture, all verified against their input ledger. Production Pages is pending. Physical hardware was NOT RUN. [Baseline](https://github.com/m5agent/agent-work-logs/blob/99136663fb0287ab702ece3c0d165852fc78d0fc/records/m5stack-esp-emulator/2026-11-30-esp32sim-browser-workbench/followups/2026-12-02-hosted-cores3-original-audio-power/report.md) · [Exact receipts](evidence.summary.json)

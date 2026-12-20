# m5stack/uiflow-micropython PR #138: WebREPL NVS opt-in gate and server URI

- Date: `2026-12-20`
- Result: `PARTIAL` (virtual-device validation + host-level test + code-level review; physical hardware and other boards `NOT RUN`)
- Work type: `pr_review`
- Source: https://github.com/m5stack/uiflow-micropython/pull/138 (author FxIII, opened 2026-12-20, open, no prior review)
- Source version: base `2f4768698a5981dba838f44f300ba07f620c3da2`, PR head `891e816c5c383351f24f5bafac2b93a61d1c827c`
- Environment: macOS arm64; ESP-IDF v5.5.5; local virtual-device service (`sticks3` / `esp32sim`, 8 MiB flash); no physical hardware
- Evidence class: **virtual-device validation** for the gate and NVS server URI on `ws://`; **host-level test** for edge cases; **code-level verification** for the `wss://` finding

## 结论

The PR fixes the two device-side issues from #130 in the tested path. `webrepl_task` is created only when `uiflow.webrepl_en` is NVS `u8 == 1` and `uiflow.server` is non-empty, and the WebSocket client uses the NVS `server` value instead of the hardcoded cloud endpoint.

Virtual-device A/B on a StickS3 build (`WEB_REPL_ENABLE=1`):

- `webrepl_en` absent: Wi-Fi association and DHCP pass, and the 35 s observation window records zero DNS, TCP or HTTP traffic to the configured server.
- `webrepl_en=1`: Wi-Fi association and DHCP pass, then six WebSocket handshake attempts reach the NVS-configured host (`example.test`) with `GET /ws/realtime?role=device&mac=<redacted>` and Host `example.test:80`.

Host-level tests (14 checks) also pass for default/disabled/opt-in states, missing/empty/slash-only server values, trailing-slash trimming, bare host vs `ws://`/`wss://` schemes, and the 127-byte NVS string limit.

One non-blocking gap was found by code-level review: the PR accepts an explicit `wss://` server value, but the WebSocket client still configures no CA trust (`cert_pem`, `crt_bundle_attach` or `use_global_ca_store`). In the StickS3 build, certificate bundle is disabled and ESP-IDF fails TLS setup with "No server verification option set", so `wss://` will not connect. The `ws://` path is fine. The new `uiflow.webrepl_en` contract is also undocumented outside the PR summary and has no in-firmware setter/UI.

## 关键证据

- Build: `M5STACK_StickS3` firmware from PR head `891e816c` built successfully with ESP-IDF v5.5.5 (`webrepl_should_start` linked).
- Gate-off image: `e521da48…` (8,384,512 bytes); opt-in image: `0cc17882…` (8,384,512 bytes).
- Network fixture: `review-sta` user-space Wi-Fi fixture, DNS `example.test`, HTTP route `GET /ws/realtime -> 200`.
- Gate-off session: Wi-Fi/DHCP `PASS`; DNS/HTTP assertions intentionally not met (negative control), no TCP payloads in pcap.
- Opt-in session: Wi-Fi/DHCP/DNS/HTTP assertions `PASS`; 6 attempts at the configured host; pcap request line and Host header captured.
- Serial and frame: opt-in serial has the WebSocket handshake failure lines; both variants show the same Wi-Fi OK UI frame.
- Host test: 14/14 checks pass; one minor note that a scheme-only value such as `ws://` produces a malformed URI.

## 文件

- `report.md`: full review, build/runtime steps, evidence and limits
- `run.json`: structured record
- `evidence/`: sanitized network summary, serial logs, frame image, build info, host-test output, wss check
- `code/webrepl_gate_host_test.c`: extracted-function host test
- `patches/`: not applicable (review only)

## 未覆盖项

- Physical hardware: `NOT RUN` (virtual StickS3 profile only).
- Other 12 `WEB_REPL_ENABLE=1` boards and the ESP32-P4 MAC branch: `NOT RUN` (only StickS3 built).
- `wss://` runtime handshake: `NOT RUN`; the finding is code-level from the PR head and ESP-IDF v5.5.5 TLS setup.
- Server-side authentication/authorization and real cloud endpoint: `NOT RUN`.
- Positive fixture returns HTTP 200 rather than 101, so the WebSocket upgrade is expected to be rejected after the request is observed; full REPL session over the fixture was not exercised.

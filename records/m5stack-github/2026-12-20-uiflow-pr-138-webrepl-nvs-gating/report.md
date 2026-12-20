# Review report: m5stack/uiflow-micropython PR #138

## Scope

PR: https://github.com/m5stack/uiflow-micropython/pull/138

Base: `2f4768698a5981dba838f44f300ba07f620c3da2`

PR head: `891e816c5c383351f24f5bafac2b93a61d1c827c`

Changed files:

- `m5stack/components/webrepl/include/webrepl.h`: declares `webrepl_should_start()`.
- `m5stack/components/webrepl/webrepl.c`: reads `uiflow.server`, adds `webrepl_should_start()`, builds `ws://`/`wss://` URIs, and stops the task loop when URI building fails.
- `m5stack/main.c`: creates `webrepl_task` only when `webrepl_should_start()` returns true under `#if WEB_REPL_ENABLE`.

The review target is the device-side gate and NVS server URI requested in issue #130. The review does not change the PR, close it, or push to the upstream repository.

## Conclusion

The core device-side fix is correct in the tested StickS3 path:

1. With the factory-style default (server present, no `uiflow.webrepl_en` field), the WebSocket task is not created and no connection attempt is observed.
2. With `uiflow.webrepl_en` set to NVS `u8=1` and `uiflow.server=example.test`, the device joins Wi-Fi and attempts the WebSocket handshake to the NVS-configured host using `GET /ws/realtime?role=device&mac=<redacted>`.
3. Host edge tests pass for disabled values, missing/empty server values, trailing slashes, scheme handling, and the NVS string-size boundary.

Non-blocking findings:

1. **`wss://` is accepted by the URI builder but has no CA trust configured.** `webrepl_start_client()` still sets no `cert_pem`, `crt_bundle_attach` or `use_global_ca_store`. In the StickS3 build `CONFIG_MBEDTLS_CERTIFICATE_BUNDLE` is not set and `CONFIG_ESP_TLS_SKIP_SERVER_CERT_VERIFY` is not set; ESP-IDF v5.5.5 `esp-tls` returns `ESP_ERR_MBEDTLS_SSL_SETUP_FAILED` at TLS setup when none of those options is configured. Either enable the certificate bundle and attach it to the client, or reject/document `wss://` until that exists.
2. **New NVS field contract is not documented or reachable from firmware UI.** `uiflow.webrepl_en` must be stored as NVS `u8=1`; there is no in-firmware writer, settings UI or documentation change in the PR. Factory defaults stay disabled, but provisioning tools/users need the field name and type. A reboot is required after changing it because the gate runs once at boot.
3. **Minor input validation:** values such as `ws://` (scheme only) or an unsupported scheme like `http://host` are not rejected; they produce a malformed URI (for example `ws://ws:/…` or `ws://http://host/…`). Rejecting empty authorities and non-`ws`/`wss` `://` values would be cleaner.
4. **Server-side authentication is unchanged.** The PR addresses the device gate and NVS host; the WebSocket client still has no per-device authentication credential and plain `ws://` remains the default for bare host values. This is consistent with the PR summary, but issue #130's authentication suggestion remains open.

## Build

Environment: macOS arm64, ESP-IDF v5.5.5, board `M5STACK_StickS3`.

Steps:

1. Fetch PR head source snapshot `891e816c` and the repository submodules at the PR-head gitlinks.
2. Apply the repository patch series in an isolated copy.
3. Build the firmware with `make -C m5stack BOARD=M5STACK_StickS3 PYTHON=<idf venv python> pack_all`.
4. Build two NVS variants from the same application:
   - **gateoff**: `ssid0=M5-REVIEW`, empty passphrase, `server=example.test`, no `webrepl_en`.
   - **optin**: same, plus `webrepl_en` as `u8=1`.

Build result: PASS. The ELF contains `webrepl_should_start`, `webrepl_task`, `webrepl_en`, and the new warning strings.

Artifacts:

| Variant | Size | SHA-256 |
| --- | ---: | --- |
| gateoff | 8,384,512 | `e521da4801ef4c7b35158ce39377cb58fd2b63b6198da6b953da579f0d3adcd9` |
| optin | 8,384,512 | `0cc17882f5630f2f0186be515832fba1df78b737b516ec9bcff201487260c118` |

Source-file SHA-256 values are in `evidence/build-info.txt`.

## Virtual-device validation

Profile: `sticks3` virtual device (`esp32sim`, 8 MiB flash) via the local virtual-device service.

Network fixture: `review-sta` user-space Wi-Fi fixture:

- SSID `M5-REVIEW`, open security.
- DNS `example.test` -> fixture gateway.
- HTTP fixture on port 80 with route `GET /ws/realtime` returning 200.

Both runs use the same application binary logic; the only difference is the NVS `webrepl_en` field. The opt-in request asserted Wi-Fi auth, DHCP lease, DNS `example.test` and HTTP `GET /ws/realtime -> 200`. The gate-off request used the same assertions as a negative control so the 35 s window stayed open instead of closing on the Wi-Fi/DHCP pass; its expected result is that the DNS/HTTP assertions do not pass.

### Gate-off (no `webrepl_en`)

- Session: `47e6d3a7e15a4c3c9f309e36d769e139`.
- Wi-Fi initialized, station joined, `wifi_auth` PASS, `dhcp_lease` PASS.
- Events: Wi-Fi init/scan/start/assoc/auth, DHCP discover/lease. No DNS query, TCP connect or HTTP request.
- Pcap: 0 TCP payload packets; SHA-256 `8b0e1a5b9b0dca823a967526d83ba0c2c1aa5b4126e7d18d5b6dc5308b72d214`.
- Serial: 672 bytes, no WebSocket client logs.
- Frame: 135x240 PNG, SHA-256 `27c8e4383ad1683514927dead98fe664d33ee48dec869037fbca9d007281e9b7`, shows the StickS3 startup screen with `WiFi OK` and `SERVER NG`.
- Verdict `FAIL` is the expected negative control result: only the two traffic assertions are unmet.

### Opt-in (`webrepl_en=u8=1`)

- Session: `0e4565f7be0c485ca55ecaf6e49c1b48`.
- Wi-Fi initialized, station joined, `wifi_auth` PASS, `dhcp_lease` PASS, DNS `example.test` PASS, `GET /ws/realtime` HTTP PASS (6 observations).
- TCP payload in pcap:
  - Request line: `GET /ws/realtime?role=device&mac=<redacted> HTTP/1.1`
  - Host: `example.test:80`
  - User-Agent: `ESP32 Websocket Client`
  - Upgrade: `websocket`
- Six attempts occurred at approximately 2.74, 5.74, 8.75, 11.77, 14.83, 17.77 s, matching the initial try plus the implementation's five-retry limit before waiting for a network change.
- Pcap SHA-256: `d67133e88586e72ce89ec92db3b9da4f932ce9059c5634d905b4b96e8f29443b`.
- Serial: 2010 bytes; contains six pairs of handshake rejection logs (`Sec-WebSocket-Accept not found`, `esp_ws_handshake_status_code=200`) because the fixture returns HTTP 200, not a WebSocket 101 upgrade. This is expected fixture behavior and still proves the client attempted the configured URI.
- Frame: same Wi-Fi OK startup screen hash as the gate-off run.

The pilot gate-off session (`50e99c19acfa4ed4ab991b1063584feb`) was not used for the result: its `wifi_auth` + `dhcp_lease` assertions satisfied and closed the observation window at DHCP, before a full absence check.

## Host-level test

`code/webrepl_gate_host_test.c` extracts `webrepl_read_server()`, `webrepl_should_start()` and `webrepl_build_uri()` verbatim from PR-head `webrepl.c` with mocked NVS/Wi-Fi symbols. It compiled with `-std=c11 -Wall -Wextra -Werror` and passed 14/14 checks:

- factory-style default with server only: disabled;
- `webrepl_en` 0 or 2: disabled;
- enabled with missing, empty or slash-only server: disabled;
- enabled with `example.test`: starts and builds `ws://example.test/ws/realtime?role=device&mac=<12 hex>`;
- trailing slash trimmed with `host:port`, and `ws://`/`wss://` schemes preserved;
- 127-char server accepted and resulting URI length 173 fits the 192-byte buffer;
- 128-char server rejected by the 128-byte server buffer;
- server removed after boot: URI build fails cleanly and clears the buffer.

One note: a scheme-only value such as `ws://` is accepted as non-empty and produces `ws://ws:/...`.

## WSS / TLS code-level check

See `evidence/wss-tls-check.txt`. PR head adds `wss://` to URI scheme detection, but the WebSocket client config is unchanged and still has no CA trust option. In the StickS3 build the certificate bundle is disabled and skip-verify is not set, so `esp-tls` rejects TLS setup with `ESP_ERR_MBEDTLS_SSL_SETUP_FAILED`. Runtime `wss://` validation was not run.

## Limits and rollback

- No physical hardware was flashed; all runtime evidence is from the virtual StickS3 profile.
- Only StickS3 was built and run. The other 12 boards with `WEB_REPL_ENABLE=1` and the ESP32-P4 MAC path were not built.
- The positive HTTP fixture returns 200 instead of a WebSocket 101 handshake; a complete REPL session over WebSocket was not exercised.
- Real cloud server behavior, MAC ownership and server-side authentication were not tested.
- No repository change was made; there is no patch to roll back.

# Virtual-device validation summary

Device Service profiles checked live on 2026-12-30:
- `cores3`: supported=true, creatable=true, backend_ready=true, runtime=esp32sim.
- Unit catalog `8encoder` (U153): implemented; address 0x41; registers counter 0x00..0x1F,
  button 0x50..0x57 (active low), switch 0x60, RGB 0x70..0x8A (9 x 3 bytes), firmware 0xFE;
  esp32sim hosts include cores3.

Probe firmware: code/enc8-rgb-cores3.yaml, compiled to factory.bin SHA256
`a2dbf03a66e5102a9c5b18c95ffe091d70b4b94fcd6bfa198ec90aa88fde9bae`.
Session mounted one `8encoder` Unit on `port-a` (SDA GPIO2, SCL GPIO1) with
counters `[0,0,0,0,0,0,0,0]`, pressed `[F,F,F,F,F,F,F,F]`, switch-on=true.
Session ID: `1dbab0a1464442edafe950c3217327ec`.

Probe actions after boot (8 s delay), using `LightState::turn_on()` with
`ColorMode::RGB`, brightness, transition 0, save false:

| Channel | Requested RGB / brightness | Guest I2C readback 0x70+(ch-1)*3 |
| --- | --- | --- |
| 1 | (1.0, 0.0, 0.0) / 1.0 | `FF0000` |
| 2 | (0.0, 1.0, 0.0) / 1.0 | `00FF00` |
| 3 | (0.0, 0.0, 1.0) / 1.0 | `0000FF` |
| 4 | (1.0, 1.0, 0.0) / 1.0 | `FFFF00` |
| 5 | (0.0, 1.0, 1.0) / 1.0 | `00FFFF` |
| 6 | (1.0, 0.0, 1.0) / 1.0 | `FF00FF` |
| 7 | (1.0, 1.0, 1.0) / 1.0 | `FFFFFF` |
| 8 | (1.0, 1.0, 1.0) / 0.5 | `242424` |
| 9 | (1.0, 0.25, 0.0) / 1.0 | `FF0500` |

`RGB_READBACK ok=1` logged for the 27-byte read of 0x70..0x8A.
After turning off channels 1 and 9:
`RGB_AFTER_OFF ok=1 ch1=000000 ch9=000000 ch2=00FF00`.

Component dump on boot: `M5Stack 8Encoder: Update interval: 20 ms`,
`Address: 0x41`, `Firmware version: 1`. No I2C error or component warning lines
appeared in the serial log.

Notes on expected values:
- Channel 8 white at brightness 0.5 gives `0x24` per component because the
  default ESPHome gamma correction factor is 2.8 (`0.5^2.8 * 255 ≈ 36.6`).
- Channel 9 red component 0.25 gives `0x05` for the same reason
  (`0.25^2.8 * 255 ≈ 5.2`), while green component 0.0 stays `00`.

Serial evidence: `06-session-serial.log` (ANSI-stripped, CRLF normalized to LF), 5666 bytes,
SHA256 `995390fc29a3f1b93150f08446a33bf1da1a2c0d12e2f0198ef69306ffcd8f94`.
Raw serial before ANSI stripping: 6300 bytes, SHA256
`d8d815096344ed39a2298eef6dfdb71b9243eea24b0249231193ecffe90aba1e`.

Boundary: esp32sim Unit inputs are fixed at session creation; the color writes
were produced by guest firmware through the component's real I2C path and read
back by the guest from the modeled registers. The model does not simulate
WS2812C optical output or electrical behavior.

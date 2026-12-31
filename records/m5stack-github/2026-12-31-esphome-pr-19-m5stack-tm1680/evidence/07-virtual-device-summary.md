# Virtual-device validation summary

## Live Device Service profile

`GET /api/v1/devices` returned a `corematrix` entry:

- `name`: CoreMatrix, `sku`: C158, `soc`: ESP32-C61HR8, `group`: esp32-c61
- `supported`: true, `creatable`: true, `backend_ready`: true
- `runtime`: esp32sim, `backend`: esp32sim-esp32c61
- `display`: `white-led-matrix`, width 16, height 16, driver TM1680, touch false
- peripheral status: partial; `corematrix-tm1680` model in catalog: address 0x72, capabilities display-output and framebuffer-capture, status simulated

## Session

- device: `corematrix`, runtime: `esp32sim`
- firmware_sha256 / firmware_id: `c67497da6cd90e1e3fa9d34978c55a3c15ab21cba84cf5630a53275a754429bf`
- session_id: `233db41d688b4d6cb6dcd6d8689fd8ad`
- serial markers: `S0_BEFORE_LEVEL`, `S1_ON power=1`, `S1_STABLE`, `S2_SET`, `S2_STABLE`, `S3_DUTY8_SET power=1`, `S3_DUTY8_STABLE`, `S4_OFF_SET power=0`, `S4_OFF_STABLE`, `S5_REON_SET power=1`, `S5_REON_STABLE`, `S6_HEX_SET bad=0 good=1`, `S6_HEX_STABLE`, `S7_PATTERN_SET ok=1`, `S7_PATTERN_STABLE`, `TEST_MARK done`

Probe behavior: display lambda draws pattern A for phase 0/1, pattern B for phase 2/3, and nothing for phase 4; `on_boot` controls level and `set_hex` calls. Frame capture occurs after each stable marker.

## Observed 16x16 frames

| Frame file | Trigger | Non-black pixels | Frame SHA256 |
| --- | --- | --- | --- |
| `frames/frame-S0_BEFORE_LEVEL.png` | 7 s of lambda drawing, no `set_level` call | none (all 256 black) | `f953fefc62ac75b9c15631c5ffbe4e234fc4e36d3bc98b972a971fb8fb1b5875` |
| `frames/frame-S1_STABLE.png` | pattern A at `set_level(1.0)` | 6 white: (0,0),(1,2),(3,14),(7,8),(8,8),(15,15) | `89256c2db9c781baea4c93f825dcb0c5939fa7a59c20d99a04d1c31d0c8e4b9d` |
| `frames/frame-S2_STABLE.png` | pattern B | 6 white: (0,15),(4,4),(5,5),(10,3),(12,12),(15,0) | `6692b49b802abc8bd32609c039292a3f7638c35e3661379fcdbb105c58b5f422` |
| `frames/frame-S3_DUTY8_STABLE.png` | pattern B at `set_level(0.5)` | 6 dim pixels RGB (123,125,123) at same coordinates | `305c44d16905156d1c310fa3396ca69b8f92d0b65dfa6c1d13f6ee0d02764b00` |
| `frames/frame-S4_OFF_STABLE.png` | `set_level(0.0)`, power switch off | none (all 256 black) | `f953fefc62ac75b9c15631c5ffbe4e234fc4e36d3bc98b972a971fb8fb1b5875` |
| `frames/frame-S5_REON_STABLE.png` | `set_level(1.0)` again | 6 white pixels identical to S2 | `6692b49b802abc8bd32609c039292a3f7638c35e3661379fcdbb105c58b5f422` |
| `frames/frame-S6_HEX_STABLE.png` | `set_hex(64 x 'F')` | all 256 white | `7c0cea95ddd259c4b4d95f6129b5ea18d7ff01425d96bf8e62a2965d4ee7250e` |
| `frames/frame-S7_PATTERN_STABLE.png` | `set_hex` known 64-char pattern `8000...0080...0001` | 3 white: (0,0),(0,8),(15,15) | `28c79b894aa698d32f56baa4356fffeb10cba947fd0490723638a0cc8faacc44` |
| `frames/frame-TEST_MARK.png` | final marker, same as S7 | 3 white: (0,0),(0,8),(15,15) | `28c79b894aa698d32f56baa4356fffeb10cba947fd0490723638a0cc8faacc44` |

## Interpretation

- Pixel bit order, row mapping, command init and frame writes match the M5GFX TM1680 reference: both 6-pixel patterns contain pixels in both byte columns, both nibble halves and across rows 0..15, and the frames match exactly.
- Duty 0.5 produces dimmed emitters at the same coordinates, confirming the PWM duty command path; duty 0 blanks the frame and logs power switch state 0; re-enabling restores the same frame and logs power switch state 1.
- `set_hex` rejects a short input (`bad=0`) and renders valid 64-character inputs (`good=1`, `ok=1`) exactly according to the row-major MSB-first frame definition.
- `S0_BEFORE_LEVEL` is the observed default behavior: normal display lambda rendering does not reach the panel while `duty_` stays 0, because `set_level()` was not called. This is the second review finding.

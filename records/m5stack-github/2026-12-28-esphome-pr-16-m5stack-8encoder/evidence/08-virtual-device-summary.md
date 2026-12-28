# Virtual-device validation summary

Device Service profiles checked live on 2026-12-28:
- `cores3`: supported=true, creatable=true, backend_ready=true, runtime=esp32sim.
- Unit catalog `8encoder` (U153): implemented; address 0x41; registers counter 0x00..0x1F,
  button 0x50..0x57 (active low), switch 0x60, firmware 0xFE; esp32sim hosts include cores3.

Probe firmware: code/enc8-cores3.yaml, compiled to factory.bin SHA256
`44b2be6deacd99cb61fc35815b548dd764a2880c11b0da51e2251370d90ea13a`.
Both sessions mounted one `8encoder` Unit on `port-a` (SDA GPIO2, SCL GPIO1).

## Session inputs and results

| Item | Session A | Session B |
| --- | --- | --- |
| Initial counters | [1000, -1000, 2147483647, -2147483648, 0, 5, -5, 100] | same |
| Initial pressed | [T,F,T,F,T,F,T,F] | [F,T,F,T,F,T,F,T] |
| Initial switch-on | true | false |
| Probe readback | ch1=1000 btn1=0 sw=1 fw=1 ok=1111 | ch1=1000 btn1=1 sw=0 fw=1 ok=1111 |
| Component dump | Address 0x41, Firmware version: 1 | Address 0x41, Firmware version: 1 |
| Button states | `b=10101010` | `b=01010101` |
| Switch state | `sw=1` | `sw=0` |

After boot, the probe wrote new counter values over I2C to 0x00..0x1F:
[1005, -1010, -2147483648, 2147483647, 200, -200, -5, 101].
Observed component publications (both sessions identical):
- ENC1=5 (+5 from 1000 to 1005)
- ENC2=-10 (-10 from -1000 to -1010)
- ENC3=1 (INT32_MAX -> INT32_MIN forward wrap)
- ENC4=-1 (INT32_MIN -> INT32_MAX reverse wrap)
- ENC5=100 (+200 clamped to max 100)
- ENC6=-100 (-205 clamped to min -100)
- ENC7 no second publication (counter unchanged, delta 0; initial 0 remained)
- ENC8=1 (+1)
Each channel initially published ENC1..ENC8=0 via publish_initial_value=true, then only changed
values were republished.

Serial SHA256 (ANSI-stripped evidence files):
- A: b3eaabfd0291aa59647bfa9d9d183aba7891894882f23869ea392ee0095d76e5
- B: a4cbe5cdcac2abe7cdb66a2c272d456b0c3e06f9629283cd3178310911e53fff
Raw serial before ANSI stripping: A 0722f60080542405d48f6fdb3b9b8aa70d9176b35c0db02ebe1ce6bac0e7fe02,
B 35f5c987658e84e9935da88b1e802b8451bdce5812ec087ac5eb20635a65e9ce; each 7879 bytes.

Boundary: esp32sim Unit inputs are fixed at session creation; the counter changes after
baseline were induced by a guest I2C write to the modeled counter registers (not external
controller edge injection). Buttons/switch used the creation-time fixtures; live button/switch
edges and physical encoder detents/electrical timing were not exercised.

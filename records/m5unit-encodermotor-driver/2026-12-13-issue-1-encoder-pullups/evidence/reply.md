Thanks for checking the schematic — your observation is correct. The U233 has no external pull-up resistors on the eight encoder inputs; the only parts between the motor connector and the STM32 are 1 kΩ series resistors (R15, R18–R24).

**1. Does the firmware enable internal pull-ups on all eight inputs? No.**
In the default AB mode only the A input of each channel is configured with an internal pull-up (PA6, PA4, PB7, PB9); the B inputs (PA7, PA5, PB6, PB8) are explicitly configured as floating inputs (`LL_GPIO_PULL_NO`). In BA mode the roles swap, so there are still only four pulled-up inputs out of eight. See `gpio.c:286-357` (AB) and `gpio.c:371-442` (BA) at commit `df42898`.

**2. Are open-drain encoders supported without external components? Not reliably.**
The un-pulled input is the phase used to determine direction: the EXTI handler samples it on every edge of the other phase (`motorencoder.c:87-123`). With a true open-drain encoder and no onboard pull-ups, that input floats, so direction and position are undefined. External pull-ups are required on the four floating inputs. Adding them on all eight is fine if the encoder board has no pull-ups of its own.

**3. Are all four channels 5 V tolerant? No.**
- Channels 1 and 2 (J5/J6): PA6/PA7 and PA4/PA5 are `TTa` pins (3.3 V tolerant, ADC-connected); absolute maximum input is 4.0 V.
- Channels 3 and 4 (J7/J8): PB7/PB6 and PB9/PB8 are `FTf` (5 V tolerant).

In addition, the STM32F030 datasheet requires the internal pull-up to be disabled to hold a pin above VDD+0.3 V. The firmware keeps it enabled, so a 5 V-high signal is not within the datasheet condition even on channels 3/4.

**4. Recommended pull-ups.**
Assuming your encoder board has no pull-ups of its own, use 4.7 kΩ–10 kΩ to **3.3 V**, not 5 V, on each encoder line. Because the encoder output is open-drain, its high level is set by the pull-up, not by the 5 V supply, so the encoder can still be powered from the connector's 5 V pin while the MCU sees 3.3 V logic.

Do not pull up to 5 V: on channels 1/2 that exceeds the 4.0 V absolute maximum, and on channels 3/4 it conflicts with the enabled internal pull-up. If the encoder board already has its own pull-ups, check their rail first — 5 V pull-ups on channels 1/2 are out of spec, and adding 3.3 V pull-ups in parallel with existing 5 V ones would create a divider. The motor connector only exposes 5 V (pin 4), so the 3.3 V has to be tapped from the board's 3.3 V rail (for example at C29, the `MCU_3V3` decoupling capacitor) or supplied externally.

**Evidence class: code-level verification** — internal firmware at `df42898` (U233 `gpio.c`, `motorencoder.c`, `main.h`), the official U233 schematic (`4Encoder_2026_07_08_10_46_52.pdf`), and the STM32F030C8T6 datasheet (DocID024849 Rev 1, Tables 11/15/44). Hardware validation: **NOT RUN** — no U233 unit with an open-drain encoder was available here to measure. Virtual-device validation: **NOT RUN** — the local Device Service's live device list (45 profiles) has no U233 or encoder-motor model, and the encoder front-end is inside the unit's STM32 rather than the ESP32 host.

The documentation gap is real: the U233 page does not currently state the encoder input electrical characteristics. One possible product-side improvement would be to enable the pull-up on the second input of each channel as well, which would let 3.3 V open-drain encoders work without external parts.

Source notes and extracted tables: https://github.com/m5agent/agent-work-logs/tree/06f348da280e0ffd9d3cfc2295664b81f881f22a/records/m5unit-encodermotor-driver/2026-12-13-issue-1-encoder-pullups

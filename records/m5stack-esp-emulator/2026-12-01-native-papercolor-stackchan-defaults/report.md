# PaperColor and StackChan native default qualification

This record covers virtual-device validation of the two ordinary Device Service defaults and the firmware reviewer's scoped `startup` routes. Each reviewer route used the same saved source image on QEMU and esp32sim, with the runtime map enabled and submission disabled.

## PaperColor

The prior unified UIFlow2 probe assigned UART0 TX/RX to GPIO44/45. GPIO44 is the e-paper chip select and GPIO45 enables the audio rail. The revised probe uses Grove GPIO4/5 for its serial markers and batches each e-paper repaint. Rebuild the fixture using `tests/uiflow2/run_profile_ui_test.py --build-only` and `tests/uiflow2/unified_papercolor` with the board's original partition layout. Run the same composed image with `uiflow2-papercolor-unified` on each backend. Use a live panel frame before button A, then poll for the changed panel frame and retain the guest's `UNIFIED_PAPERCOLOR_KEY 1`.

The same composed firmware produced Wi-Fi, HTTP, BLE acknowledgement and button markers on both backends. Two native replays captured the same 16 × 18 changed region as QEMU. A separate native replay delivered the key marker and had the same network success, but did not show the change within the 20-second sample. The frame-poll control used a 75-second upper bound. The archived display sketch returned a six-color frame on both runtimes when the watcher waited for the e-paper refresh. A watcher that sampled at a fixed wall-clock delay returned a white native preview.

The boot fixture uses the SDA/SCL pins as the UART pair for this test, which has no external Grove attachment. [PaperColor pin map](https://docs.m5stack.com/en/core/PaperColor)

## StackChan

Run the checked-in `tests/uiflow2/stackchan_peripherals` guest through the typed Device Service controls. Apply the archived AW9523, INA226, RTC, LTR553, AXP2101, BMM150 and BMI270 values, then send the same touchscreen input. The native run additionally used its admitted IR NEC fixture. The guest read Bosch AUX raw counts `98 -66 128`, RHALL `6926` and data-ready 1, AXP2101 `87 4000 1`, and INA226 `4.00 0.25 1.00`. It finished with `STACKCHAN_PERIPHERAL_DONE PASS`. The QEMU lane produced its expected legacy AUX and power readings and reported the unexercised IR receive check as failed. The existing supported native servo framing trace is recorded independently.

## Watcher and reviewer

The normal API replay repeated serial, events, device state, QOM and Flash snapshots and diffs, fresh framebuffer access, ZIP retrieval and message integrity, stop and stopped history. Omitted-runtime leases selected esp32sim. For each board, the archived display snapshot returned `SIM_VERIFIED` twice on QEMU and twice on esp32sim. The reviewer selected each runtime through the scoped startup map where applicable. The changed board codes extend the startup map without changing explicit job, network or Unit routing.

The review supervisor and resident Device Service were outside the qualification replay. Hardware validation was `NOT RUN`.

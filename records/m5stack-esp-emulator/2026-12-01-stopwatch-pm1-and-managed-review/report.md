# StopWatch PM1 and the managed STA verdict

## PM1 pull-up to external low

The original UIFlow2 M5PM1 driver configures GP1 as a pulled-up input. On the first external low, esp32sim compared the raw uninitialized external bit with zero. It skipped the falling edge despite the guest-visible pull-up. Resolve the old input level from the pull field until an external level is present. The unit test writes the actual registers and verifies that a second low does not retrigger the flag.

Compose the `tests/uiflow2/stopwatch_m5pm1_full` source on the pinned stock layout. In a normal Device Service lease, await `STOPWATCH_M5PM1_READY`, apply GPIO bits 29 and the same ADC, temperature and wake inputs, and send A followed by a short power-key pulse. Read the I2C values through the guest serial markers and close the lease. The exact candidate source is `d1d1bb1ea864fc49426496757543f9ed4880b224` from fork base `95b970d526e7335188c3ea237819f7c7e1bcb089`.

The candidate replayed GPIO IRQ `0x02` and `STOPWATCH_M5PM1_DONE PASS` twice. The same native base returned IRQ `0x00` and failed. The local QEMU control returned IRQ `0x02` and passed. The established separate speaker power-cycle docs defect remains observable in the S3-B Arduino batch.

## Saved Demo Plus STA review

The earlier exact managed guest completed DHCP DISCOVER, OFFER, REQUEST and ACK. The guest logged the same leased address. The finalized Ethernet capture counted zero bidirectional TCP payload streams and zero bidirectional UDP payload streams. Those counters explain why the generic transport outcome was `E_NETWORK_PARTIAL`. The original Demo Plus version describes Wi-Fi settings, and the saved run exercised that screen. The capture does not support assertions about DNS, HTTP or MQTT.

The local reviewer experiment binds the saved firmware digest, isolated NVS, completed input plan, finalized capture, worker isolation, completed DORA and the matching guest lease to the same stopped session. Applying the new check to the earlier capture passes. Suppressing the guest lease marker leaves it partial. Three fresh managed Linux snapshots used the existing permitted worker scope. They hit guest startup watchdog or double-exception failures before the first timed setup step. A QEMU DNS or payload verdict cannot be obtained from those runs. The classifier remains a local candidate and issue #238 remains open.

All results are virtual-device validation. The tests ran with submission disabled.

# Code-level verification and protocol cross-check

Base/head: m5-dev @ e373ddcfe19e00bdc3915162489988971fc1f1ae -> PR head @ 33899011c468870c6a5b0b08a1208966fd8c192f.

## Register path and mapping

| Item | Unit 8Angle model / existing component | PR implementation | Result |
| --- | --- | --- | --- |
| I2C address | 0x43 (U154) | `i2c_device_schema(0x43)` unchanged | consistent |
| ADC12 registers | 0x00..0x0F, 8 x int16 LE | switch read at 0x20; channel registers `0x00 + (sample-1)*2`; `encode_uint16(data[1], data[0])` (little endian) | consistent |
| Switch register | 0x20, 0/1 | read before sampling (sample 0) and after all channels (sample 9); values >1 rejected | consistent |
| RGB registers | 0x30..0x53, 9 x RGBA | never written in virtual mode; probe readback stayed `00000000` | consistent with PR scope |
| I2C transaction | register select then STOP, separate read | `write(&reg, 1)` then `read(data, len)` in one loop iteration | matches existing convention used by component |

## Behavior logic

- Knob-to-brightness formula: `pending = 100 - (raw * 100 + 2047) / 4095`, giving raw 4095 -> 0%, 3071 -> 25%, 2048 -> 50%, 1024 -> 75%, 0 -> 100% (clockwise increases brightness because the Unit ADC decreases).
- Polling: one register per main-loop iteration; cycle start time is used for the update interval; initial `wait_ms_` is 5000 ms (same as upstream PR #24382), retry after failure is 1000 ms.
- Switch priority: switch=0 calls `disable_()`, marks controller disabled, and `enforce_off()` turns every channel off with a zero transition; remote `turn_on()` calls invoke `write_state()`, which calls `enforce_off()` while disabled, so rejected calls never reach on state.
- Transition handling: a custom `VirtualLightState` installs remote-value and target-reached listeners in its constructor, so an in-progress turn-off fade is forced off immediately when the switch is off or communication fails.
- Recovery: read/validate failure sets status warning, disables lights, resets sample counter and waits 1000 ms; successful cycle clears the warning.
- Configuration validation:
  - `virtual_lights:` requires at least one virtual light on the same hub.
  - Virtual mode rejects RGB light, sensor or binary_sensor entries using the same hub.
  - One virtual light per channel; channel range 1..8.
  - `type: virtual` without parent `virtual_lights:` is rejected.

## Notes

- No blocking functional defect found in the source logic; runtime behavior matched expectations on the virtual device.
- The PR-specific CI failure is in `tests/components/m5stack_8angle/test_virtual_lights.cpp` under the ESP32-IDF clang-tidy job (see evidence/09-ci-triage.md).
- `tests/components/m5stack_8angle/light/__init__.py` adds the `USE_M5STACK_8ANGLE_VIRTUAL_LIGHTS` define only for the host C++ unit-test manifest; clang-tidy does not apply that override to the standalone test file.

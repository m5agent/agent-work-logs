# CI triage (run 52208797582, m5stack/esphome PR #17)

## PR-specific failure (blocking)

Job: `Run script/clang-tidy for ESP32 IDF` (failure)

Changed files included `tests/components/m5stack_8angle/test_virtual_lights.cpp`.
clang-tidy emitted compile errors for that new test file because
`esphome/components/m5stack_8angle/light/virtual_lights.h` declares the classes inside
`#ifdef USE_M5STACK_8ANGLE_VIRTUAL_LIGHTS`:

```
tests/components/m5stack_8angle/test_virtual_lights.cpp:71:3: error: unknown type name 'VirtualLights'
tests/components/m5stack_8angle/test_virtual_lights.cpp:72:14: error: use of undeclared identifier 'AngleLight'
tests/components/m5stack_8angle/test_virtual_lights.cpp:75:14: error: use of undeclared identifier 'VirtualLightState'
tests/components/m5stack_8angle/test_virtual_lights.cpp:201:3: error: unknown type name 'VirtualLights'
tests/components/m5stack_8angle/test_virtual_lights.cpp:202:3: error: unknown type name 'AngleLight'
tests/components/m5stack_8angle/test_virtual_lights.cpp:203:3: error: unknown type name 'VirtualLightState'
```

The new `tests/components/m5stack_8angle/light/__init__.py` adds the define only as a test manifest
`to_code` override for the host unit-test build; the standalone clang-tidy compile of the test file
does not receive it. Existing repository tests gated on a compile-time define place an explicit
`#define USE_...` at the top of the test file, e.g.
`tests/components/ble_device_base/test_scan_response_merger.cpp`.

## Other CI jobs

- `Test components batch (m5stack_8angle)`: component config validation/compile printed
  `componenttestesp32idf: OK`; job marked failure only at the post-step
  `ccache: command not found` (inherited runner tooling issue).
- `Build PR branch for memory impact`, `Run C++ unit tests`, clang-tidy for all other targets:
  success.
- Failing `Check lint and formatting`, `Run script/ci-custom`, `Check pylint`, all pytest jobs,
  and `Test downstream esphome/device-builder` logs contain no `m5stack_8angle` or `virtual_lights`
  references (pre-existing base files, `xiao_ble` downstream manifest, and existing component DOMAIN
  assertions; environment log had no failures in this PR's files).

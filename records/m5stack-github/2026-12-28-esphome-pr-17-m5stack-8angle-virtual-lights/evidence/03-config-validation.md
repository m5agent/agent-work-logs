# Configuration validation (ESPHome 2026.11.0-dev from PR head)

## Positive: probe example (angle8-cores3.yaml)
```
INFO Configuration is valid!
```

## Negative cases (all exit 2 with expected messages)

| File | Configuration | Result message |
| --- | --- | --- |
| neg-no-light.yaml | `virtual_lights: {}` without virtual light | `virtual_lights requires at least one virtual light.` |
| neg-rgb-conflict.yaml | virtual mode + default RGB light on same hub | `Virtual lights require exclusive access to this Unit 8Angle.` |
| neg-sensor-conflict.yaml | virtual mode + sensor on same hub | `Virtual lights require exclusive access to this Unit 8Angle.` |
| neg-dup-channel.yaml | two virtual lights on channel 1 | `Each channel can only be assigned to one virtual light per Unit 8Angle.` |
| neg-virtual-without-hub.yaml | `type: virtual` without `virtual_lights:` on hub | `Enable virtual_lights on the parent m5stack_8angle hub.` |

The component test config (`tests/components/m5stack_8angle/common.yaml`) has both a default RGB hub
and a separate 0x44 hub with `virtual_lights: {}` and eight virtual lights; it validated in all three
component config runs.

# Configuration validation

Environment: ESPHome 2026.11.0-dev from PR head `57125b0f73998fd0a185ebe0d31957142a3a3149`.

| Config | Command | Result |
| --- | --- | --- |
| `code/enc8-rgb-cores3.yaml` | `esphome config` | exit 0, `Configuration is valid!` |
| `code/neg-channel0.yaml` | `esphome config` | exit 2, `value must be at least 1.` at `channel: 0` |
| `code/neg-channel10.yaml` | `esphome config` | exit 2, `value must be at most 9.` at `channel: 10` |
| `code/neg-dup.yaml` | `esphome config` | exit 2, `Each 8Encoder RGB light channel can only be configured once per hub.` |
| `code/neg-nochannel.yaml` | `esphome config` | exit 2, `'channel' is a required option for [light.m5stack_8encoder].` |

Full logs for the valid and negative cases are in `code/config-valid.log` and
`code/neg-*.log`.

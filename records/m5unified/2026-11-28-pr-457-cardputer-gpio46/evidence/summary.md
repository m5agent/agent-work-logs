# GPIO46 register summary (after `M5.begin()`)

Fields read from the device serial console:

- `EN46` = `GPIO_ENABLE1_REG` (0x6000402C) bit 14
- `OUT46` = `GPIO_OUT1_REG` (0x60004010) bit 14
- `IN46` = `GPIO_IN1_REG` (0x60004040) bit 14 (resolved input level)
- `OD` = `GPIO_PIN46_REG` (0x6000412C) PAD_DRIVER bit 2 (1 = open drain)
- `IE`/`PD`/`PU` = `IO_MUX_GPIO46_REG` (0x600040BC) FUN_IE bit 9 / FUN_PD bit 7 / FUN_PU bit 8

Cold boot, no prior pin state:

| board (runtime) | build | EN46 | OUT46 | OD | IE | PD | IN46 |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Cardputer ADV (esp32sim) | base 24a3535 | 1 | 1 | 0 | 1 | 0 | 1 |
| Cardputer ADV (esp32sim) | PR 3ee22c7 | 1 | 1 | 1 | 1 | 1 | 1 |
| Cardputer (esp32sim) | base 24a3535 | 1 | 1 | 0 | 1 | 0 | 1 |
| Cardputer (esp32sim) | PR 3ee22c7 | 1 | 1 | 1 | 1 | 1 | 1 |
| PaperMono (qemu) | base 24a3535 | 1 | 1 | 0 | 1 | 0 | 1 |
| PaperMono (qemu) | PR 3ee22c7 | 1 | 1 | 1 | 1 | 1 | 0 |

`M5.begin()` after the application had already left GPIO46 as a push-pull high output
(the saved-state case the PR describes):

| board (runtime) | build after `M5.begin()` | EN46 | OUT46 | OD | IE | PD | IN46 |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Cardputer ADV (esp32sim) | PR 3ee22c7 | 1 | 1 | 1 | 1 | 1 | 1 |
| Cardputer ADV (esp32sim) | restore-only comparison | 1 | 1 | 0 | 1 | 0 | 1 |
| PaperMono (qemu) | PR 3ee22c7 | 1 | 1 | 1 | 1 | 1 | 0 |
| PaperMono (qemu) | restore-only comparison | 1 | 1 | 0 | 1 | 0 | 1 |

Notes:

- M5GFX 0.3.0 `pinMode(input_pulldown)` (`src/lgfx/v1/platforms/esp32/common.inl:619-655`)
  enables open drain for non-output modes, drives the output high and *sets* the output
  enable bit. The pad is therefore released as open-drain high-Z, not by clearing
  `GPIO_ENABLE1`. That is why `EN46`/`OUT46` stay 1 in every PR run.
- The esp32sim GPIO model resolves a pin as `(out & enable) | (pulls & !enable)` and does
  not model `PAD_DRIVER`, so Cardputer/Cardputer ADV still read `IN46=1` after the fix.
  The qemu-backed PaperMono profile resolves the released pin low (`IN46=0`).

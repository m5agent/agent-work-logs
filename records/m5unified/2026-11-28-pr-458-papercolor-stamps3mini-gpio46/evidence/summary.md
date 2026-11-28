# Evidence summary

Raw UART output from the local Device Service sessions. All runs use the `qemu` runtime.

`en/out/in` are `GPIO_ENABLE1` / `GPIO_OUT1` / `GPIO_IN1` bit 14 (GPIO46) or bit 13 (GPIO45);
`od` is `GPIO_PINn.PAD_DRIVER`, `ie/pd/pu` are `IO_MUX FUN_IE/FUN_PD/FUN_PU`.

## PaperColor (board 28)

| stage | base | PR |
| --- | --- | --- |
| after `M5.begin()` | EN=1 OUT=1 IN=1 OD=0 PD=0 | EN=1 OUT=1 IN=0 OD=1 PD=1 |
| `Speaker.end()` before playback | EN=1 OUT=0 IN=0 OD=0 PD=0 | EN=1 OUT=0 IN=0 OD=0 PD=0 |
| `Speaker.begin()` | EN=1 OUT=1 IN=1 OD=0 | EN=1 OUT=1 IN=1 OD=0 |
| `Speaker.tone(440, 200)` | EN=1 OUT=1 IN=1 OD=0 | EN=1 OUT=1 IN=1 OD=0 |

GPIO45 stays `EN=0 OUT=0 IN=0 OD=0 PD=1` after `M5.begin()` in both builds.

## PaperColor old-order replay (PR build)

| stage | EN | OUT | IN | OD |
| --- | --- | --- | --- | --- |
| after `M5.begin()` | 1 | 1 | 0 | 1 |
| old order step 1: `pinMode(46, output)` | 1 | 1 | 1 | 0 |
| old order step 2: `gpio_lo(46)` | 1 | 0 | 0 | 0 |

## StampS3Mini forced fallback (board 155)

| stage | base | PR |
| --- | --- | --- |
| before `M5.begin()` (input-pull-up) | EN=1 OUT=1 IN=1 OD=1 PU=1 PD=0 | same |
| after `M5.begin()` | EN=1 OUT=1 IN=1 OD=0 PU=0 PD=0 | EN=1 OUT=1 IN=1 OD=1 PU=1 PD=0 |

## StackChan restore control (board 27)

| stage | EN | OUT | IN | OD | IE | PD | PU |
| --- | --- | --- | --- | --- | --- | --- | --- |
| before `M5.begin()` (input-pull-up) | 1 | 1 | 1 | 1 | 1 | 0 | 1 |
| after `M5.begin()` | 1 | 1 | 1 | 1 | 1 | 0 | 1 |

# Virtual device summary

- Live profile: `papercolor`, `name=PaperColor`, `soc=ESP32-S3R8`, `sku=C151`,
  `supported=true`, `creatable=true`, `backend_ready=true`, `runtime=esp32sim`,
  `peripheral_status=simulated`, `display=E Ink Spectra 6 400x600`, `flash_size=16777216`
- Runtime identity: commit `ae609f38055f7944609a2bb8a48d1eac38beb343`, binary SHA-256
  `9aa658c4290cd04fd1d4727dd1cf9cdeda9238be757381771f12f415e6d0c12f`, ROM SHA-256
  `c0ce0f338d1de1bdc6efbef1591779a2a42c1ab7d759d3c6ae8ae63a7dd34cfd`
- No `papercolor-max` profile exists in the live device list.

## Session 1: unmodified merged image

- Session: `bbd3e1fd10284ca685bcc2f644cdd8cb`
- Firmware/artifact: `355aa2e3f70c43bce15113085e4325c6cb11f3b9d7f8abb6e1401b35908bbcf1`
- Observation: booted to first-boot guide; serial showed `[Autodetect] board_M5PaperColor`,
  `Display: board=28 rot=3 logical=600x400`, `First boot guide display result: 1`,
  `Refresh complete`, then `guest_poweroff` (the firmware intentionally calls `hal.powerOff()`
  at the end of the first-boot guide path). No panic/assert.

## Session 2: NVS fixture local mode

- Session: `d0b98978a61b49a39185aab05859c4ea`
- Firmware/artifact: `01cea1359040dd554df2f1d3d24f5e09db782c2a2fdae6c2c91dc487cb5a9a48`
- NVS fixture: `first_boot_done=1`, `rotation=1`, `auto_slide=0`, `interval=60`,
  `cur_mode=mode_1`, `boot_sound=1`, `prompt_sound=1`, `low_power=0`
- Boot: `first_boot_done=1 current_mode='mode_1' rotation=1`, `Started LOCAL mode`,
  `Default mode: mode_1`, `TinyUSB Driver installed on port 0`,
  `papercolor server ready, 22 routes`
- Initial SD: blank 64 MB SIMSD, local slideshow found 0 photos.
- QOM `/machine/board/sd` `sd-card-present=false`: storage switched from SD to SPI flash
  (`hal_storage: Mount start/Mount complete`, TinyUSB driver reinstalled), 4 photos found.
- Input `kind=button, control=a, action=tap`: `Pending -> [1/4]: /data/imaged001.png`,
  `Refresh start`, `Refresh complete`; captured 400x600 PNG SHA-256
  `2e19fa2c59bdf85a035975d2af8456ca9014ebeb2a606f6a1b9bc61b3181d35a`.
- QOM `/machine/board/sd` `sd-card-present=true`: storage switched back to SD and TinyUSB
  driver reinstalled; session remained `running`, `guest_progress.reset_count=0`,
  `last_reset_reason=null`, no panic/assert/reboot.
- Session stopped with history retained; virtual flash not retained.

## Limits

- Classic PaperColor C151 only; PaperColor Max default album, SDMMC and PM1 paths were not run.
- No virtual USB host MSC packet injection for PaperColor; TinyUSB driver install and
  descriptor output were observed, but host MSC commands and WRITE(10) handoff were not sent.
- SoftAP client HTTP API routes were not exercised through a virtual station.

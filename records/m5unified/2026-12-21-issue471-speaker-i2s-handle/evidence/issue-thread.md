# Issue metadata (captured 2026-12-20 UTC)

- Repository: m5stack/M5Unified
- Issue: #471
- Title: [feat] Speaker_Class: why is `_spk_i2s_handle[i2s_port]` private ?
- Author: tobozo
- Created: 2026-12-20T19:14:40Z
- State: OPEN
- Comments at capture: 0
- Labels: none
- Language: English
- Referenced source commit in body:
  f1a571ffcd63816153c429d3d3711f63ff7e9334
- Body context:
  - Device: M5Tab5
  - Project: T-HMI-C64 (C64+SID emulator)
  - Author says the timed audio loop did not work nicely with M5.Speaker.playRaw(),
    switched to i2s_channel_write(), and had to access the internal I2S handle.
  - Author asks whether getters should be added or `_spk_i2s_handle` made public.

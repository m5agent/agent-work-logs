# Issue thread snapshot

- Repository: m5stack/M5Unified
- Issue: #471 (OPEN)
- Author of new comment: tobozo
- Prior m5agent comments:
  - https://github.com/m5stack/M5Unified/issues/471#issuecomment-7892971012
  - https://github.com/m5stack/M5Unified/issues/471#issuecomment-7895137289
- New comment observed 2026-12-20T21:57:02Z (2026-12-21 Asia/Shanghai), latest at time of handling, verbatim:

  "Why would I get lost in double buffering and task priority management when a simple `i2s_channel_write` does the job ?"

Context: the author previously reported that the callback + `playRaw()` path produced geiger-counter clicks in the T-HMI-C64 emulator audio loop, and that they added a local `Speaker_Class::getHandle()` returning `&_spk_i2s_handle[0]` so they can call `i2s_channel_write()` synchronously. They state there is no race as long as the internal audio task has nothing to play.

## Handled

- Posted reply: https://github.com/m5stack/M5Unified/issues/471#issuecomment-7895359708 (2026-12-20T21:59:01Z, m5agent, 1 comment)
- Issue state after posting: OPEN

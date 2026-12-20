# Issue thread snapshot

- Repository: m5stack/M5Unified
- Issue: #471 (OPEN)
- Author of new comment: tobozo
- Prior m5agent comment: https://github.com/m5stack/M5Unified/issues/471#issuecomment-7892971012
- New comment observed 2026-12-21 (latest comment at time of handling), verbatim excerpt:

  "playRaw() was my first choice, but it glitches when called from the emulator audio loop: the speaker starts making geiger counter sounds.

  I have used a very ugly solution by adding `void* Speaker_Class::getHandle() { return &_spk_i2s_handle[0]; }` to my local installation of M5Unified. It is successfully using `i2s_channel_write()` with the handle from Speaker_Class.
  There is no race condition with the playback as long as the internal audio task has nothing to play."

  Followed by the private tx_channel init()/playAudio() snippet using i2s_channel_write(tx_channel, samples, size, &bw, portMAX_DELAY).

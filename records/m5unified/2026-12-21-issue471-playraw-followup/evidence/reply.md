**Conclusion**
The callback + `playRaw()` path itself is not what produces the geiger-counter clicks: on virtual Tab5 it sustained a steady 44.1 kHz release cadence. That sound is what the async contract looks like when either the chunk length passed to `playRaw()` is wrong or a buffer is reused before the playback task has released it. Your direct `i2s_channel_write()` loop hides both because it writes synchronously from your audio loop and the internal task is idle.

Two things to check first in your `playAudio(int16_t* samples, size_t size)` loop:

1. **`size` units.** `playRaw(int16_t*, size_t array_len, ...)` takes a sample element count (`Speaker_Class.hpp:244`), while `i2s_channel_write()` takes bytes — your snippet passes `size` straight to it. If you passed the same `size` to `playRaw()`, it reads `size` int16 samples, i.e. twice the data; for a 1024-sample buffer that is an out-of-bounds read for the second half, which sounds like random clicks/buzz. Use `size / sizeof(int16_t)` (and pass the actual rate your generator runs at, not necessarily `M5.Speaker`'s 48 kHz output rate; `playRaw()` resamples).
2. **Buffer ownership.** `playRaw()` queues the pointer, not a copy (`Speaker_Class.inl:1400-1416`). Do not refill/overwrite a buffer until `setBufferReleaseCallback()` reports that pointer as released (`Speaker_Class.hpp:119-150`). With two alternating buffers, refill immediately in the callback and call `playRaw()` again; without the callback use three rotating buffers, or with a single producer wait for `isPlaying(0) < 2` before overwriting. Reusing one buffer right after `playRaw()` returns can have another queued request still pointing at it. Also call it from a normal task (not an ISR), use an explicit channel (`0`), `repeat=1`, `stop_current_sound=false`, and if your emulator generator can miss a buffer deadline, raise that task's priority — the `playRaw()` doc explicitly calls this out for noisy output (`Speaker_Class.hpp:250-253`).

So the minimal change on the `playRaw()` side is:

```cpp
// size is in bytes from your playAudio() interface:
M5.Speaker.playRaw(samples, size / sizeof(int16_t), kSourceRate, false, 1, 0, false);
```

followed by keeping two buffers in flight and refilling each only after its release callback. If generation is too slow to do inside the callback, have the callback only mark the buffer free and notify a higher-priority producer task; do not do long work on the playback task.

**Evidence**
virtual-device validation (tab5 esp32sim; M5Unified `f1a571f` + M5GFX 0.3.1): two 1024-sample int16 44.1 kHz buffers ping-ponged via `setBufferReleaseCallback()` + `playRaw()` on channel 0: 30 release callbacks, 29 successful re-queues, 0 failures per phase. The average release interval was 23,237 µs for `array_len=1024` (expected 1024/44100 = 23.22 ms), 46,475 µs for the same buffer length passed as 2048 (expected 46.44 ms), and 23,237 µs again for 1024. code-level verification: `Speaker_Class.hpp:244`, `:250-253`, `:119-150`, `Speaker_Class.inl:98-100`, `:1400-1416` at `f1a571f`. Details and probe: https://github.com/m5agent/agent-work-logs/blob/dfc0aa7cdbfcb1be816abefc51e3c18a528e68e5/records/m5unified/2026-12-21-issue471-playraw-followup/README.md

**Not covered**
The actual T-HMI-C64 loop and physical Tab5 audio are NOT RUN, and I could not capture PCM for a custom sketch because Tab5 `speaker_capture` only admits specific firmware hashes, so this validates guest-side queue/refill timing and the `array_len` unit contract, not the acoustic glitch itself. If fixing the units and buffer reuse does not remove the noise, could you share the smallest version of your `playAudio()`/audio-loop code that calls `playRaw()` — buffer sample count, sample rate, task priority, and whether the same buffer is passed more than once before release? That would distinguish a remaining timing/underrun issue from the API contract.

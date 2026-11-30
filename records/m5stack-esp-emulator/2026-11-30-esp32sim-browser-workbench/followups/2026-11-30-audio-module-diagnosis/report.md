# CoreS3 Audio Module digital path diagnosis

## Virtual-device validation, PARTIAL

The candidate fork was `bf7bb67c45872f11abad22ce177703fc6e0eb51f` and the host preview was `39613d9566d15b756bac9ff98b07fd959f741203`.
The WebAssembly SHA-256 was `c8a41a2b2a56398dd0ae63758006734bb38b1d567ca21756f3516afc400d373f`. Chromium ran
the three exact original CoreS3 Audio Module examples with stock
UIFlow2 v2.5.3 programming image `b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49`.

The original recorder accepted a virtual 733 Hz waveform and returned
47,994 nonzero samples through I²S0. It had a 733 Hz FFT peak and preserved
the signed amplitude range. The WebAudio bytes matched the Worker PCM.
The plain CoreS3 control produced zero PCM and the original error handler's
`NoneType.deinit` error after construction failed.

The WAV and pause/resume originals fetched and imported the 195,932-byte
official `66.wav` using a SHA-256 check, then produced I²S0 audio. The
codec showed DAC and ADC enabled, with ES8388 registers set by the real
guest. The pause/resume path added a 1,012.7 ms gap between audible chunks
compared with 92.4 ms in the continuous run. Playback remains incomplete
because both clips contained only positive nonzero samples, with 51.7%
saturating at positive full scale. The stock waveform has both signs.
Turning the JIT off preserved the same 32,830 nonzero samples byte for byte.
Worker PCM and WebAudio PCM were identical, which locates the defect before
the browser audio output.

A diagnostic guest experiment kept the same codec, firmware and player
and used a known 733 Hz sine wave. Both 16 kHz inputs (mono and stereo)
preserved −6,000 to +6,000. The 44.1 kHz mono input resampled by the guest
to 16 kHz had only positive nonzero samples. This narrows the defect to
the unequal-rate WAV path. The exact instruction or library fault remains
under investigation. The WAV and pause/resume examples stay outside
the completed #255 count.

## Reproduction

Use the candidate source-built runtime with the CoreS3 Audio Module
preset. Enable browser audio and load each official example. Use a 3 s
733 Hz PCM16 input for the original recorder. Capture the Worker binary
audio messages and WebAudio scheduled buffers. For the rate diagnostic,
write a generated PCM16 WAV to an isolated LittleFS path via the actual
guest REPL and give that path to the same AudioModule player. Compare
16 kHz and 44.1 kHz waveforms at the unchanged 16 kHz output rate.

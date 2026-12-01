# CoreS3 RF433T, Finger and PDM Unit examples

The browser ran the three unchanged UIFlow2 originals with their three detached controls. All six Workers closed. Virtual-device validation used host `ed9b8d864d485b0198ab0fdcadbe3614409c81de`, fork `8c428b8b8971a8f46309b7f405d61a66ec040cc3`, WASM `49fbd7a0cfbe1908d9b0449a5b36fd0daf9053074058f62596df0cc698a55ec6`, manifest `86e32cbd3c8f31bf8cf86c684daceed2b09b5195383971c879a73f09f0f1ea04` and CoreS3 v2.5.3 Flash `b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49`.

- RF433T used the CoreS3 Port B GPIO9 RMT controller. Two power-key callbacks transmitted 49 symbols each at 1 MHz. The fixture decoded `00 00 01` and `00 00 02` and OCR independently found Count 1 and Count 2. The detached original changed its display following the same inputs and had no fixture packet observation.
- Finger used the FPC1020A packet path on UART1, TX GPIO17 and RX GPIO18 at 19,200 baud. Sample A enrolled one synthetic user. Sample B drew `no macth`, while sample A drew `macth` in the unchanged spelling of the original. The detached original warned that the device was missing and rejected the sample command.
- PDM used Port A GPIO1 clock and GPIO2 data on I²S0, followed by I²S1 speaker playback. The original showed recording, playing and done. The supplied 733 Hz tone produced 95,750 nonzero output samples with a spectral share of 0.99859. WebAudio scheduled all 413,731 captured speaker samples. The same input on stock CoreS3 yielded a silent 410,563-sample clip.

The first RF433T export lacked the 49-symbol packet in its single-block observer. Bounded retention of the symbols consumed by the controller preserved the exact timings across block refill. An intermediate compile failed on a private pin constant and was corrected. The first Finger export was missing the profile admission entry and created no Worker. The later attached and detached controls used a new export that included the profile.

The fork passed 2,097 workspace tests, both Clippy lanes, four sentinels, CoreS3 15/15, ADV 11/11 and Tab5 25 PASS. The Tab5 Speaker source defect and two unavailable sketches are listed in the receipt. The host ran 2,606 tests with 11 skips and passed all four validators, Node contracts and scope review. The Pages replay and physical RF, acoustic and biometric validation were NOT RUN.

[Exact firmware, controller, frame and audio receipts](evidence.summary.json)

# UIFlow2 v2.5.5 stimulus validation

The StamPLC private service dispatcher rejected `plc-input` before reaching the existing AW9523 model. The update routes the request to the board model, which drives the eight optocoupler-output signals on AW9523B at address 0x59. The [StamPLC I/O schematic](https://m5stack-doc.oss-cn-shenzhen.aliyuncs.com/1129/K141_sch_StamPLC_V10_IO.pdf) and the UIFlow2 `stamplc/plc.py` input bank identify the wiring.

The Cardputer audio endpoint had no live esp32sim implementation. The service now loads an uploaded PCM WAV into the existing microphone receive controller. Cardputer uses the PDM-to-PCM receive path and Cardputer ADV uses the ES8311 board's I2S RX path.

## Reproduction

Start an isolated Device Service with the listed runtime source and the ESP32-S3 ROM. Start fresh UIFlow2 v2.5.5 `uiflow-live` sessions from the three stock board images. Submit Python via `POST /api/v1/sessions/{id}/program`.

- For each StamPLC channel 0–7, post `{"kind":"plc-input","channel":N,"high":true}` to the session input endpoint, then use `StamPLC().input[i].value()` for guest channels 1–8. Repeat with `high:false`. Assert the resulting eight-bit vector has only the targeted bit set on high and all bits clear on low.
- For each Cardputer variant, upload a ten-second mono s16le WAV at 16,000 samples/s. Each frame is `round(3000 * sin(2*pi*1000*i/16000))`. Pass the artifact SHA-256 to the session `audio.inject` endpoint. In UIFlow2, call `M5.begin()`, `M5.Mic.begin()`, and `M5.Mic.record(bytearray(3200), 16000, False)`, retaining the buffer. Wait until `M5.Mic.isRecording()` clears, then read the buffer from guest serial. Decode as 1,600 signed 16-bit samples and find the strongest spectral bin in 10 Hz increments.

## Results

All 16 StamPLC level changes passed through the guest I2C driver. Both Cardputer recordings had a 1,000 Hz dominant bin and a peak absolute sample of 24,200. Evidence ZIPs were collected before each session was stopped with evidence retained. See [guest summary](evidence/guest-summary.txt) for observed inputs and outputs.

Physical hardware tests and service deployment were not run. The microphone validation covers sample delivery through virtual I2S RX and guest DMA. It does not measure acoustics or analog behavior.

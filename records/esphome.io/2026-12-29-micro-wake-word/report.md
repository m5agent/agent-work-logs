# Local wake word example and component ID

## Reproduction

Run esphome config on the example with an esp32-s3-devkitc-1 fixture, ESP-IDF, API, and an I²S microphone named mic_id. Use LRCLK GPIO5, BCLK GPIO6 and DIN GPIO7 with a 16 kHz 16-bit left channel. Substitute mic_id for the original placeholder. ESPHome rejects the top-level wake_word component. Keep the callback inside micro_wake_word and reference its component ID from voice_assistant. Run esphome compile --only-generate on the corrected example.

## Results

The [fixture summary](evidence/validation.json) includes the model source revision and file hashes. Both model-level callback placement and a model ID in the component reference failed validation. A separate pipeline setting of true passed validation. The generated C++ linked the detector to the assistant, set use_wake_word to false for the documented case and registered the start, end and detection callbacks.

The site passed 178 JavaScript tests, npm run lint and npm run build with 1089 pages. Chrome read the [rendered example](evidence/preview.json). No firmware upload, acoustic detection or Home Assistant session was performed. Revert the documentation change to roll back.

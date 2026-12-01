# Original CoreS3 UART Unit examples

Virtual-device validation used the unmodified Laser TX, MIDI, Synth and ASR Python examples on CoreS3 UIFlow2 v2.5.3. Host 0bbebf46e032dc65d00377ba10c0d4088f5653cd, fork 8ab86940e20a3c87e00faafc6e09aa1812146431, source-built browser WASM e44f30b625973abbf5a5120f399291da42cbf2f59069fad5cfbd7a5e8ce0f63f, export manifest f47b5374528a3a6f34825c7ad2540acc5a3b2970cfa0b733e803b2b6634f446d.

- A finger input on the guest touchscreen changed Laser TX's message and emitted the five bytes of Hello on UART1 GPIO2 at 9,600 baud.
- The MIDI and Synth guests produced program, volume and note bytes on their respective UART1 pins at 31,250 baud. Their originals also drew the expected initial screens.
- ASR rejected an unsupported command. Two distinct complete frames reached its UART2 RX path, with five then ten bytes delivered. The unchanged guest called its Hello callback, then drew both command names and IDs in their respective frames.
- Four detached repeats omitted the fixture, hid its controls and produced no attachment report. Every browser session closed its Worker.

The native regression passed 2,087 workspace tests, both Clippy lanes, four sentinel groups, CoreS3 15/15 and ADV 11/11. The Tab5 matrix recorded 25 PASS, one existing speaker documentation defect and two entries without standalone sketches. The report includes both limits.

The validation covers digital UART behavior. Optical output, speech recognition, instrument synthesis and physical acoustics were NOT RUN. Live Pages replay is pending. [Exact sources, controller data and frames](evidence.summary.json)

# Cardputer-ADV CAP GNSS originals through the esp32sim UART2 endpoint

Chromium ran both official Cardputer-ADV GPS examples on the UIFlow2
v2.5.3 workbench firmware
`b6255f6af5ad10236380eae09a76b44ca174b5c4de391aef16413bdc590952bd`.
The source-built WASM SHA-256 is
`b6e53b20fad321edda9753118289b8c7f46bc9148d1eb69b777b12f3aec7472e`.

For each of LoRa1262 CAP and LoRa868 CAP, the workbench verified the
original source and ran it from the editor. Two fixed GNRMC messages
entered UART2 through the CAP's GPIO15 bridge at 115200 baud. The guest
parsed the messages and displayed 48.1173, 11.516667 and 12:35:19, then
−33.859, 151.2099 and 16:33:47. An unmounted Cardputer-ADV session for
each original refused the same GNSS input and retained its pre-input frame.
All four browser Workers closed after Stop.

Start the two CAP GPS presets, select the official source, run it and
click positions A and B. Use ordinary Cardputer-ADV sessions for the
detached controls. The QEMU profile's existing NMEA payload is unchanged
and its adapter contracts were rerun. The results are from virtual-device
validation with synthetic positions and do not characterize an antenna
or physical GNSS reception.
[Original source hashes, NMEA bytes, guest LCD and cleanup](evidence.summary.json)

# StickS3 public-network weather probe

This archived copy replaces the QEMU virtual host alias with a symbolic
placeholder. Use the repository source for executable reproduction.

This UIFlow2 application runs on a real StickS3 profile or on the QEMU
`m5sticks3` device. It resolves and fetches current Shenzhen weather from
Open-Meteo over the public internet, renders the result on the 135 x 240
display, and keeps both hardware buttons interactive:

- Button A immediately draws an acknowledgement and refreshes the weather.
- Button B toggles Celsius and Fahrenheit.

The default image starts a BLE NUS server and sends a controlled request to
the QEMU host alias for the unified StickS3 lane. Build a Wi-Fi-only variant
with `ENABLE_BLE = False` and `PROBE_CONTROLLED_HTTP = False` when no external
HCI controller is available.

This is an application probe, not a native radio-model claim. QEMU results are
simulation-only. A real StickS3 must still validate Wi-Fi, BLE and button
behavior on hardware.

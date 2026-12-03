# M5Tough capture and touch validation

The baseline ILI9342C capture exposed the panel's inverted scan order. The candidate rotates the Tough framebuffer 180° and maps upright input coordinates back to the CHSC6540 axes. Other Core models retain their coordinate mapping.

Both focused tests passed with `cargo test --locked -j 1 -p esp32 tough_`. The native candidate was built with the service control patch using `cargo build --locked -j 1 --release -p esp32sim --bin esp32sim`.

For both executions, upload the exact merged Wifi_Rig_CTRL 4.21 image, create a fresh M5Tough session, compare consecutive menu frames, tap the center of Normal, and capture the resulting frame. The baseline menu and “Scanning…” appeared inverted. The same button appeared at the bottom left in the candidate and opened an upright “Scanning…” screen. Download the evidence ZIP before stopping with `purge=0`. See the [evidence hashes](evidence/summary.json).

Production cutover and linked re-review are pending. Physical hardware was NOT RUN.

# Device series and Unit capability

The firmware catalog retained chip grouping for profiles and generated paths. Product series metadata now drives the pickers, alongside searchable chip labels.

The Grove Unit registry already reports 158 implemented profiles and two planned profiles. The workbench distinguishes a modeled Unit, a registered host connection, and an available QEMU backend. Chain accessories use the board's UART controller, exposed through the existing native session input API.

For virtual-device reproduction, run `tests/firmware/chain_captain/run_userdemo.py` against a dedicated Device Service using the official UserDemo V0.2 merged firmware. Match the firmware and runtime digests in the evidence. The workbench also accepted the exact merged image through its native-only firmware import path and sent the same encoder input from its Chain panel. The guest enumerated the bus and polled the encoder. Input count 192 changed the encoder display to 192. The evidence ZIP was collected before stopping the guest.

The 390 px and desktop Chromium picker tests filtered the grouped list to Chain Captain. These checks cover the rendered device catalog. They do not qualify browser firmware execution or the full Unit inventory.

A CoreS3 workbench run attached Ultrasonic-I2C on Port A and selected QEMU. The Unit appeared as available through guest QOM with the default 1000 mm fixture and zero I²C transactions at capture. This verifies attachment and controller presence. Sensor reads from the application were not exercised. The firmware SHA-256 was 480ca4a24c1c1b56deef1218f8533bf5b00c9e33a98f3b3f705e2569b53051c0 and the QEMU executable SHA-256 was 04abc3ba8cb115919e7faebd55425c802f4f6e40b10bc3cc422c51700add728e. Evidence was requested before stopping the session.

The rebuilt esp32sim WASM site also ran the official CoreS3 Dual Kmeter example. The guest framebuffer displayed 125.0 and then 250.0 after two temperature inputs. The dedicated Worker was absent after Stop. This covers the predefined M-Bus example only.

## Merged build readback

Merged main revision `3d46557b4336d9d0f38646692771ec5523c72385` was exported and served with site manifest SHA-256 `2d1c303240b8ff702923e5d92c584e56c896d769aa19209f8162da45cbe91751`. The fetched manifest matched the export. The service API rose from 37 to 44 device records. A readback of the workbench at desktop and phone widths found twelve product series and exactly one result for the Chain search. The deployed workbench repeated the same Chain Encoder frame hashes and CoreS3 QEMU Unit attachment. The Chain controller reported 19 enumerations, 95 type reads, and 19 encoder reads in the deployed repeat.

The visual catalog rose from 184 to 189 Unit entries. The count with an implementation path rose from 157 to 162, comprising the same Grove entries and the five Chain accessories. The model-only count stayed at 27. Host wiring and runtime readiness govern per-device eligibility.

Both GitHub CI checks passed. The local final head platform suite ran 2620 tests with 11 skipped. The Node 20 contracts, project snapshot, runtime coverage, peripheral catalog, QEMU profile and PR scope checks passed.

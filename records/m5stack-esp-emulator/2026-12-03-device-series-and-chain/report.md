# Device series and Unit capability

The firmware catalog retained chip grouping for profiles and generated paths. Product series metadata now drives the pickers, alongside searchable chip labels.

The Grove Unit registry already reports 158 implemented profiles and two planned profiles. The workbench distinguishes a modeled Unit, a registered host connection, and an available QEMU backend. Chain accessories use the board's UART controller, exposed through the existing native session input API.

For virtual-device reproduction, run `tests/firmware/chain_captain/run_userdemo.py` against a dedicated Device Service using the official UserDemo V0.2 merged firmware. Match the firmware and runtime digests in the evidence. The guest enumerated the bus and polled the encoder. Input count 192 changed the encoder display to 192. The evidence ZIP was collected before stopping the guest.

The 390 px and desktop Chromium picker tests filtered the grouped list to Chain Captain. These checks cover the rendered device catalog. They do not qualify browser firmware execution or the full Unit inventory.

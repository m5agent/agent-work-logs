# Firmware review simulator triage

The saved reviewer snapshot contained 6 application-crash rows, 14 model-gap rows and 13 evidence-unavailable rows.

| Group | Rows | Evidence and attribution |
| --- | ---: | --- |
| Classic StickC Plus2 BTDM | 1 crash, 2 gaps | m5fido PC 0x40197017 and two identical Pixel Fishing Rod BIN runs PC 0x4018d065 report EXCVADDR 0x19c. The m5fido exact flash reached the BLE waiting screen and ran without resets on 55fb180e; the two Pixel rows share an image and are a strong candidate for replay on that same fix. |
| StickC Plus2 JIGGLER | 1 gap | Legacy QEMU interrupt watchdog. Prior exact-image diagnosis found absent DPORT BT clock register readback at 0x3ff000d4 and 0x3ff000d8. |
| Cardputer watchdog | 4 gaps | idkOS 0x420f4cde, FeiyuOS ADV 0x4038b7f3, Adversary 0x4038c3d7 and WiFi Sapper 0x4037f963. Three requested the QEMU Wi-Fi lane; one used QEMU. The PCs differ and a common cause is unproven. |
| Cardputer reset | 1 gap | FeiyuOS original on native runtime reports StoreProhibited at 0x3c000024. Exact mapping and instruction trace are pending. |
| Tab5 legacy startup | 5 gaps | Tab5 PC load access fault at PC 0x401ecc8e and MTVAL 0x38; Maker Fighter nested panic at PC 0x4ff093be; M5TabOS repeated resets; Quansheng K1 and Miryoku backend illegal instruction/reset. They require individual replay or a shared instruction signature. |
| Tab5 Overpass PIE | 1 gap | MEPC 0x40058b82, word 0x0e02a03b. The legacy Xesppie decoder added at f0c9dc2c handles that word as EspVldbc32Ip. The earlier exact-image replay booted and captured a frame on a newer native pin. |
| Remaining app crashes | 5 | StickS3 watch CPU1 interrupt watchdog, Core2 Eyes task watchdog, PaperDIY double exception PC 0x403906c6 / address 0xfffffff0, PaperS3 LoadStoreError PC 0x403cda94 / address 0x40060000, Cardputer Gameboy LoadProhibited PC 0x400556d5 / address 0. Simulator attribution is open. |
| Tab5 no-ELF evidence | 13 | Every saved observation carries screenshot_requires_matching_elf. This legacy screenshot admission explains the missing frame, without establishing equivalent behavior in the native DSI path. |
| Tab5 native store fault | Separate replay | Monster for Cyberspace 3.2.0 reached its boot marker. MEPC 0x4ff0335e disassembles to sb a6,0(a4); MTVAL and a4 are 0xc7f4, and the sequence reads I2C0 RXFIFO from 0x500c401c immediately after an invalid-state I2C read. The cause of the stale or invalid destination is open. |

## Fresh native Device Service replays

The runtime commit was 55fb180ee98ba8881c1465b58cf143fa35a506e0. m5fido, Pixel Fishing Rod and Overpass reached an application frame and completed at least ten virtual seconds with zero resets. Monster for Cyberspace repeated the same I²C receive fault twice, with zero captured frames. The whistle synthesizer produced a legible two-color 720×1280 menu and zero resets through 73.225 virtual seconds with no ELF uploaded. The legacy evidence route still requires a matching ELF. These observations apply to the exact images and profiles in the run receipt. They do not evaluate full application functionality or alter any reviewer verdict.

The replays used the saved firmware bytes and explicit native runtime selection through the Device Service artifact, firmware and session endpoints. m5fido used the retained padded flash with the same SHA as the original session. Every replay requested its evidence ZIP before stopping with purge disabled.

## Monster for Cyberspace panel comparison

The same normalized flash and candidate runtime on the GT911 profile again reached the I²C store fault before display. On ST7123 the guest reported “ST touch FW 3, 5 points” and “panel ST7123”, reached the setup frame and recorded zero resets. The second ST7123 run selected the panel through an exact normalized-flash SHA override with no variant in the request. This changes panel admission for the one image. A later I²C invalid-state message still appeared, and the underlying receive-ISR behavior remains open.

## Resident follow-up validation

The Monster for Cyberspace image selected ST7123 from its normalized SHA, rendered the setup frame and recorded zero resets through 65.305 virtual seconds. The request omitted a panel variant and uploaded no ELF.

The other five application-crash images were replayed on the current native backend, preserving the exact normalized flash of each historical session. StickS3 watch, Cardputer Gameboy, Core2 Eyes and PaperS3 RipleyBook produced nonblank frames with zero resets during the bounded sample. PaperDIY TRMNL ran through 23.860 virtual seconds with zero resets and yielded no nonblank frame. These replays compare startup behavior. They do not establish the cause of the older guest crashes or qualify their former QEMU paths.

The exact JIGGLER image on the native StickC Plus2 backend recorded 0 resets through 18.521 virtual seconds with a nonblank frame. Bluetooth HID behavior was not exercised.

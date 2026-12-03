# Native startup replay of historical firmware-review failures

PARTIAL. Thirteen of fourteen historical model-gap rows reached a nonuniform frame with zero resets on the installed esp32sim runtime. This is a virtual-device startup check. Historical outcomes remain recorded. Guest inputs and network behavior were outside the startup replay.

Fresh Device Service sessions used the original device profile and exact normalized Flash SHA-256, explicitly selected esp32sim, polled console/progress and frame output, downloaded evidence ZIP, and stopped with purge disabled. See [run.json](run.json) for exact runtime, ROM and firmware hashes.

FeiyuOS on original Cardputer reproduced StoreProhibited at PC 0x421211b6, address 0x3c000024. The faulting instruction is s32i.n a8, a2, 16 with a2=0x3c000014. Nine resets were observed before stop. The origin of the write pointer remains open.

PaperDIY TRMNL with a formatted 64 MiB FAT16 superfloppy produced no nonuniform frame in 82.340 virtual seconds with zero resets. The runtime attached the image to the board SPI socket. The last serial markers were I2C bus creation and clock-source selection. The result leaves the e-paper and earlier application initialization paths open. SD image SHA-256 is 0174459fefd77a7b098626df82007b2ac02f5fcbda1380ae198eb19b283c6c48.

Tab5 automatic panel selection, the ST7123 I2C warning, missing board profiles and wider peripheral coverage remain open. No source or service deployment was changed.

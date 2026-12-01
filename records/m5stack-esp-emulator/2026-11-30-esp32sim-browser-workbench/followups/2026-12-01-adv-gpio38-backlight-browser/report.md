# Cardputer ADV GPIO38 backlight in the browser workbench

The exact candidate was tested twice through the stock Cardputer ADV esp32sim workbench and guest MicroPython editor. Host `887817c08b5d0a4a68261415fa28867e76f68503`, fork `30539bf1a48bb1406716517ec763de9928da6fc1`, WASM `5d7eb9c036bad6a720adc4dc92724f38af3cf5ffc33cf04ac95e10cb37e94dc0`, manifest `28ecffb6f966eee4963a72f27e674bd3f12befed5276485dcd84a0952fcac23a` and stock Flash `b6255f6af5ad10236380eae09a76b44ca174b5c4de391aef16413bdc590952bd`.

The guest painted a controller framebuffer and configured `machine.Pin(38, Pin.OUT)` high, low and high. The emitted live 240×135 frame had 32,400, zero and 32,400 lit pixels. The restored frame matched the initial frame byte for byte. Both candidate runs closed the Worker.

The same stock firmware and guest source ran twice on the previous fork `d9b9e92bfc924aa2ac10ea540f516a3893fa96c8` with export manifest `99636a0c1ebf10fa57470dee72fb124f267f7fda1877a03c1bcb43b656e4d604`. The guest reached the high-output serial marker, and the earlier browser runtime failed the lit-frame check. The second run retained a completely black 240×135 frame with the same image digest as the new runtime's low-output control.

This record covers the browser GPIO38 display path. The QEMU FE access reported by issue #324 and physical hardware were NOT RUN here. [Exact firmware, input, frame and lifecycle receipts](evidence.summary.json)

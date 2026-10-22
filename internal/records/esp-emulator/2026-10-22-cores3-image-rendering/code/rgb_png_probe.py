import M5
import time
import ubinascii

PNG = ubinascii.unhexlify(b"89504e470d0a1a0a0000000d4948445200000040000000400802000000250be689000000794944415478daedd7b109c0300c0440efbfb4b2401e02df58e4843a7de1536374ce99d79e30b82f0f00000000d0e4f76c3a4c00000000003a40e82d7900000000800eb0fe7f0000000000e800a126d4963c00000000c0b7bc4d03000000fc1c104e857441dc960700000000e8005b1e1af300000000004dfe0123ade95acd2c3b750000000049454e44ae426082")
print("CORES3_IMAGE_MAIN_START")
M5.begin()
M5.Display.setRotation(1)
M5.Display.setBrightness(255)
M5.Display.fillScreen(M5.Display.COLOR.BLACK)
M5.Display.drawPng(PNG, 0, 0)
M5.Display.drawPng(PNG, 80, 0)
M5.Display.drawPng(PNG, 0, 80, 128, 128)
print("CORES3_IMAGE_DRAWN", M5.Display.width(), M5.Display.height())
while True:
    time.sleep(1)

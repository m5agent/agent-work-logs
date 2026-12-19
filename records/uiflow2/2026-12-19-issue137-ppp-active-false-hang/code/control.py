import machine
import network
import time

wifi = network.WLAN(network.STA_IF)
wifi.active(False)
uart = machine.UART(1, baudrate=57600, tx=machine.Pin(38), rx=machine.Pin(39), bits=8, parity=None, stop=1, rxbuf=8192, timeout=0)
print("CTRL uart timeout=0")
ppp = network.PPP(uart)
print("CTRL active(True):", ppp.active(True))
ppp.connect(authmode=network.PPP.AUTH_PAP, username="sora", password="sora")
print("CTRL connect returned")
time.sleep_ms(1000)
print("CTRL calling active(False)")
t0 = time.ticks_ms()
r = ppp.active(False)
print("CTRL active(False) returned:", r, "ms", time.ticks_diff(time.ticks_ms(), t0))
ppp.deinit()
print("CTRL deinit returned")
uart.deinit()
print("CTRL done")

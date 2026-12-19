import machine
import network
import time

wifi = network.WLAN(network.STA_IF)
wifi.active(False)

uart = machine.UART(
    1,
    baudrate=57600,
    tx=machine.Pin(38),
    rx=machine.Pin(39),
    bits=8,
    parity=None,
    stop=1,
    rxbuf=8192,
    timeout=10,
)
print("PROBE uart initialized")

ppp = network.PPP(uart)
print("PROBE ppp created", type(ppp))
print("PROBE unconnected active(True):", ppp.active(True))
t0 = time.ticks_ms()
r = ppp.active(False)
print("PROBE unconnected active(False):", r, "ms", time.ticks_diff(time.ticks_ms(), t0))
ppp.deinit()
print("PROBE unconnected deinit ok")

ppp2 = network.PPP(uart)
print("PROBE ppp2 created")
print("PROBE ppp2 active(True):", ppp2.active(True))
try:
    ppp2.connect(authmode=network.PPP.AUTH_PAP, username="sora", password="sora")
    print("PROBE ppp2 connect() returned")
except Exception as e:
    print("PROBE ppp2 connect error:", repr(e))

time.sleep_ms(1000)
print("PROBE ppp2 isconnected:", ppp2.isconnected())
print("PROBE ppp2 calling active(False)")
t0 = time.ticks_ms()
r = ppp2.active(False)
print("PROBE ppp2 active(False) returned:", r, "ms", time.ticks_diff(time.ticks_ms(), t0))
ppp2.deinit()
print("PROBE ppp2 deinit returned")
uart.deinit()
print("PROBE done")

import machine, network, sys

print("PROBE sys:", sys.platform, sys.version)
print("PROBE network.PPP:", network.PPP)
uart = machine.UART(1, baudrate=57600, tx=38, rx=39)
print("PROBE uart: initialized")
ppp = network.PPP(uart)
print("PROBE ppp:", type(ppp))

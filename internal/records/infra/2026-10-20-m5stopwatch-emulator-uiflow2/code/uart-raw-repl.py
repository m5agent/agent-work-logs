#!/usr/bin/env python3
"""Execute one snippet over MicroPython raw REPL via pyserial.

Usage:
  python3 uart-raw-repl.py '<serial-url>' '<python-code>'
"""
import sys
import time
import serial

endpoint = sys.argv[1]
code = sys.argv[2]

with serial.serial_for_url(endpoint, baudrate=115200, timeout=1) as port:
    time.sleep(0.3)
    port.write(b'\r\x03\x03')
    time.sleep(0.5)
    port.read(8192)
    port.write(b'\r\x01')
    time.sleep(0.3)
    port.read(2048)
    port.write(code.encode() + b'\r\x04')
    time.sleep(1.0)
    print(port.read(16384).decode('utf-8', 'replace'))
    port.write(b'\r\x02')

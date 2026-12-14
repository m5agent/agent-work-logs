import network
import requests2
import socket
import ssl
import time

host = "m5stack-cloud-project.oss-cn-shenzhen.aliyuncs.com"
sibling = "m5-emulator-negative-control.oss-cn-shenzhen.aliyuncs.com"
sta = network.WLAN(network.STA_IF)
if not sta.isconnected():
    sta.active(True)
    sta.connect("esp32sim")
    for _ in range(60):
        if sta.isconnected():
            break
        time.sleep_ms(200)
assert sta.isconnected()
print("SNI_PROBE_WIFI_OK")

allowed = socket.getaddrinfo(host, 443, socket.AF_INET, socket.SOCK_STREAM)[0][-1][0]
blocked = socket.getaddrinfo(sibling, 443, socket.AF_INET, socket.SOCK_STREAM)[0][-1][0]
print("SNI_PROBE_DNS_ALLOW", allowed)
print("SNI_PROBE_DNS_SIBLING", blocked)

try:
    response = requests2.head("https://" + host + "/", timeout=8)
    try:
        print("SNI_PROBE_HEAD", response.status_code)
    finally:
        response.close()
except Exception as error:
    print("SNI_PROBE_HEAD_ERROR", repr(error))

def negative(label, address, port, name):
    sock = socket.socket()
    try:
        sock.settimeout(6)
        sock.connect((address, port))
        connection = ssl.wrap_socket(sock, server_hostname=name)
        connection.close()
        print("SNI_PROBE_" + label, "UNEXPECTED_TLS")
    except Exception as error:
        print("SNI_PROBE_" + label, repr(error))
    finally:
        sock.close()

negative("SIBLING", blocked, 443, sibling)
negative("RAW_WRONG", allowed, 443, sibling)
negative("RAW_MISSING", allowed, 443, None)
negative("OTHER_PORT", allowed, 444, host)
print("SNI_PROBE_DONE")

import network
import socket
import time

host = "m5stack-cloud-project.oss-cn-shenzhen.aliyuncs.com"
sta = network.WLAN(network.STA_IF)
if not sta.isconnected():
    sta.active(True)
    sta.connect("esp32sim")
    for _ in range(60):
        if sta.isconnected():
            break
        time.sleep_ms(200)
assert sta.isconnected()

ip = socket.getaddrinfo(host, 443, socket.AF_INET, socket.SOCK_STREAM)[0][-1][0]
print("SNI_PROBE_OSS_DEFAULT_DNS", ip)
sock = socket.socket()
try:
    sock.settimeout(4)
    sock.connect((ip, 443))
    print("SNI_PROBE_OSS_DEFAULT_UNEXPECTED_CONNECT")
except OSError as error:
    print("SNI_PROBE_OSS_DEFAULT_DENIED", repr(error))
finally:
    sock.close()
print("SNI_PROBE_DONE")

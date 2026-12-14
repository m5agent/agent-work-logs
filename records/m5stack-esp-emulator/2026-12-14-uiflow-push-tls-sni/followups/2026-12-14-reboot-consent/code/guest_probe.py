import network, socket, ssl, time

HOST = "m5stack-cloud-project.oss-cn-shenzhen.aliyuncs.com"
SIBLING = "m5agent-validation-control.oss-cn-shenzhen.aliyuncs.com"
sta = network.WLAN(network.STA_IF)
sta.active(True)
if not sta.isconnected():
    sta.connect("esp32sim")
for _ in range(60):
    if sta.isconnected():
        break
    time.sleep_ms(300)
assert sta.isconnected()
print("PUSH_STA", PHASE)

def resolve(host):
    return socket.getaddrinfo(host, 443, socket.AF_INET, socket.SOCK_STREAM)[0][-1][0]

def probe(tag, ip, tls_name=None, head=False):
    raw = socket.socket()
    raw.settimeout(8)
    conn = raw
    stage = "connect"
    try:
        raw.connect((ip, 443))
        if tls_name:
            stage = "tls"
            conn = ssl.wrap_socket(raw, server_hostname=tls_name)
        if head:
            stage = "http"
            conn.write(("HEAD / HTTP/1.1\r\nHost: " + HOST + "\r\nConnection: close\r\n\r\n").encode())
            print("PUSH_HTTP", conn.readline().decode().strip())
        else:
            print("PUSH_" + tag, "unexpected-success")
    except Exception as exc:
        print("PUSH_" + tag, stage, type(exc).__name__, repr(exc))
    finally:
        conn.close()
        if conn is not raw:
            raw.close()

address = resolve(HOST)
print("PUSH_DNS", PHASE, address)
if PHASE == "DISABLED":
    probe(PHASE, address, HOST, head=True)
elif PHASE in ("OFF", "NEW"):
    probe(PHASE, address)
elif address != FALLBACK:
    probe("HTTP_ERR", address, HOST, head=True)
    probe("WRONG_SNI", address, "wrong.example")
    sibling = resolve(SIBLING)
    print("PUSH_SIBLING_DNS", sibling)
    probe("SIBLING", sibling)
print("PUSH_DONE", PHASE)

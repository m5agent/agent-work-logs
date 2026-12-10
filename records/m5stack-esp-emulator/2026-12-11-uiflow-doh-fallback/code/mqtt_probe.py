import network, socket, time
sta = network.WLAN(network.STA_IF)
for attempt in range(60):
    if sta.isconnected():
        break
    time.sleep_ms(100)
print("DOH_WIFI", sta.isconnected())
try:
    addresses = socket.getaddrinfo("uiflow2.m5stack.com", 1883, socket.AF_INET, socket.SOCK_STREAM)
except OSError as error:
    print("DOH_DNS_ERROR", error.args[0])
else:
    print("DOH_DNS_A", len(addresses))
    client = socket.socket()
    try:
        client.settimeout(5)
        client.connect(addresses[0][-1])
        client.sendall(bytes.fromhex("101500044d5154540402003c0009646f682d70726f6265"))
        reply = b""
        while len(reply) < 4:
            block = client.recv(4 - len(reply))
            if not block:
                break
            reply += block
        print("DOH_MQTT_REPLY", reply.hex())
    finally:
        client.close()

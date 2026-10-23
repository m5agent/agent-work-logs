"""StickS3 Shenzhen weather with live buttons and public HTTP."""

import gc
import json
import network
import socket
import time

import M5
from M5 import *


WIFI_SSID = "myssid"
WEATHER_HOST = "api.open-meteo.com"
WEATHER_IPV4_FALLBACK = "188.40.99.226"
WEATHER_PATH = (
    "/v1/forecast"
    "?latitude=22.5431&longitude=114.0579"
    "&current=temperature_2m,relative_humidity_2m,apparent_temperature,"
    "is_day,weather_code,wind_speed_10m"
    "&daily=weather_code,temperature_2m_max,temperature_2m_min"
    "&timezone=Asia%2FShanghai&forecast_days=1"
)
CONTROLLED_HOST = "qemu-host-alias"
CONTROLLED_PORT = 18080
BLE_NAME = "M5-STICKS3-UNIFIED"
ENABLE_BLE = True
PROBE_CONTROLLED_HTTP = True

BG = 0x080C10
CARD = 0x121A20
TEXT = 0xF4F7F8
MUTED = 0x8EA0AA
ACCENT = 0x39C6E0
OK = 0x57D49C
WARN = 0xFFB84D
ERROR = 0xFF6666

display = None
log_uart = None
ble = None
station = None
weather = None
unit_f = False
refresh_requested = True
button_a_count = 0
button_b_count = 0
last_refresh_ms = None


def emit(*parts):
    line = " ".join(str(part) for part in parts)
    if log_uart:
        try:
            log_uart.write(line + "\n")
        except Exception:
            print(line)
    else:
        print(line)


def draw_centered(text, y, size, color, background=BG):
    text = str(text)
    display.setTextSize(size)
    display.setTextColor(color, background)
    width = len(text) * 6 * size
    display.setCursor(max(0, (135 - width) // 2), y)
    display.print(text)


def draw_header(status="CONNECTING", status_color=WARN):
    display.fillScreen(BG)
    draw_centered("SHENZHEN", 9, 1, TEXT)
    display.fillCircle(12, 44, 4, status_color)
    display.setTextSize(1)
    display.setTextColor(MUTED, BG)
    display.setCursor(22, 40)
    display.print(status)
    display.drawLine(8, 54, 126, 54, 0x2A3942)


def weather_name(code):
    if code == 0:
        return "CLEAR"
    if code in (1, 2):
        return "PART CLOUDY"
    if code == 3:
        return "CLOUDY"
    if code in (45, 48):
        return "FOG"
    if 51 <= code <= 57:
        return "DRIZZLE"
    if 61 <= code <= 67:
        return "RAIN"
    if 71 <= code <= 77:
        return "SNOW"
    if 80 <= code <= 82:
        return "SHOWERS"
    if 95 <= code <= 99:
        return "STORM"
    return "WEATHER"


def draw_weather(data, cache=False):
    draw_header("CACHED" if cache else "LIVE", WARN if cache else OK)

    temperature = data["temperature"]
    if unit_f:
        temperature = temperature * 9.0 / 5.0 + 32.0
    unit = "F" if unit_f else "C"
    draw_centered("%.0f%s" % (temperature, unit), 68, 3, TEXT)
    condition = weather_name(data["code"])
    draw_centered(condition, 108, 2 if len(condition) <= 7 else 1, ACCENT)

    display.fillRect(8, 126, 119, 48, CARD)
    display.setTextSize(1)
    display.setTextColor(MUTED, CARD)
    display.setCursor(14, 132)
    display.print("HUM")
    display.setCursor(73, 132)
    display.print("WIND")
    display.setTextSize(2)
    display.setTextColor(TEXT, CARD)
    display.setCursor(14, 148)
    display.print("%d%%" % int(round(data["humidity"])))
    display.setCursor(73, 148)
    display.print("%.0f" % data["wind"])

    display.setTextSize(1)
    display.setTextColor(MUTED, BG)
    display.setCursor(10, 181)
    display.print("FEELS %.0f%s" % (
        data["apparent"] * (9.0 / 5.0) + 32.0 if unit_f else data["apparent"],
        unit,
    ))
    display.setCursor(10, 194)
    display.print("HI %.0f  LO %.0f" % (data["high"], data["low"]))
    display.drawLine(8, 207, 126, 207, 0x2A3942)
    display.setTextSize(1)
    display.setTextColor(TEXT, BG)
    display.setCursor(10, 214)
    display.print("A REFRESH")
    display.setCursor(89, 214)
    display.print("B UNIT")
    display.setCursor(9, 226)
    display.setTextColor(OK, BG)
    display.print("A:%d  B:%d" % (button_a_count, button_b_count))
    display.setCursor(104, 226)
    display.print("OK")


def draw_message(title, detail, color=WARN):
    if display is None:
        return
    draw_header(title, color)
    draw_centered(title, 88, 2 if len(title) <= 7 else 1, color)
    draw_centered(detail[:17], 122, 1, MUTED)
    draw_centered("A REFRESH", 218, 1, TEXT)


def http_get(host, port, path, timeout=20, ipv4=None):
    address = None
    if ipv4:
        address = (ipv4, port)
        emit("WEATHER_HTTP_IP_FALLBACK", host, ipv4)
    else:
        for info in socket.getaddrinfo(host, port):
            if info[0] == socket.AF_INET:
                address = info[-1]
                emit("WEATHER_DNS_OK", host, address[0])
                break
    if address is None:
        raise RuntimeError("IPv4 DNS failed")

    sock = socket.socket()
    sock.settimeout(timeout)
    try:
        sock.connect(address)
        request = (
            "GET %s HTTP/1.0\r\n"
            "Host: %s\r\n"
            "Accept: application/json\r\n"
            "Connection: close\r\n\r\n"
        ) % (path, host)
        sock.send(request.encode())
        chunks = []
        total = 0
        while True:
            data = sock.recv(1024)
            if not data:
                break
            chunks.append(data)
            total += len(data)
            if total > 32768:
                raise RuntimeError("HTTP response too large")
        response = b"".join(chunks)
    finally:
        sock.close()

    split = response.find(b"\r\n\r\n")
    if split < 0:
        raise RuntimeError("invalid HTTP response")
    header = response[:split].decode()
    body = response[split + 4 :]
    first = header.split("\r\n", 1)[0]
    status = int(first.split(" ")[1])
    emit("WEATHER_PUBLIC_HTTP", host, status, len(body))
    if status != 200:
        raise RuntimeError("HTTP %d" % status)
    return body


def connect_wifi():
    global station
    station = network.WLAN(network.STA_IF)
    station.active(True)
    networks = station.scan()
    emit("WEATHER_WIFI_SCAN", len(networks))
    if not station.isconnected():
        result = station.connect(WIFI_SSID)
        emit("WEATHER_WIFI_CONNECT_RETURNED", result)
    deadline = time.ticks_add(time.ticks_ms(), 25000)
    while not station.isconnected():
        M5.update()
        if time.ticks_diff(deadline, time.ticks_ms()) <= 0:
            raise RuntimeError("WiFi timeout")
        time.sleep_ms(150)
    address = station.ifconfig()[0]
    emit("WEATHER_WIFI_CONNECTED", address)
    emit("WEATHER_WIFI_CONFIG", repr(station.ifconfig()))
    emit("UNIFIED_STICKS3_WIFI_CONNECTED", address)
    time.sleep_ms(500)


def probe_controlled_http():
    sock = socket.socket()
    sock.settimeout(8)
    try:
        sock.connect((CONTROLLED_HOST, CONTROLLED_PORT))
        sock.send(b"GET /unified HTTP/1.0\r\nHost: qemu.test\r\n\r\n")
        response = sock.recv(512)
    finally:
        sock.close()
    emit("UNIFIED_STICKS3_HTTP", repr(response))
    if not response.startswith(b"HTTP/") or b"200 OK" not in response:
        raise RuntimeError("controlled HTTP failed")
    emit("UNIFIED_STICKS3_HTTP_PASS")


def probe_public_ip():
    sock = socket.socket()
    sock.settimeout(8)
    try:
        sock.connect(("1.1.1.1", 80))
        sock.send(b"HEAD / HTTP/1.0\r\nHost: one.one.one.one\r\n\r\n")
        response = sock.recv(128)
        emit("WEATHER_PUBLIC_IP_TCP_OK", repr(response[:32]))
    except Exception as error:
        emit("WEATHER_PUBLIC_IP_TCP_ERROR", repr(error))
    finally:
        sock.close()


def fetch_weather():
    try:
        body = http_get(WEATHER_HOST, 80, WEATHER_PATH)
    except OSError as error:
        emit("WEATHER_DNS_FALLBACK", repr(error), WEATHER_IPV4_FALLBACK)
        body = http_get(
            WEATHER_HOST,
            80,
            WEATHER_PATH,
            ipv4=WEATHER_IPV4_FALLBACK,
        )
    payload = json.loads(body.decode())
    current = payload["current"]
    daily = payload["daily"]
    data = {
        "temperature": float(current["temperature_2m"]),
        "humidity": float(current["relative_humidity_2m"]),
        "apparent": float(current["apparent_temperature"]),
        "wind": float(current["wind_speed_10m"]),
        "is_day": int(current["is_day"]),
        "code": int(current["weather_code"]),
        "high": float(daily["temperature_2m_max"][0]),
        "low": float(daily["temperature_2m_min"][0]),
    }
    emit(
        "WEATHER_PUBLIC_OK",
        "temp=%.1f" % data["temperature"],
        "hum=%.0f" % data["humidity"],
        "code=%d" % data["code"],
    )
    return data


def refresh_weather():
    global weather, last_refresh_ms
    draw_message("UPDATING", "OPEN-METEO", ACCENT)
    try:
        connect_wifi()
        weather = fetch_weather()
        draw_weather(weather)
    except Exception as error:
        emit("WEATHER_REFRESH_ERROR", repr(error))
        if weather is not None:
            draw_weather(weather, cache=True)
        else:
            draw_message("NO WEATHER", str(error), ERROR)
    finally:
        last_refresh_ms = time.ticks_ms()
        gc.collect()


def start_ble():
    global ble
    try:
        from bleuart import BLEUARTServer

        ble = BLEUARTServer(name=BLE_NAME, verbose=True)

        def on_receive():
            payload = bytes(ble.read())
            emit("UNIFIED_STICKS3_BLE_RX", repr(payload))
            ble.write(b"ACK:" + payload)
            emit("UNIFIED_STICKS3_BLE_ACK_SENT")

        ble.irq(on_receive)
        emit("WEATHER_BLE_READY")
    except Exception as error:
        emit("WEATHER_BLE_ERROR", repr(error))


def button_a():
    global button_a_count, refresh_requested
    button_a_count += 1
    emit("WEATHER_BUTTON_A", button_a_count)
    draw_header("BUTTON A", WARN)
    draw_centered("A #%d OK" % button_a_count, 92, 2, WARN)
    draw_centered("REFRESHING", 132, 1, TEXT)
    time.sleep_ms(1400)
    refresh_requested = True


def button_b():
    global button_b_count, unit_f
    button_b_count += 1
    unit_f = not unit_f
    emit("WEATHER_BUTTON_B", button_b_count, "F" if unit_f else "C")
    draw_header("BUTTON B", ACCENT)
    draw_centered("B #%d OK" % button_b_count, 92, 2, ACCENT)
    draw_centered("UNIT %s" % ("F" if unit_f else "C"), 132, 2, TEXT)
    time.sleep_ms(1200)
    if weather is not None:
        draw_weather(weather)


def setup():
    global display, log_uart, station
    emit("WEATHER_MAIN")
    M5.begin()
    display = M5.Display
    display.setRotation(0)
    display.setBrightness(255)
    emit("WEATHER_DISPLAY", display.width(), display.height())
    draw_message("STARTING", "STICKS3 WEATHER", ACCENT)
    connect_wifi()
    if PROBE_CONTROLLED_HTTP:
        probe_controlled_http()
    probe_public_ip()


def loop():
    global refresh_requested
    M5.update()
    if BtnA.wasPressed():
        button_a()
    if BtnB.wasPressed():
        button_b()

    now = time.ticks_ms()
    due = (
        last_refresh_ms is None
        or time.ticks_diff(now, last_refresh_ms) >= 15 * 60 * 1000
    )
    if refresh_requested or due:
        refresh_requested = False
        refresh_weather()
    time.sleep_ms(20)


try:
    setup()
    refresh_weather()
    start_ble()
    emit("WEATHER_READY")
    while True:
        loop()
except Exception as error:
    emit("WEATHER_FATAL", repr(error))
    draw_message("APP ERROR", str(error), ERROR)

"""Emit redacted conclusions from the preserved CoreS3 guest capture."""
from datetime import datetime, timezone
from email.utils import parsedate_to_datetime
import hashlib
import json
from pathlib import Path
import re
import struct
import sys

import uiflow_cloud_status as ws

capture = Path(sys.argv[1]).read_bytes()
run = json.loads(Path(sys.argv[2]).read_text())["session"]
serial = Path(sys.argv[3]).read_text()
packets = {}
ntp = []
ntp_requests = {}
syn443 = 0
offset = 24
while offset < len(capture):
    sec, micros, size, orig = struct.unpack_from("<IIII", capture, offset)
    frame = capture[offset + 16:offset + 16 + size]
    offset += size + 16
    assert size == orig == len(frame)
    n = len(packets) + 1
    t = sec + micros / 1e6
    ip = frame[14:] if frame[12:14] == b"\x08\x00" else b""
    l4 = ip[(ip[0] & 15) * 4:int.from_bytes(ip[2:4], "big")] if ip else b""
    packets[n] = (t, frame, ip, l4)
    if ip and ip[9] == 17 and len(l4) >= 56:
        sport, dport = struct.unpack_from("!HH", l4)
        payload = l4[8:]
        if dport == 123:
            ntp_requests[sport] = (n, payload[40:48])
        if sport == 123:
            whole, frac = struct.unpack_from("!II", payload, 40)
            epoch = whole - 2208988800 + frac / 2**32
            ntp.append({"request_packet":ntp_requests[dport][0], "response_packet":n,
                        "server_mode": payload[0] & 7, "local_refid":payload[12:16] == b"LOCL",
                        "origin_matches_request":payload[24:32] == ntp_requests[dport][1],
                        "time_utc":datetime.fromtimestamp(epoch, timezone.utc).isoformat()})
    if ip and ip[9] == 6 and int.from_bytes(l4[2:4], "big") == 443 and l4[13] & 0x12 == 2:
        syn443 += 1

def mqtt_with_order(data, orders, obs):
    end = 0
    for kind, flags, body in ws._mqtt_packets(data, obs):
        size = len(body)
        end += 2 + (size >= 128) + (size >= 16384) + len(body)
        yield kind, flags, body, orders[end - 1]

observation = ws._blank()["observation"]
connections = ws._connections(capture, observation)
summary = ws.observe_uiflow_cloud_pcap(capture)
assert summary["observation"]["status"] == "complete"
assert len(packets) == summary["observation"]["packets"]
mqtt_macs, web_macs, ethernet_macs = set(), set(), set()
client_id_macs = set()
mqtt_events = {}
flows = []
for conn in connections:
    client, co = conn.client.assemble()
    server, so = conn.server.assemble()
    ethernet_macs.add(packets[conn.order][1][6:12].hex())
    if conn.port == 1883:
        for direction, data, orders in (("guest", client, co), ("peer", server, so)):
            for kind, flags, body, order in mqtt_with_order(data, orders, observation):
                if direction == "guest" and kind == 1:
                    _, at = ws._mqtt_string(body, 0)
                    cid, _ = ws._mqtt_string(body, at + 4)
                    match = re.fullmatch(r"m5([0-9a-f]{12})m5", cid)
                    if match:
                        client_id_macs.add(match.group(1))
                    mqtt_events["connect"] = order
                if direction == "peer" and kind == 2 and body[1] == 0:
                    mqtt_events["connack"] = order
                if kind != 3:
                    continue
                topic, at = ws._mqtt_string(body, 0)
                parts = topic.split("/")
                if len(parts) == 6 and re.fullmatch("[0-9a-f]{12}", parts[4]):
                    mqtt_macs.add(parts[4])
                if parts[-1] == "syscmd":
                    message = json.loads(body[at + (2 if (flags >> 1) & 3 else 0):])
                    if direction == "guest" and message.get("action") == "0":
                        mqtt_events["code_request"] = order
                    code = message.get("data", {}).get("code")
                    if direction == "peer" and isinstance(code, str) and re.fullmatch("[0-9]{6}", code):
                        mqtt_events["code_response"] = order
        continue

    request, headers, request_end = ws._http(client)
    status, response, response_end = ws._http(server)
    web_macs.update(ws.parse_qs(ws.urlsplit(request.decode().split()[1]).query)["mac"])
    assert status.startswith(b"HTTP/1.1 101")
    assert ws._websocket(conn, observation)["reason"] in ws._ERRORS.values()
    directions = []
    for label, data, orders, start, masked in (
        ("device", client, co, request_end, True), ("peer", server, so, response_end, False)
    ):
        frames = []
        for opcode, payload, order in ws._ws_messages(data[start:], orders[start:], masked, observation):
            item = {"packet":order, "opcode":opcode, "bytes":len(payload)}
            if opcode == 1:
                try:
                    obj = json.loads(payload)
                except ValueError:
                    obj = {}
                if isinstance(obj, dict) and obj.get("type") == "error":
                    item["kind"] = ws._ERRORS.get(obj.get("payload"), "server_error")
            if opcode == 8:
                item["code"] = int.from_bytes(payload[:2], "big") if len(payload) >= 2 else None
                item["reason_bytes"] = max(0,len(payload) - 2)
            frames.append(item)
        directions.append((label,frames))
    tcp_rows = [p for p in packets.values() if p[2] and p[2][9] == 6
                and {p[3][:2],p[3][2:4]} == {packets[conn.order][3][:2], b"\x00\x50"}
                and {p[2][12:16],p[2][16:20]} == {packets[conn.order][2][12:16],packets[conn.order][2][16:20]}]
    data_segments = [l4 for _,_,_,l4 in tcp_rows if len(l4) > (l4[12] >> 4) * 4]
    overlaps = sum(len(data) for seq,data,order in conn.client.segments + conn.server.segments) - len(client) - len(server)
    first_fin, first_fin_guest, sig = conn.tcp_close
    flows.append({"syn_packet":conn.order, "request_packet":co[request_end-1], "http_101_packet":so[response_end-1],
                  "fin_packet":first_fin, "peer_fin":not first_fin_guest and sig == "tcp_fin",
                  "http_date_utc":parsedate_to_datetime(response[b"date"].decode("ascii")).isoformat(),
                  "fin_acknowledged":any(l4[2:4] == b"\x00\x50" and l4[13] & 16
                                          and int.from_bytes(l4[8:12], "big") ==
                                          (int.from_bytes(packets[first_fin][3][4:8],"big")+1) % 2**32
                                          for _,_,_,l4 in tcp_rows),
                  "upgrade_to_fin_ms":round((packets[first_fin][0]-packets[so[response_end-1]][0])*1000, 3),
                  "max_tcp_payload":max(len(s)-(s[12] >> 4)*4 for s in data_segments),
                  "min_guest_advertised_window":min(int.from_bytes(l4[14:16],"big") for _,_,_,l4 in tcp_rows if l4[2:4]==b"\x00\x50"),
                  "overlapping_payload_bytes":overlaps,"resets":sum(bool(l4[13] & 4) for _,_,_,l4 in tcp_rows),
                  "origin_present":b"origin" in headers, "authorization_present":b"authorization" in headers,
                  "cookie_present":b"cookie" in headers, **dict(directions)})
print(json.dumps({"pcap_sha256":hashlib.sha256(capture).hexdigest(),"protocol":summary,"ntp":ntp,
                  "mqtt_events":mqtt_events, "guest_syn_to_443":syn443, "flows":flows,
                  "wire_macs_equal":mqtt_macs == web_macs == ethernet_macs == client_id_macs and len(web_macs)==1,
                  "efuse_provisioning_status":run["efuse_identity"]["status"],
                  "efuse_receipt_has_mac": any(k in run["efuse_identity"] for k in ("mac","resolved_mac","station_mac")),
                  "uart_tcp_closed_fin":serial.count("ESP_ERR_ESP_TLS_TCP_CLOSED_FIN"),
                  "uart_tls_error_code_zero":serial.count("tls_error_code=0"),
                  "uart_clock_timestamp_count":len(re.findall(r"timestamp:\s*[0-9]+", serial))}, indent=2))

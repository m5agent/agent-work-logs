#!/usr/bin/env python3
"""Capture Tab5 panel state and RGB565 frames via the native service socket."""
import argparse
import hashlib
import json
import pathlib
import socket
import struct
import subprocess
import time

parser = argparse.ArgumentParser(description=__doc__)
for name in ("runtime", "rom", "firmware", "sd", "output"):
    parser.add_argument(name, type=pathlib.Path)
parser.add_argument("--sample-seconds", type=float, default=5)
args = parser.parse_args()
out = args.output
out.mkdir(parents=True)
assert args.sample_seconds > 0

def sha(data):
    return hashlib.sha256(data).hexdigest()

source = args.firmware.read_bytes()
assert len(source) <= 16 * 1024 * 1024
flash = source.ljust(16 * 1024 * 1024, b"\xff")
flash_path = out / "flash.bin"
flash_path.write_bytes(flash)
sd = args.sd.read_bytes()
(out / "sd.img").write_bytes(sd)

def receive(sock, n):
    data = bytearray()
    while len(data) < n:
        more = sock.recv(n - len(data))
        if not more:
            raise EOFError("runtime control socket closed")
        data.extend(more)
    return data

class Control:
    def __init__(self, sock):
        self.sock = sock
        self.next_id = 0

    def request(self, op, args=""):
        self.next_id += 1
        request_id = self.next_id
        data = json.dumps({"t": "service", "id": request_id, "op": op, "args": args}).encode()
        self.sock.sendall(struct.pack(">I", len(data)) + data)
        while True:
            tag, length = receive(self.sock, 2)
            assert not length & 128
            if length == 126:
                length = int.from_bytes(receive(self.sock, 2), "big")
            elif length == 127:
                length = int.from_bytes(receive(self.sock, 8), "big")
            payload = receive(self.sock, length)
            if tag == 0x81:
                msg = json.loads(payload)
                if msg.get("t") == "service" and msg.get("id") == request_id:
                    return msg
            if tag == 0x82 and payload[0] == 6 and int.from_bytes(payload[1:5], "little") == request_id:
                assert payload[5] == 1
                w, h = struct.unpack_from("<HH", payload, 6)
                frame = payload[10:]
                assert (w, h) == (720, 1280) and len(frame) == 2 * w * h
                return {"width": w, "height": h, "format": "RGB565LE",
                        "sha256": sha(frame),
                        "nonblack_pixels": sum(pixel != (0,) for pixel in struct.iter_unpack("<H", frame))}

parent, child = socket.socketpair()
with parent, child, (out / "serial.log").open("wb") as serial, (out / "dsi.log").open("wb") as diag:
    argv = [
        str(args.runtime), "--board", "m5stack-tab5-auto", "--flash-mb", "16",
        "--psram-mb", "32", "--rom", str(args.rom), "--boot", "rom",
        "--flash-image", str(flash_path), "--sd-rw", str(out / "sd.img"),
        "--console", "both", "--debug", "dsi", "--service-fd", str(child.fileno()),
        "--service-flash-out", str(out / "flash-final.bin"), "--timeout", "120s",
    ]
    (out / "command.json").write_text(json.dumps(argv, indent=2) + "\n")
    proc = subprocess.Popen(argv, stdout=serial, stderr=diag, pass_fds=(child.fileno(),))
    child.close()
    parent.settimeout(25)
    ctl = Control(parent)
    try:
        hello = ctl.request("hello")
        assert hello["ok"] and hello["protocol"] == 1
        while True:
            progress = ctl.request("guest-progress")["value"]
            if progress["virtual_time_ns"] >= args.sample_seconds * 1_000_000_000:
                break
            time.sleep(0.25)
        sample = {
            "firmware_sha256": sha(source), "flash_sha256": sha(flash), "rom_sha256": sha(args.rom.read_bytes()),
            "runtime_sha256": sha(args.runtime.read_bytes()), "sd_sha256": sha(sd), "board": hello["board"],
            "guest_progress": progress,
            "panel_controller": ctl.request("state-get", "/board/panel/controller")["value"],
            "panel": ctl.request("state-get", "/board/panel")["value"],
            "frame": ctl.request("frame"),
        }
        try:
            ctl.request("flash-stop")
        except EOFError:
            pass
        sample["exit_code"] = proc.wait(timeout=10)
        assert sample["exit_code"] == 0
        (out / "summary.json").write_text(json.dumps(sample, indent=2) + "\n")
        print(json.dumps(sample, indent=2), flush=True)
    finally:
        if proc.poll() is None:
            proc.terminate()
            try:
                proc.wait(timeout=5)
            except subprocess.TimeoutExpired:
                proc.kill()
                proc.wait()

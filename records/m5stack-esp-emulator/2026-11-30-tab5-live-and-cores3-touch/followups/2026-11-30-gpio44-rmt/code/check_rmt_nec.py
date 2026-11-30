"""Apply the issue's strict NEC timing windows to completed ESP32-S3 GPIO44 RMT transfers."""

import argparse
import json
from fractions import Fraction
from pathlib import Path

UNIT_NS = 560_000
APB_HZ = 80_000_000
CARRIER_FLAGS = (1 << 20) | (1 << 21) | (1 << 22)


def within(duration, units):
    target = UNIT_NS * units
    return target * 3 <= duration * 4 <= target * 5


def decode(frame):
    if frame["matrix_inverted"] or frame["config"] & CARRIER_FLAGS != CARRIER_FLAGS:
        raise ValueError("expected active-high gated carrier on GPIO44")
    high = frame["carrier"] >> 16
    low = frame["carrier"] & 0xffff
    frequency = Fraction(APB_HZ, high + low)
    duty = Fraction(high, high + low)
    if not (37_000 <= frequency <= 39_000 and Fraction(29,100) <= duty <= Fraction(31,100)):
        raise ValueError("carrier frequency or duty outside the fixture's accepted range")
    words = frame["symbols"]
    if len(words) != 34 or any(word & 0x80008000 != 0x8000 for word in words):
        raise ValueError("expected 34 positive marks with low spaces")
    tick = Fraction(frame["cycles_per_tick"] * 1_000_000_000, frame["clock_hz"])
    marks = [(word & 0x7fff) * tick for word in words]
    spaces = [((word >> 16) & 0x7fff) * tick for word in words]
    if abs(sum(marks) + sum(spaces) - (frame["end_ns"] - frame["start_ns"])) > 1:
        raise ValueError("GPIO44 window does not match its symbol durations")
    if not (within(marks[0], 16) and within(spaces[0], 8)
            and all(within(mark, 1) for mark in marks[1:]) and spaces[-1] == 0):
        raise ValueError("invalid NEC leader, mark or final symbol")
    bits = 0
    for index, space in enumerate(spaces[1:-1]):
        if within(space, 3):
            bits |= 1 << index
        elif not within(space, 1):
            raise ValueError("invalid NEC data space")
    command = (bits >> 16) & 0xff
    if bits >> 24 != (command ^ 0xff):
        raise ValueError("NEC command complement mismatch")
    return {"address":bits & 0xffff, "command":command,
            "carrier_hz":float(frequency), "carrier_ticks":{"high":high,"low":low},
            "duty":float(duty), "leader_ns":[int(marks[0]),int(spaces[0])],
            "data_mark_ns":sorted({int(value) for value in marks[1:]}),
            "data_space_ns":sorted({int(value) for value in spaces[1:-1]}),
            "start_ns":frame["start_ns"], "end_ns":frame["end_ns"]}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("capture", type=Path)
    args = parser.parse_args()
    capture = json.loads(args.capture.read_text())
    if (capture["schema_version"], capture["gpio"], capture["time_base"], capture["edges"]) != (
            1, 44, "esp32sim-virtual-ns", []):
        raise ValueError("unexpected GPIO44 RMT-only capture identity")
    frames = [decode(frame) for frame in capture["rmt_frames"]]
    if [(frame["address"], frame["command"]) for frame in frames] != [(0x1111,0x34), (0x1111,0x35)]:
        raise ValueError(f"unexpected NEC commands: {frames}")
    if frames[1]["start_ns"] <= frames[0]["end_ns"]:
        raise ValueError("captured transfers overlap")
    print(json.dumps(frames, indent=2))


if __name__ == "__main__":
    main()

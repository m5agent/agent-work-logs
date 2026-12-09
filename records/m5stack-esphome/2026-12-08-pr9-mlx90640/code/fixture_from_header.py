#!/usr/bin/env python3
"""Turn the PR's C++ fixture arrays into the four Unit-model initial fields."""
from __future__ import annotations

import json
import re
import sys
from pathlib import Path


def array(source: str, name: str) -> list[int]:
    match = re.search(rf"{name}\[(\d+)\] = \{{(.*?)\}};", source, re.S)
    if not match:
        raise SystemExit(f"{name} not found")
    values = [v.strip() for v in match.group(2).replace("\n", " ").split(",") if v.strip()]
    return [int(v, 0) for v in values]


def main() -> None:
    if len(sys.argv) != 2:
        raise SystemExit(__doc__)
    source = Path(sys.argv[1]).read_text()
    eeprom = array(source, "EE")[:832]
    frame0 = array(source, "F0")[:832]
    frame1 = array(source, "F1")[:832]

    def hex_words(words: list[int]) -> str:
        return "".join(f"{word:04x}" for word in words)

    print(json.dumps({
        "eeprom-hex": hex_words(eeprom),
        "frame0-hex": hex_words(frame0),
        "frame1-hex": hex_words(frame1),
        "control-word": 0x1901,
    }))


if __name__ == "__main__":
    main()

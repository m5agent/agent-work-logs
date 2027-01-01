#!/usr/bin/env python3
"""Compile M5GFX C++ TUs without selected component include paths.

Usage example (run from an ESP-IDF project whose build directory contains
compile_commands.json):

  python3 compile_pruned.py \
    --compile-commands build_head/compile_commands.json \
    --m5gfx-dir idf_test/components/M5GFX \
    --source-root ../repo \
    --out-dir /tmp/pr490_head_objs \
    --strip-component esp_driver_ledc \
    --strip-component esp_hal_ledc \
    --strip-component esp_driver_i2s \
    --strip-component esp_hal_i2s
"""

import argparse
import json
import os
import shlex
import subprocess
import sys


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--compile-commands", required=True)
    ap.add_argument("--m5gfx-dir", required=True)
    ap.add_argument("--source-root", required=True)
    ap.add_argument("--out-dir", required=True)
    ap.add_argument("--strip-component", action="append", default=[])
    args = ap.parse_args()

    m5gfx_dir = os.path.abspath(args.m5gfx_dir)
    source_root = os.path.abspath(args.source_root)
    os.makedirs(args.out_dir, exist_ok=True)
    with open(args.compile_commands) as f:
        cc = json.load(f)

    entries = [
        e for e in cc
        if os.path.abspath(e["file"]).startswith(m5gfx_dir + os.sep)
        and e["file"].endswith(".cpp")
    ]
    strip_dirs = ["/" + name + "/" for name in args.strip_component]
    fail = 0

    for e in entries:
        argv = shlex.split(e["command"])
        newargs = []
        i = 0
        while i < len(argv):
            a = argv[i]
            if a in ("-o", "-MF", "-MT"):
                i += 2
                continue
            if a.startswith("-I") and any(d in a for d in strip_dirs):
                i += 1
                continue
            if a == "-I" and i + 1 < len(argv) and any(d in argv[i + 1] for d in strip_dirs):
                i += 2
                continue
            if a.startswith("-I") and os.path.abspath(a[2:]) == os.path.join(m5gfx_dir, "src"):
                newargs.append("-I" + os.path.join(source_root, "src"))
                i += 1
                continue
            newargs.append(a)
            i += 1

        rel = os.path.relpath(os.path.abspath(e["file"]), m5gfx_dir)
        src = os.path.join(source_root, rel)
        newargs = [
            src if (not a.startswith("-") and os.path.basename(a) == os.path.basename(e["file"])) else a
            for a in newargs
        ]
        obj = os.path.join(args.out_dir, os.path.basename(e["file"]) + ".o")
        newargs = [newargs[0], "-o", obj] + newargs[1:]
        p = subprocess.run(newargs, cwd=e["directory"], capture_output=True, text=True)
        name = os.path.basename(e["file"])
        warns = [l for l in p.stderr.splitlines() if "warning:" in l]
        print(f"{'OK' if p.returncode == 0 else 'FAIL'} {name} warnings={len(warns)}")
        if p.returncode != 0:
            fail += 1
            for l in p.stderr.splitlines():
                if "error:" in l or "fatal error" in l:
                    print("   ", l)
        for w in warns[:5]:
            print("   ", w)
    sys.exit(1 if fail else 0)


if __name__ == "__main__":
    main()

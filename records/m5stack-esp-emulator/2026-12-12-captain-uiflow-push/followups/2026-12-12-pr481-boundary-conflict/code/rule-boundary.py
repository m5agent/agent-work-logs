"""Clocked MirroredConsole replay, with a two-rule oracle for the test schedule."""

from pathlib import Path
import json
import tempfile
from unittest.mock import patch

import device_service_esp32sim as runtime


def replay(length, literal_rules):
    with tempfile.TemporaryDirectory() as directory:
        root = Path(directory)
        combined = root / "combined.log"
        captures = {"uart0": root / "uart0.log", "usb": root / "usb.log"}
        console = runtime.MirroredConsole(combined, captures["uart0"], captures["usb"])
        prefix = b"x" * length
        suffix = b"_UART_SUFFIX\n"
        usb = b"REVIEW_EDGE_USB\n"

        def recorded():
            return combined.read_bytes() if combined.exists() else b""

        def emit(source, data):
            with captures[source].open("ab") as raw:
                raw.write(data)
            console.feed(source, data)

        with patch.object(runtime.time, "monotonic") as clock, patch.object(runtime.threading, "Timer") as timer:
            clock.return_value = 0.0
            emit("uart0", prefix)
            uart = console.sources["uart0"]
            initial_idle_ms = round(uart.flush_after * 1000)
            for elapsed in (0.09, 0.18):
                clock.return_value = elapsed
                if console.idle_timer is not None:
                    timer.call_args.args[1]()
            clock.return_value = 0.2
            remaining = uart.end - uart.offset
            eligible = remaining >= console.LONG_LINE_BYTES and uart.flush_after is not None and 0.2 < uart.flush_after
            held = literal_rules and eligible
            if not held:
                # For this schedule, any visible non-newline bytes at 200 ms
                # came from UART0. This directly evaluates the source switch rule.
                if literal_rules and recorded() and not recorded().endswith(b"\n"):
                    with combined.open("ab") as file:
                        file.write(b"\n")
                emit("usb", usb)
            at_usb = {"usb_visible": usb in recorded(), "uart_prefix_visible": prefix in recorded()}
            for elapsed in (0.27, 0.36):
                clock.return_value = elapsed
                if console.idle_timer is not None:
                    timer.call_args.args[1]()
            clock.return_value = 0.4
            emit("uart0", suffix)
            if held:
                emit("usb", usb)
            output = recorded()
            console.close()
        assert captures["uart0"].read_bytes() == prefix + suffix
        assert captures["usb"].read_bytes() == usb
        return {
            "prefix_bytes": length,
            "output_mode": "two rules" if literal_rules else "7c1a69fa",
            "initial_idle_ms": initial_idle_ms,
            "usb_arrival_ms": 200,
            "uart_suffix_arrival_ms": 400,
            "eligible_for_hold": eligible,
            **at_usb,
            "intact_uart_line": prefix + suffix in output,
            "separate_usb_line": usb.rstrip(b"\n") in output.splitlines(),
            "ordering": (output.replace(prefix, b"<UART prefix>").splitlines()),
        }


def replay_prompt(literal_rules, usb_next):
    with tempfile.TemporaryDirectory() as directory:
        root = Path(directory)
        combined, uart, usb = [root / name for name in ("console.log", "uart0.log", "usb.log")]
        console = runtime.MirroredConsole(combined, uart, usb)
        prompt = b"REVIEW_UART_PROMPT> " if usb_next else b">>> "
        with patch.object(runtime.time, "monotonic") as clock, patch.object(runtime.threading, "Timer") as timer:
            clock.return_value = 0.0
            uart.write_bytes(prompt)
            console.feed("uart0", prompt)
            clock.return_value = 0.09
            timer.call_args.args[1]()
            assert combined.read_bytes() == prompt
            clock.return_value = 0.2
            if usb_next:
                data = b"REVIEW_LIVE_USB\n"
                usb.write_bytes(data)
                if literal_rules:
                    with combined.open("ab") as file:
                        file.write(b"\n")
                console.feed("usb", data)
            else:
                data = b"print(2387+17)\n"
                with uart.open("ab") as file:
                    file.write(data)
                console.feed("uart0", data)
            lines = combined.read_bytes().decode().splitlines()
            console.close()
        return lines


def main():
    observed = [replay(length, mode) for length in (4095, 4096) for mode in (False, True)]
    for row in observed:
        row["ordering"] = [line.decode() for line in row["ordering"]]
        print(json.dumps(row))
    baseline, bounded, _, positive_control = observed
    assert baseline["initial_idle_ms"] == 90 and not baseline["intact_uart_line"]
    assert bounded["initial_idle_ms"] == 90 and bounded["separate_usb_line"] and not bounded["intact_uart_line"]
    assert bounded["ordering"] == ["<UART prefix>", "REVIEW_EDGE_USB", "_UART_SUFFIX"]
    assert positive_control["initial_idle_ms"] == 500 and positive_control["intact_uart_line"]
    for literal_rules in (False, True):
        joined = replay_prompt(literal_rules, usb_next=True)
        echo = replay_prompt(literal_rules, usb_next=False)
        assert joined == (["REVIEW_UART_PROMPT> ", "REVIEW_LIVE_USB"] if literal_rules
                          else ["REVIEW_UART_PROMPT> REVIEW_LIVE_USB"])
        assert echo == [">>> print(2387+17)"]
        print(json.dumps({"output_mode": "two rules" if literal_rules else "7c1a69fa",
                          "cross_source_prompt": joined, "same_source_echo": echo}))
    assert not positive_control["usb_visible"] and positive_control["ordering"] == [
        "<UART prefix>_UART_SUFFIX", "REVIEW_EDGE_USB"
    ]


if __name__ == "__main__":
    main()

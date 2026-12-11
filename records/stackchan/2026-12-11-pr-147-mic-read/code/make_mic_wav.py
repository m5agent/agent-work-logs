#!/usr/bin/env python3
"""Generate the 3 s, 440 Hz, 16 kHz mono s16le WAV fixture."""
import math, struct, wave

RATE, SECONDS, AMP, FREQ = 16000, 3.0, 6000, 440.0
with wave.open("mic-440-16k-mono.wav", "wb") as wav:
    wav.setnchannels(1)
    wav.setsampwidth(2)
    wav.setframerate(RATE)
    frames = bytearray()
    for i in range(int(RATE * SECONDS)):
        frames += struct.pack("<h", int(AMP * math.sin(2 * math.pi * FREQ * i / RATE)))
    wav.writeframes(frames)

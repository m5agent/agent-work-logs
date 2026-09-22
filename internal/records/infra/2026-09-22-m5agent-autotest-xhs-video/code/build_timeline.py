import json, subprocess, os

FPS = 30
LEAD_IN = 1.2
GAP = 0.45
OUTRO_TAIL = 3.6

def dur(path):
    out = subprocess.run(
        ["ffprobe", "-v", "error", "-show_entries", "format=duration",
         "-of", "default=nw=1:nk=1", path],
        capture_output=True, text=True, check=True).stdout.strip()
    return float(out)

lines = [l.strip() for l in open("lines.txt", encoding="utf-8") if l.strip()]
items = []
t = LEAD_IN
for i, text in enumerate(lines, start=1):
    f = f"audio/line{i}.aiff"
    d = dur(f)
    items.append({"i": i, "file": f, "text": text, "start": round(t, 4),
                  "dur": round(d, 4), "end": round(t + d, 4)})
    t = t + d + GAP

total = round(items[-1]["end"] + OUTRO_TAIL, 3)

# scene boundaries: start slightly before the narration line
SCENE_LEAD = 0.0
scenes = []
for it in items:
    scenes.append({"start": round(it["start"] - SCENE_LEAD, 4), "audioStart": it["start"]})
scenes.append({"start": round(items[-1]["end"] + 0.35, 4), "audioStart": None})

time = {
    "fps": FPS,
    "totalSeconds": total,
    "totalFrames": int(round(total * FPS)),
    "lines": items,
    "sceneStarts": [s["start"] for s in scenes],
}
json.dump(time, open("timeline.json", "w"), ensure_ascii=False, indent=2)

# narration track via adelay + amix
inputs, filters, refs = [], [], []
for idx, it in enumerate(items):
    inputs += ["-i", it["file"]]
    ms = int(round(it["start"] * 1000))
    filters.append(f"[{idx}]adelay={ms}|{ms}[a{idx}]")
    refs.append(f"[a{idx}]")
filters.append("".join(refs) + f"amix=inputs={len(items)}:normalize=0:duration=longest[nar]")
fc = ";".join(filters)
subprocess.run(["ffmpeg", "-y", "-hide_banner", "-loglevel", "error", *inputs,
                "-filter_complex", fc, "-map", "[nar]",
                "-ar", "48000", "-ac", "2", "audio/narration.wav"], check=True)

print(json.dumps(time, ensure_ascii=False, indent=2))
print("narration.wav built")

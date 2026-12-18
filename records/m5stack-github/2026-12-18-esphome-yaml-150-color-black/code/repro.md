# Reproduction

## 1. Build the real factory config (PR head)

ESPHome 2026.11.3, PR #150 head `0fb00c61e16cc36500e7933f3304542d9bc05680`:

```bash
esphome config examples/kit/air-quality-v1-rev1.factory.yaml
esphome compile examples/kit/air-quality-v1-rev1.factory.yaml
```

Both commands return rc=0 (`Configuration is valid!`, `Successfully compiled program.`).

## 2. Host-level rendering A/B

`preview-base.yaml` and `preview-pr.yaml` are ESPHome `host` platform configs using the
`sdl` display in headless 200x200 mode. They reuse the repository fonts and the
`main_page` / `detail_page` lambdas from the Air Quality kit, add `it.fill(Color::WHITE)`
to model the e-paper white background, and stub the sensor/time entities with template
sensors and `time: platform: host`. The only difference between the two configs is the
PR's `Color::BLACK` arguments.

With ESPHome 2026.11.2:

```bash
esphome compile preview-base.yaml   # or preview-pr.yaml
.esphome/build/<name>/.pioenvs/<name>/program
```

Each run writes `.esphome/snapshots/<name>/main_page.bmp` and `detail_page.bmp` and exits
with rc=0 via the `capture_all` script. The archived PNGs in `../evidence/` are converted
from those BMPs. The base config renders only faint gray anti-aliased outlines; the PR
config renders solid black text.

The `about_page` was not included in the host preview because it needs Wi-Fi/API stubs;
it is still covered by the real firmware compile and the 31-call source check.

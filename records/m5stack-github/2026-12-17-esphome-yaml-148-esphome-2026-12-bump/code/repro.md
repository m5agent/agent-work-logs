# Reproduction steps

Use a local ESPHome 2026.12.1 environment (ESP-IDF 6.1.1) and a clean checkout of the PR head.

```bash
gh pr view 148 --repo m5stack/esphome-yaml --json number,title,state,author,body,comments
git fetch https://github.com/m5stack/esphome-yaml.git main pull/148/head:pr148
git checkout pr148
esphome version   # expect 2026.12.1

for cfg in \
  examples/switch/atom-socket.factory.yaml \
  examples/kit/atoms3u.factory.yaml \
  examples/kit/powerhub.factory.yaml \
  examples/kit/station-bat.factory.yaml; do
  esphome config "$cfg"
  esphome compile "$cfg"
done
```

Notes:
- External component branches resolve to `m5stack/esphome@feat-powerhub`
  (`11d18fbfe540956a3f7c91c51fb3c661355185c2`) and `m5stack/esphome@feat-axp`
  (`e11d2e735c69299a63bed7b744345a4bf3507437`).
- If Google Fonts is unreachable, temporarily substitute a local monospace font for the four
  `gfonts://Share Tech Mono` entries in `common/station-bat-base.yaml` only for the build,
  then restore the file; keep that caveat in the report.

Virtual-device checks (local Device Service; endpoint omitted from public records):
- upload each firmware.factory.bin as a merged artifact, create a firmware record for the
  matching profile, create a session, wait ~30 s, read state and serial, delete session.
- `atoms3u` profile: expect `setup() finished successfully!`, `reset_count=0`.
- `atom-lite` profile: both PR and current-main atom-socket build hit a loopTask task watchdog
  after setup; build main baseline (`examples/switch/atom-socket.factory.yaml` at
  `5aee91f68bcb5fb11a54a77591eb620708b1d616`) under ESPHome 2026.12.1 and compare.
- No Station-Bat or PowerHub profile is present in the live device list (45 profiles), so no
  virtual runtime check is possible for those two configs.

# esp32sim browser defaults for five M5Stack boards

- Date `2026-12-01`
- Result `PASS` for the scoped local browser virtual-device cases. CoreMatrix remains a separate port.
- Work type `code_change`
- Scope [Public M5Stack ESP Emulator workbench](https://m5agent.github.io/m5stack-esp-emulator/)
- Source `m5stack-esp-emulator@9202f4e7709ba04c284bdc2151e56e1c576bf222` and `esp32sim@95b970d526e7335188c3ea237819f7c7e1bcb089`
- Environment Chromium, local mixed static export, release Rust 1.99.1 WASM, dedicated Workers

AtomU and classic Atom Echo can run in the workbench. AtomS3R and StickC Plus2 select esp32sim. Cardputer K132 retains esp32sim with corrected Fn and Opt switches.

See the [report](report.md), [run record](run.json) and [browser evidence summary](evidence/browser.summary.json). Public deployment and physical hardware are `NOT RUN` in this task. CoreMatrix has a port plan in the report.

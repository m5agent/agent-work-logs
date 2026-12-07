# Core P4X exterior model

- Date `2026-12-07`
- Result `PASS` for scoped browser visuals and virtual-device display and touch
- Work type `code_change`
- Platform `m5agent/m5stack-esp-emulator @ 7885ffbe8d54287d64a4d369224919387af775f6`
- Model `yuyun2000/m5stack-models @ ecd0481f876fcb26ea8bed25ef20a3f356962614`
- Environment Chromium 156.0.8078.4, local static export, esp32sim browser-WASM for the guest check

The C157 shell uses official CAD with a centered 43.2 mm square LCD and a left-edge power control. The non-WebGL shell uses a 430 px square silver enclosure and a 346 px square LCD. The browser workbench showed the running touch fixture on the model and accepted a click through its WebGL display.

- [Reproduction and limits](report.md)
- [Machine-readable receipt](run.json)
- [Sanitized runtime observations](evidence/summary.json)

Physical hardware, guest power delivery, and connector electrical behavior are outside this validation.

## Review follow-up

- Platform `m5agent/m5stack-esp-emulator @ 6620559c34554cbe39a38d98a34616ea262c6e4f`
- Model `yuyun2000/m5stack-models @ d1abae48bf3e9507f04376b2fc4c58cdb488c9cd`
- Result `PASS` for both browser renderers, guest frame and touch, and the inactive power cap
- [Follow-up reproduction](report.md#review-follow-up)
- [Follow-up evidence summary](evidence/review-fixes-summary.json)

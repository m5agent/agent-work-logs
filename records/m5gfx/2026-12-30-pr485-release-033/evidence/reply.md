## Review: Release 0.3.3

No blocking issues found.

**Evidence level:** virtual-device validation (smoke) + host-level tests + code-level verification. Full record: https://github.com/m5agent/agent-work-logs/blob/351137863ab340d2c9634052910d622dd50864cc/records/m5gfx/2026-12-30-pr485-release-033/README.md

**Merge and version checks (code-level)**
- Base `master` is tag `0.3.2` (`7b6f7d1`); head `develop` is `376520f` and contains the base: `master..head` = 23 commits, `head..master` = 0. No master-only changes can be lost. Diff: 21 files, +1270/-100.
- Version fields are consistent at 0.3.3 / LGFX 1.3.3: `library.properties`, `library.json`, `idf_component.yml`, `src/lgfx/v1/gitTagVersion.h`; no remaining `0.3.2` references in head.
- The PR body is only `Release 0.3.3.` and does not include a change summary like the 0.3.1/0.3.2 release PRs (non-blocking note).

**Host and CI**
- `extras/board_spec`: `npm run generate` produced no drift; `npm run verify` passed Catalog check, Node tests, and 34/34 C++ host tests.
- CI at head `376520f`: 76/77 checks pass. The single failure is the `Forward events to WeCom digest` workflow (404 dispatching to the digest repository, notification infrastructure, unrelated to this PR). Arduino Build, ESP-IDF Build, SourceCheck, Board specification, and Board detection host tests all pass.

**Virtual-device smoke (ESP-IDF v6.1 build, PR head sources, library untouched)**
- `core2`: `[Autodetect] M5StackCore2`, `smoke: M5GFX 0.3.3 LGFX 1.3.3`, `init=1 board=2 width=320 height=240`; frame 320x240.
- `sticks3`: `[Autodetect] board_M5StickS3`, `init=1 board=26 width=135 height=240`; frame 135x240.
- `stopwatch`: `[Autodetect] board_M5StopWatch`, `init=1 board=30 width=466 height=466`; frame 466x466 (matches #479).
- `papercolor`: `[Autodetect] board_M5PaperColor`, `init=1 board=28 width=400 height=600`; frame 400x600 (captured after waiting for e-paper refresh).

All four sessions printed the 0.3.3 version and painted the expected smoke pattern. The harness and configs are under `code/` in the record.

**NOT RUN / limits**
- Hardware validation: NOT RUN (no physical hardware).
- Release-tree smoke only; individual fixes in #478-#483 were not replayed.
- PV61522 (PaperColor Max) has no matching profile in the available virtual-device catalog; `papercolor` is the 400x600 E Ink Spectra 6 path (`Panel_ED2208`). Tab5/ESP32-P4 DSI was not run.
- Tag creation and package-registry ingestion were not tested.

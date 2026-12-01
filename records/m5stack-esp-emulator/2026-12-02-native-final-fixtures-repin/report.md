# Native Device Service final fixtures pin

The host candidate is `0c1a2149020a0edcc6b79f8505ae098a43bdecd3` and the native runtime is fork `c51955bc06e123b98a371208e12598a0152354ac`, tag `m5-milestone-255-final-fixtures-20261202`. The updated CoreS3 UART peer list changed the context of the existing StackChan servo-state overlay hunk. The rebased overlay has the same added and removed code lines. The tagged fork and overlay built both native ARM64 executables through the standard bootstrap.

The fork qualification covered 2,163 workspace tests, both strict Clippy lanes, source WASM, four sentinels, CoreS3 15/15, ADV 11/11, Tab5 25 PASS with one documented defect and two absent originals, and six radio pairs. The local repin check reran the exact S3 UART wire-idle timeout test. [Exact-head fork qualification](https://github.com/m5agent/agent-work-logs/blob/ef2369a0a2673167fa3b40a5477a3d84e906af89/records/m5stack-esp-emulator/2026-11-30-esp32sim-browser-workbench/followups/2026-12-02-final-issue-255-fixtures-gate/report.md)

| Recheck | Packaged native result |
|---|---|
| #351 DeskFolio on PaperS3 | FastEPD frame and next completed refresh after touch |
| #352 MidMod on StickC Plus2 | A+B and both double-clicks accepted |
| #357 FeiyuOS on Cardputer ADV | Exact direct Escape request accepted |
| Same-board ADV keyboard fixture | TCA8418 FIFO `83 81 01 03` at [0.0, 20.0, 120.001, 140.0] ms relative GPIO11 virtual time |

FeiyuOS covers the HTTP result. The pinned keyboard docs firmware demonstrates guest matrix consumption on the same packaged runtime and service path. The prior regression record retains its app observation boundary. [Prior #357 replay](https://github.com/m5agent/agent-work-logs/blob/05189c645b5f745afab33f5c936a724090b28699/records/m5stack-esp-emulator/2026-12-02-issue-357-native-cardputer-navigation/report.md)

Python 3.12 platform validation and all four validators passed. Ran 2620 tests in 221.288s, with 11 skipped. PR scope and whitespace checks passed. The receipts record exact input, flash, package and evidence digests. Physical hardware was NOT RUN.

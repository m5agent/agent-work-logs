# Documentation embed publication

The workbench now accepts a compact iframe launch URL that binds the guest
to a device and firmware SHA-256. Its version 1 parent bridge checks the origin
and source window. The browser verifies that an optional Wi-Fi/SNTP fixture is
allowlisted for the actual image before it creates a Worker. The full-workbench
link preserves that fixture request. Compact status and resize messages are
deduplicated.

## Browser-WASM virtual-device validation

The 2026-12-02 local export used esp32sim source
`d9b9e92bfc924aa2ac10ea540f516a3893fa96c8` and WASM
`25f6ff561be80e494aa8c245fa38d28207708a99e75c89215577b4d3b0e7ce8e`.
Firmware archive commit
`9803a2ebb182082470cf9bc8485822e93bfd5a8e`.
Chrome 158.0.8127.37 executed the pinned examples.

- Eight Phase 1 examples passed, with CoreS3 touch and Cardputer-ADV keyboard
  changing guest pixels. Closing the iframe released its dedicated Worker.
- Phase 2 passed one smoke per device, 24/24 after a NanoC6 UART button retry.
  The initial sweep had a NanoC6 failure and the Tab5 sidecar was unavailable.
- CoreS3, ADV and StickC Plus2 iframe document scroll/client heights matched
  at 1440 px. The initial CoreS3 build overflowed before the viewport fix.
- Nine RTC examples showed modeled DHCP, DNS and SNTP traffic. Seven
  second-resolution displays were within 3.507 s of host time. PaperColor and
  PaperMono had minute-resolution displays and guest serial sync markers.
- Same-origin analytics replay caused sustained renderer heap and listener
  growth. With replay disabled, the 240 s samples reached 60.0, 55.5 and
  60.0 rAF/s for CoreS3 Touch, CoreS3 RTC and ADV Keyboard respectively.

## Scope and rollback

The local release gate is host-side and the rebased source uses a newer esp32sim
pin. Physical hardware, a separate LAN client, hosted Pages deployment of the
compact path, the full device/example catalog and a fresh guest matrix are
NOT RUN. Rollback of emulator source is a revert of the merge commit.

## Rebased source gate

The initial run found that the new status row exceeded the existing 450-line
documentation limit. The status page was shortened and the snapshot regenerated.
The host-default Node 26 also rejected an option used by existing test wrappers.
The complete rerun used Python 3.12.14 and Node 20.20.2, the CI major versions.

```sh
PYTHONPATH=platform/tools python3 -m unittest discover -s platform/tests -p 'test_*.py'
python3 platform/tools/runtime_coverage.py --check
python3 platform/tools/peripheral_catalog.py --check
python3 platform/tools/qemu_profiles.py --check
python3 platform/tools/project_snapshot.py --check
npm run --prefix platform/tests test:contracts
git diff --check
git diff --check origin/main...HEAD
python3 platform/tools/check_pr_scope.py --base origin/main --head HEAD
PYTHONPATH=platform/tools python3 -m unittest discover -s platform/tests -p 'test_docs*.py'
```

PASS. The Python suite ran 2,620 tests in 217.151 seconds, with 11 skipped.
All four validators and Node contracts passed. Both whitespace checks and scope
passed with zero new evidence bytes. The docs suite passed 51 tests, including
relative links, and both homepages rendered the new embed sections.

The rebased head `3132fa20cbd875f3d3ddb5515979c97f5abe3416` is based on `500c662d7a8db15380bacd796b6ed2daebd20e09`.
At initial readback, both PR CI jobs were pending and the PR was mergeable.
[PR #366](https://github.com/m5agent/m5stack-esp-emulator/pull/366) · [Per-firmware validation ledger](https://github.com/m5agent/m5stack-esp-emulator/blob/3132fa20cbd875f3d3ddb5515979c97f5abe3416/docs/validation-ledger.md#2026-12-02-virtual-device-validation-browser-wasm)

The supplemental startup-preparation and offline Unit contracts ran 210 cases
with three skips. Python compilation and all 12 TLS fleet migration checks
also passed. The two Actions event runs are linked below.
[Push CI](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/47020004871) · [PR CI](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/47020030986)

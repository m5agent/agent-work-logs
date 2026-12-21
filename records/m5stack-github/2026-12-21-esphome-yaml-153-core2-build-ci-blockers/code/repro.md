# Reproduction

All commands run from a checkout of PR #153 head `a6f2d7d0e1a3d861d6960f2f96998748fe6f0526`
(base `94496b5ab89195826cb1686e4764e3a03fdf7a8a`).

## Toolchain

```bash
python3.13 -m venv /tmp/esphome-145-venv
/tmp/esphome-145-venv/bin/pip install esphome==2026.12.1
/tmp/esphome-145-venv/bin/esphome version   # Version: 2026.12.1
```

## 1. CI target discovery

```bash
python3 .ci/scripts/firmware_ci.py discover --set firmware \
  --changed-from 94496b5ab89195826cb1686e4764e3a03fdf7a8a \
  --changed-to   a6f2d7d0e1a3d861d6960f2f96998748fe6f0526
# exit 1: both new core2 factory configs are not listed in .ci/firmware-targets.toml
```

## 2. Configuration and build

```bash
python3 .ci/scripts/firmware_ci.py prepare-secrets --config examples/kit/cores3-base-bsp.factory.yaml
/tmp/esphome-145-venv/bin/esphome config  examples/kit/core2-bsp-v1-rev0.factory.yaml  # FAIL: missing board/system.yaml
/tmp/esphome-145-venv/bin/esphome config  examples/kit/core2-bsp-v1-rev1.factory.yaml  # FAIL: missing board/system.yaml
/tmp/esphome-145-venv/bin/esphome config  examples/kit/cores3-base-bsp.factory.yaml   # valid
/tmp/esphome-145-venv/bin/esphome config  examples/kit/powerhub.factory.yaml         # valid
/tmp/esphome-145-venv/bin/esphome compile examples/kit/cores3-base-bsp.factory.yaml
/tmp/esphome-145-venv/bin/esphome compile examples/kit/powerhub.factory.yaml
```

## 3. Diagnostic scratch run (not PR head)

In a disposable copy only, replace `board/system.yaml` with `board/core.yaml` in
`common/core2/core2-bsp-v1-rev0.yaml` and `common/core2/core2-bsp-v1-rev1.yaml`
(see `evidence/scratch-include-rename.diff`), then repeat `esphome config` and
`esphome compile` for both Core2 factories.

Virtual devices are created through the local Device Service using the merged
`firmware.factory.bin`, `device_id: cores3` for CoreS3 and `device_id: core2` with
`runtime_variant` `axp192`/`axp2101` for the Core2 scratch builds. Upload the artifact,
register a merged firmware, create an esp32sim session, wait for `running`, read
`/serial` and `/frame.png`, then delete the session.

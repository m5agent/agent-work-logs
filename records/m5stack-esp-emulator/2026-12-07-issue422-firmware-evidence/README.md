# Basic v2.7 firmware evidence identity

The same merged AD Arcade v1.10.1 image booted on esp32sim before and after the fix. The original ZIP failed the review service validator with the firmware record SHA. The fixed ZIP passed with that SHA and all eight ZIP members verified.

- [Issue #422](https://github.com/m5agent/m5stack-esp-emulator/issues/422)
- [Reproduction and scope](report.md)
- [Execution identities](run.json)
- [Validator summary](evidence/validator-summary.txt)

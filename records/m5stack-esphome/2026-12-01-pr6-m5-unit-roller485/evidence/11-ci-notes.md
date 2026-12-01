# CI checks run locally

| Check | Command | Result |
| --- | --- | --- |
| host unit tests | `script/cpp_unit_test.py m5_unit_roller485` | PASS: 22 tests from 6 suites |
| component build | `script/test_build_components.py -c m5_unit_roller485 -t esp32-idf` | PASS: 1 passed, 0 failed |
| repo custom checks | `script/ci-custom.py -c` | exit 0 |
| CODEOWNERS generator | `script/build_codeowners.py --check` | FAIL on the current `m5-dev` baseline |

The CODEOWNERS failure is pre-existing, not caused by this PR. Regenerating on
the PR head changes 51 lines for unrelated components already present on
`m5-dev` (for example `aw87559`, `aw88298`, `axp192`, `axp2101`, `dual_kmeter`,
`ftservo/*`, `lp5562`, `m5_chain_*`, `m5_module_4relay`, `m5_powerhub`), while
the new `esphome/components/m5_unit_roller485/* @m5stack` line is already exactly
what the generator emits. The PR's own entry is correct.

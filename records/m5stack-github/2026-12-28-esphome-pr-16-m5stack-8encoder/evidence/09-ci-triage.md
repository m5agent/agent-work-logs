# GitHub Actions triage (run 52207872357, head ed45c00)

- Test components batch (m5stack_8encoder): validation/compile step `Test Summary: 1 passed, 0 failed`;
  job marked failed only in post-step `Print ccache statistics` (`ccache: command not found`).
- pytest (3.12/3.13/3.14, ubuntu/windows): 37 local m5stack_8encoder schema tests all PASSED in CI logs;
  job failures are base `lp5562` test import errors (`_final_validate`, `_tenths`) and
  `test_every_component_defines_its_domain` listing 34 pre-existing components (m5stack_8encoder not listed).
- Lint/format prek: failed on pre-existing m5-dev files; zero `m5stack_8encoder` paths in hook output.
- pylint / ci-custom: failed on pre-existing files; zero `m5stack_8encoder` references.
- Test downstream esphome/device-builder: `xiao_ble is out of sync with its manifest` (unrelated).
- External component comment: missing GitHub App `client-id` credential configuration (infra).
- C++ unit tests, clang-tidy (all targets), memory impact PR/target builds: PASS.
- Local: pytest 37 passed, cpp_unit_test 2 passed, ruff check/format passed,
  test_build_components -e config 1 passed.

# Host test for PR #138 gate and URI logic

`webrepl_gate_host_test.c` extracts the three changed functions verbatim from
`m5stack/components/webrepl/webrepl.c` at PR head `891e816c` and compiles them
against mocked NVS and Wi-Fi symbols. It does not exercise ESP-IDF runtime code.

Build and run:

```sh
cc -std=c11 -Wall -Wextra -Werror -o webrepl_gate_host_test webrepl_gate_host_test.c
./webrepl_gate_host_test
```

The mock MAC uses all-zero bytes and the test only validates the 12-hex-char MAC
shape; no real device identity is present.

# Reproduction summary

- Repository: `m5stack/M5Tab5-UserDemo @ 5bff566f0166032a9c1c5a23644a7ae075028091`
- Toolchain: ESP-IDF `v5.5.7`, `riscv32-esp-elf-gcc 14.2.0`
- Dependencies: `python3 fetch_repos.py` (mooncake-ui `38d4fe32c476`)

## Steps and results

1. Start without `sdkconfig`; run `idf.py reconfigure` in `platforms/tab5`.
   - Result: exit 0; creates `sdkconfig` from `sdkconfig.defaults` with Tab5X values:
     `# CONFIG_ESP_HOSTED_MEMPOOL_PREFER_SPIRAM is not set`,
     `CONFIG_CACHE_L2_CACHE_LINE_128B=y`, `CONFIG_ESP32P4_REV_MIN_301=y`.
   - The menuconfig CMake target performs the same config-generation step before opening
     the UI.
2. Switch the saved config to `CONFIG_ESP32P4_SELECTS_REV_LESS_V3=y` and
   `CONFIG_ESP32P4_REV_MIN_FULL=100` (the values written by choosing
   "Enabled, minimum revision v1.0").
   - Result: `idf.py reconfigure` exits 2 with the exact issue error at
     `main/CMakeLists.txt:74`; ESP-Hosted PREFER_SPIRAM remains unset and L2 line remains
     128.
3. Also set `CONFIG_ESP_HOSTED_MEMPOOL_PREFER_SPIRAM=y` and
   `CONFIG_CACHE_L2_CACHE_LINE_64B=y`.
   - Result: `idf.py reconfigure` exits 0; `idf.py build` exits 0.
   - Output: `m5stack_tab5.bin` size `0x521f00` bytes (5,385,984), 49% free in the
     `0xa00000` app partition.
   - SHA-256: bin `0f8b962b5cc56b0c35f00a134a2023fece2397147a8c55380327de23a19f6f3b`,
     elf `e0849ccee98271e360699127a3fd70a483891d88012109d02d0de79f7ebf4b47`.

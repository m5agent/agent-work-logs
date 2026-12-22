# 复现与构建步骤

```bash
gh repo clone m5stack/M5Unit-CardKB2-UserDemo cardkb2-review -- --depth 50
cd cardkb2-review
gh pr diff 3 --repo m5stack/M5Unit-CardKB2-UserDemo
git fetch origin pull/3/head:pr3 --depth=1
git checkout pr3

cd src
source <esp-idf-v6.1>/export.sh
idf.py fullclean
idf.py build
```

缺陷为代码级静态复核：

1. 对照 `src/main/bsp/bsp_drone_scan.c` 的 `s_dup_opened`、`stack_down()`、`stack_up()` 与 `controller_allow_repeat_advs()`。
2. 对照 ESP-IDF v6.1 `components/bt/controller/esp32c6/bt.c` 中 `esp_bt_controller_init()` -> `ble_controller_scan_duplicate_config()` 的调用。
3. 运行时复现需要 Unit CardKB2 实机或等价 ESP32-C61 BLE/I2C 设备；本次未执行。

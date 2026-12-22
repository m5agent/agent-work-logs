# m5stack/M5Unit-CardKB2-UserDemo PR #3 评审报告

## 背景

- 来源：https://github.com/m5stack/M5Unit-CardKB2-UserDemo/pull/3（作者 bmidgley）
- 目标：为 Unit CardKB2（ESP32-C61）固件增加 Fn+Space 监听蓝牙 Remote ID 无人机广播并按当前模式输出文本；同时包含 PR #2 的 I2C 方向键与 Enter CR 码，以及把 BLE HID 改为扩展广播以配合 BLE 5 扩展扫描。
- 条目状态：OPEN，无已有评论或 review；PR 自述 "Includes #2"。

## 结论

- 状态：`FAIL`（code-level verification；发现 1 个功能缺陷，建议修复后再合并）
- 缺陷：`src/main/bsp/bsp_drone_scan.c:1186` 的 `controller_allow_repeat_advs()` 被 `s_dup_opened` 保护只在进程生命周期内执行一次；该标志只在文件静态初始化时置 0，`stack_down()`（204-214 行）不复位。
  - 默认 I2C/UART/ESP-NOW 模式下，`bsp_drone_scan_stop()` 调用 `stack_down()`，下次扫描 `stack_up()` 重新调用 `esp_bt_controller_init()`。
  - ESP-IDF v6.1 `components/bt/controller/esp32c6/bt.c:1167` 在控制器初始化时调用 `ble_controller_scan_duplicate_config()`（996 行），重新启用默认地址去重过滤。
  - 因此第二次及之后的扫描会跳过关闭去重的代码，稳定地址无人机只上报一次后再次消失（正是文件头注释想解决的 Ruko 场景）。任何模式切换导致控制器重新初始化后也会复现。
  - 修复建议：每次扫描开始都调用关闭去重序列（去掉 `s_dup_opened` 守卫），或在 `stack_down()` 中将 `s_dup_opened` 复位。
- 次生并发风险：`app_factory.c` 的 `app_mode_apply()` 无条件调用 `bsp_blehid_deinit()`，未与 `s_type_lock` 串行；而 `app_type_drone_text()` 在 worker 任务（优先级 4）里循环调用 `bsp_blehid_send_key()`（每字符约 50 ms）。BLE HID 模式输入播报期间切换模式，可能释放 worker 正在使用的 HID 设备指针。未实机复现。
- 其余核对：`idf.py build`（ESP-IDF v6.1，target `esp32c61`）成功，改动文件无新增编译告警（仅 base 已有的 `bsp_i2c.c:61` unused-function 警告与 IDF 自身 CMake 警告），main.bin 0x1a1030 字节，分区剩余 16%。`build_hid_adv_raw()` 31 字节上限计算正确；`adv_item_t.data[251]` 与 ESP-IDF `adv_data[251]` 对齐；Remote ID 解码边界检查（各 AD/消息长度循环）未发现越界；I2C Enter/方向键码值与 README 一致。构建时 IDF 重新生成了大量 `src/sdkconfig` 条目（提交的 sdkconfig 混入较新 6.1-dev 配置），属非阻塞噪声。

## 证据

### 代码位置

```text
src/main/bsp/bsp_drone_scan.c
149: static int s_dup_opened = 0;
204: static void stack_down(void) { ... esp_bt_controller_deinit(); s_own_stack = false; }
1186: static void controller_allow_repeat_advs(void) {
1188:     if (s_dup_opened) { return; }
1191:     ble_vhci_disc_duplicate_set_period_refresh_time(1);
1192:     ble_vhci_disc_duplicate_mode_disable(0xFFFFFFFF);
1193:     s_dup_opened = 1;

ESP-IDF v6.1 components/bt/controller/esp32c6/bt.c
996:  void ble_controller_scan_duplicate_config(void)
1167:     ble_controller_scan_duplicate_config();
```

### 执行

- 环境：macOS arm64；ESP-IDF v6.1 (`export.sh`)；target `esp32c61`；无实机/虚拟设备。
- 命令：
  - `gh pr view 3 --json ...` / `gh pr diff 3`
  - `git fetch origin pull/3/head:pr3 && git checkout pr3`
  - `idf.py fullclean && idf.py build`
  - 设备服务设备列表与硬件测试台 overview 查询（见 `evidence/device-list.txt`）
- 结果：构建 exit 0；改动文件无新增告警；产物 SHA256 `6ab3455c...`（见 `evidence/build-summary.txt`）。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| physical hardware | NOT RUN | 无 Unit CardKB2 实机 |
| virtual-device validation | NOT RUN | 设备服务无 cardkb2 profile；ESP32-C61 仅 corematrix 且非同一产品 |
| host-level test | NOT RUN | 仓库无 host harness |
| build | PASS | ESP-IDF v6.1，target esp32c61，无告警 |
| code-level verification | PASS | 发现 1 个功能缺陷与 1 个并发风险 |
| runtime BLE/I2C/HID | NOT RUN | 无对应设备 |

## 风险与回滚

只读评审，未改动上游仓库、未 push、未关闭 PR。记录仅新增于工作日志仓库。

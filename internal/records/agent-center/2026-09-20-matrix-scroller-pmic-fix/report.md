# matrix 滚动字固件修复报告

## 背景

- DUT（ESP32-C61）能引导上一版固件，但应用启动即 `IOE1 revision read failed: ESP_ERR_INVALID_STATE`
  → `display init failed`，点阵全黑。
- 目标：让滚动字固件真正点亮并滚动显示。

## 结论

- 状态：`PASS`。
- 根因：缺少板级 PMIC（M5PM1 @0x6E）初始化；IOE1 因此不应答。
- 改动范围：任务工作区固件的 `main/idf_component.yml`、`main/CMakeLists.txt`、
  `main/corematrix_display.{h,cpp}`。
- 修复方式：改用官方 `m5stack/m5pm1` + `m5stack/m5ioe1` 组件，按官方顺序初始化；I2C 400 kHz。

## 证据

### 代码/配置

```text
main/idf_component.yml:
  m5stack/m5ioe1: ^1.0.9
  m5stack/m5pm1: ^1.0.7

corematrix_display.cpp:
  i2c_new_master_bus(GPIO0/GPIO1, 400kHz)
  M5PM1::begin(bus, 0x6E, 400000)      <- 新增
  M5IOE1::begin(bus, 0x4F, 400000, M5IOE1_INT_MODE_DISABLED)
  IOE1 PIN_4/PIN_5/PIN_2 配置（LED 使能 / Grove / 蜂鸣器电源）
  TM1680 @0x72 初始化与亮度设置（沿用）
```

### 执行

- 构建：IDF v5.5.5 容器，target esp32c61，16MB/DIO/80MHz；官方组件正常拉取并编译。
- 烧录：merged 镜像 298,080 字节，地址 0x0，命令 done 且 SHA/大小一致
  （SHA-256 `665758ac708d5d062749d87d1e349334fc2553ddec9165fb676b816410c25c62`）。
- 验证：真断电上电 → `M5PM1 initialized` → `M5IOE1 initialized (FW 57/W)` → `DISPLAY_READY`
  → `TEXT_SCROLL_VISIBLE` → 持续 `TEXT_SCROLL_FRAME`；相机抓帧确认点阵点亮并滚字。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | IDF v5.5.5 构建产出 app + merged 镜像 |
| flash | PASS | flash 命令 done，SHA/大小与请求一致 |
| transport | PASS | 串口日志完整，`uart_trusted=true` |
| device_response | PASS | IOE1 版本 0x57(W) 读回，GPIO 写读回校验通过 |
| data_behavior | PASS | `TEXT_SCROLL_VISIBLE` 与持续 `TEXT_SCROLL_FRAME` 标记 |
| visual_or_physical | PASS | 相机帧显示 16x16 点阵点亮并滚动字符 |
| delivery | NOT RUN | 未创建 GitLab MR |

## 验证边界

- 仍需"真断电上电"才能观察（平台复位缺陷未修）。
- 未做长时间稳定性与亮度/功耗测量。

## 风险与回滚

- 风险：无不可逆操作；eFuse/设备配置未改。
- 回滚：重新烧回任一历史镜像（例如官方恢复固件或上一版滚动字镜像）。

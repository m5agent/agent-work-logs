# 公开社区固件通用下载与静态 intake 报告

## 背景

- 来源：用户要求以后审查其他 M5Stack 设备的各种公开固件；
- 现象或需求：原下载入口只接受内置 UIFlow2 设备 ID，社区 firmware ID 需要
  手工推导 URL，且无法自动区分 metadata 正常、CDN 缺失和镜像无效；
- 目标：形成一个可复用的公开固件下载和静态检查入口。

## 结论

- 状态：`PASS`（下载器与静态分析），运行 `NOT RUN`；
- 关键判断：公开状态、CDN 可达、镜像结构有效是三个独立验收层；
- 改动范围：
  - `fetch_firmware.py` 新增 `--firmware-id`、`--device-slug`、
    `--analyze`、`--chip-id` 和 `--json`；
  - detail 缺少版本公开字段时，读取 `/versions` 并合并当前版本；
  - 下载前检查声明大小，读取上限 `96 MiB`；
  - HTTP 错误保留失败 URL，不能降级成空结果；
  - 可选调用现有 `analyze_firmware()`。

## 证据

### 代码或配置

```text
platform/tools/fetch_firmware.py
platform/tests/test_fetch_firmware.py
README.md
```

### 执行

成功样本：

```bash
python3 platform/tools/fetch_firmware.py \
  --firmware-id 1897200000000003445 \
  --device-slug cardputer-adv \
  --analyze --chip-id 0x9 \
  --cache /tmp/m5-public-firmware-intake --force --json
```

结果：

```text
firmware: WiFi CSI Radar ADV + m5 launcher 2.0
version id: 2111349678332530689
bytes: 4194304
sha256: 86a37d207c7a9f093db62e1218afccbf87cadc80a37085938919081fc63cf431
chip: esp32s3
analysis: PASS
app IDF: v5.5.4
warnings: 0
```

不可用样本：

```text
firmware: Open WiFi Scanner for M5StickS3 1.1
firmware id: 1897200000000003381
metadata: PUBLIC / PUBLISHED / STICKS3
download: HTTP 404
```

该结果证明 metadata 的 `PUBLISHED` 不能替代下载和镜像检查。

### Follow-up：下载成功不等于镜像结构有效

初版 CLI 在下载成功时直接输出 `PASS`，即使 `--analyze` 判定镜像无效。
CoreS3 UserDemo 暴露了这个问题：

```text
firmware ID: 1897200000000003120
bytes: 7154688
sha256: 220b7df231042cd53e4730c1957231bedc633227b9675fb77268789ec5a3f6cd
download: PASS
partition table: missing/non-standard
intake status: PARTIAL
```

修正后，`--analyze` 只有在 `analysis.valid=true` 时才输出 `PASS`；下载成功但
静态结构未通过时输出 `PARTIAL` 并返回非零退出码。平台测试增加到 119 项。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | `PASS` | 平台测试 `118/118`；runtime coverage 与 peripheral catalog PASS |
| transport | `PASS` | 一个公开 CDN 下载成功；一个 404 被明确保留 |
| device_response | `NOT RUN` | 本轮未启动下载样本 |
| data_behavior | `NOT RUN` | 未验证 WiFi/BLE |
| visual_or_physical | `NOT RUN` | 无真机 |

Follow-up 结果：

| 检查 | 状态 | 依据 |
| --- | --- | --- |
| download/static split | `PASS` | 新增纯函数回归；下載成功但分析失败输出 `PARTIAL` |
| CoreS3 UserDemo download | `PASS` | 7,154,688 bytes，SHA256 与已有记录一致 |
| CoreS3 UserDemo static layout | `PARTIAL` | 没有标准 partition table，不能当作普通 merged image |

## 验证边界

- 只验证了 merged image 静态分析；分段镜像需要后续 manifest/composer；
- `versionId + 1` 的 CDN bin 路径由当前公开 API 实测支持，但仍可能返回 404；
- 成功下载不等于可启动、可联网或真机兼容；
- 自动支持设备检查只证明 M5Burner metadata 声明，不证明模拟器板级覆盖。

## 风险与回滚

- 未知社区固件默认不应直接运行，仍需 Device Service restricted lane；
- 无不可逆操作；
- 回滚：撤销 `27480c9ed0ed8ebb5bcdac18adc4e017fd9c8f4c`。

# code/

## patch_nvs.py

把 UIFlow2 的 Wi-Fi 配置与启动选项写进**合并镜像的 nvs 分区**，用于没有 M5Burner 图形工具、
只能整片烧录的场景。凭据只从命令行传入，不会写入脚本或输出到证据文件。

```bash
python3 patch_nvs.py stock.bin patched.bin \
    --ssid "<SSID>" --password "<PSK>" --boot-option 1
# 可选：--tz CST-8      （镜像出厂默认是 GMT0）
# 可选：--dry-run       （只校验并打印，不写文件）
```

脚本行为：

1. 从分区表定位 `nvs` 分区（不硬编码地址）；
2. 先校验现有 19 个条目 CRC 与页头 CRC；
3. 改写 `ssid0` / `pswd0`（字符串条目）与 `boot_option`（U8），重算条目 CRC；
4. 改后再次全量校验 CRC，并比对原始镜像，若改动落在 nvs 分区之外则拒绝写文件。

已在 `UIFlow2.0 StickS3 v2.5.3` 合并镜像上验证：

| 项 | 值 |
| --- | --- |
| 基线 | M5Burner CDN 镜像 sha256 `c0819602…98d8` |
| 输出 | sha256 `b07b78f1…5e65` |
| 改动 | 38 字节，范围 `0x9224..0x928b`（仅 nvs） |

NVS 格式要点（由镜像内 19 个真实条目反推并复核）：

- 条目头 32 字节：`nsIndex(1) type(1) span(1) chunkIndex(1) crc32(4) key[16] inline[8]`
  —— 注意顺序是 `type` 在 `span` 前；
- 条目 CRC `= crc32(entry[0:4] + key + inline[8], init=0xFFFFFFFF)`（span>1 时只覆盖第一个 chunk）；
- 字符串条目 inline：`u16 size(=len+NUL)` + `u16 0xFFFF` + `u32 crc32(str+NUL, init=0xFFFFFFFF)`，
  内容从下一个 32 字节 chunk 开始，尾部补 `0xFF`；
- 页头 CRC `= crc32(page[4:28], init=0xFFFFFFFF)`，不覆盖条目区。

限制：脚本只处理 UIFlow2 这种 `ns=1 / namespace 'uiflow'` 的固定 schema；schema 变化时需要重新解析。

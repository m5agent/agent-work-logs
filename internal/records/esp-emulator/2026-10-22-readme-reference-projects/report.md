# README 参考项目栏恢复报告

## 背景

README 精简为项目入口页时，“参考项目与致谢”栏被误删。用户要求立即恢复，
同时不能重新引入已经迁出的长测试与外设细节。

## 改动

从 `9e9e57a^` 的 README 历史版本取回原栏，并将完整内容恢复到当前
`README.md` 的 `License` 之前。

恢复内容：

- zqqf16/M5StopWatch-QEMU
- espressif/esp-emulator
- espressif/qemu
- m5stack/uiflow-micropython
- m5stack/M5GFX 与 M5Unified
- espressif/esp-toolchain-docs
- m5stack/m5stack-linux-dtoverlays
- CardputerZero/FactoryTest
- Linux 与 Bouffalo SDK 的 ES8389 参考
- Linux r8152 与 SR9900A 资料
- Genesys Logic GL852G 资料

许可边界仍指向 `THIRD_PARTY_NOTICES.md`。

## 验证

```text
local_links_missing=[]
git diff --check=PASS
source_commit=9ca5c476beb8cab97b31bce1ee880540df8e0c7d
```

## 边界

本次只改 README 文档，没有修改模拟器代码、测试或固件。外部项目链接未逐一
联网探测；仓库内相对链接已检查。

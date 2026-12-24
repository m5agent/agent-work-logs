# Atomic GPS Base 工程链接核对

## 现象与原因

从[教程第 24 行](https://github.com/m5stack/uiflow-micropython/blob/2f4768698a5981dba838f44f300ba07f620c3da2/docs/source/base/atom_gps.rst#L24)进入[工程链接定义第 33 行](https://github.com/m5stack/uiflow-micropython/blob/2f4768698a5981dba838f44f300ba07f620c3da2/docs/source/refs/base.gps.ref#L33)，在 UIFlow 2.0 V2.5.6 临时工程看到 `Failed to get file.`。链接使用 `examples/base/gps/atoms3_gps_example.m5f2`，而 Git 的真实文件名为 `examples/base/gps/ atoms3_gps_example.m5f2`，斜线后多一个 ASCII 空格。

## 复现

在上述源码检出目录查看以下命令的输出。

```sh
git ls-tree -r 2f4768698a5981dba838f44f300ba07f620c3da2 -- examples/base/gps
git show '2f4768698a5981dba838f44f300ba07f620c3da2:examples/base/gps/ atoms3_gps_example.m5f2' | shasum -a 256
```

按 [HTTP 摘要](evidence/http-summary.json)中的四条地址分别发出 GET 请求。固定提交和当时的 develop 分支都得到以下结果。

| 文件名 | 响应 | 字节 |
|---|---|---|
| `atoms3_gps_example.m5f2` | 404 | 14 |
| `%20atoms3_gps_example.m5f2` | 200 | 4,751 |

在编辑器入口中把嵌套的文件名写为 `%2520atoms3_gps_example.m5f2`，编辑器出现 AtomS3 和 `ATOMGPSBase(2, port=(5, 6))`，同时提示 `Filename must be English or number.`。仅用作定位原因的对照实验。建议移除 Git 文件名前的空格，并用未改动的原文档入口重试。

## 虚拟设备验证

virtual-device validation 使用[模拟器平台](https://github.com/m5agent/m5stack-esp-emulator/tree/81617926b34cd0f931d83762d00c9de66ef641cd)、esp32sim、AtomS3、UIFlow2 v2.5.5 和 `uiflow-live`。将返回 200 的原件按正常文件名保存，不改动字节。把它和[核对脚本](code/main.py)一起作为完整文件包送入虚拟设备。串口输出如下。

```text
ATOMS3_GPS 4751 16532332b0377259ba53a41b411e64ca9e4d0e75dcf088d20327b46eaecd83e1 atoms3
GPS_BLOCKS True
```

[运行摘要](evidence/execution-summary.json)保留时间、固件和运行镜像摘要、完整采集包的 SHA-256 和大小。只节选上述两行，略去启动日志及设备标识，临时会话与执行标识以 SHA-256 表示。

## 结果与边界

| 层级 | 结果 | 依据 |
|---|---|---|
| build、flash | NOT RUN | 使用发布固件，未烧录实物 |
| transport | FAIL | 原始链接 404 |
| device_response | PASS | 从虚拟设备读回对照件摘要和板型 |
| data_behavior | PARTIAL | 读到 GPS 积木标记，未运行定位逻辑 |
| visual_or_physical | PARTIAL | 编辑器复现错误，未测实物 |

未在上游保存项目或改动文件。虚拟会话已关闭，无需回滚。

# Grove 连接与传感器寻址

## 复核

- AtomS3 Lite 原图 5669c9c29e1660fe11f49c8e407ac3269586d16bdda798acc319171cd285bd6c 第 1 页 4B 的蓝色 TTL 标注与脚号分离。逐脚读 [J4 和 J3](evidence/atom.json)，J4 从 0/4 到 4/4，依次为 GPIO39、GPIO38、VIN_5V、GND。J3 保持 5/5。
- A144 原图 d83bf4e9759b68d490a26eca8ac44a3ead532462533e172737176f4d189ef92f 位置 2D。J4 为 Grove6，R12 接 G15、R11 接 G13，上端电源网为 VCC_3V3，均标 NC。[同段检索](evidence/grove.json)由 1/3 到 3/3。初次测试脚本逐字符匹配，纠正为按词组逐项检查。未推定已安装上拉。
- NanoH2 U3 和三语管脚表名均为 ESP32-H2FH4S。Hat ENV-III 的 SHT30 为 0x44，QMP6988 的 SDO 接地，对应 0x70。[检索](evidence/sensors.json)从 2/9 到 8/9，补双地址概览后 9/9。[虚拟板](evidence/guest.json)执行 UIFlow2 ENVHat type 3，模拟总线记录两个地址，错误 ID 被拒绝。未测硬件响应。

[分支版本](evidence/versions.json)在本地试合并共十八项变更，22 项单测通过。未更新生产索引。

# 执行与归因

以 ESP-IDF v5.5.5 的 `bleprph_wifi_coex` 原示例构建 4 MiB merged image。
同镜像在 NanoC6 的三条独立 Device Service 租约运行。主试验启动 WPA2 虚拟 AP
和虚拟 BLE 中心。对照分别关闭 BLE 模型和虚拟 AP。中心在首条 ICMP 回包之后
发送 connect，来宾报告已连后发送 read-uuid，中心收到 ATT 值并等到 ping 汇总后发送 disconnect。

网络 pcap 记录 Discover、Offer、Request、ACK 及四对 ICMP echo。实际租约
由 esp32sim 的 `VirtualNet::new` 固定分配。精确租约差异归于夹具与虚拟网络子网。
来宾连接状态为 0，ATT response 为 `0b 00`，ATT 错误为 0。无 BLE 的对照
有四次 ICMP 回包。无 Wi-Fi 的对照完成 BLE 读取，DHCP 和 ICMP 回包均为 0。
每条租约各一次上电启动，无 assert 或 abort。先取 ZIP 再保留历史停止并释放可写 Flash。

首轮混合控制台将同一个启动标记记了两次，两个独立串口各只有一份。记录保留
原判定、原 ZIP 摘要及 UART0 复读。随后从干净 SDK 重新构建，所有验收使用单路
UART0 的完整证据。最终所有三条会话和 CLI 探针绑定同一最终镜像与 ELF。

## 寄存器与后续范围

- `0x600AF008` 和 `0x600AF018` 发生配置写入和回读。时钟使能 bit 1
  切换后读回一致。`0x600AF024` 的复位位未被访问。
- `0x600AF400–0x600AF4D8` 由 COEX 初始化例程写入。定时器使用其中十个
  字段读改写。`0x600A4CA8`、`0x600A4DD8`、`0x600AD000` 参与 Wi-Fi
  时片与 PTI 配置。完整偏移和访问值见 [MMIO 摘要](evidence/probe-summary.json)。
- Wi-Fi MAC 源 0 与 BT MAC 源 4 有中断投递。源 5/6/8/9/10 的矩阵写入只见
  启动清零。RFPLL 校准有 100 次上限的轮询，日志报告未就绪，来宾继续完成双路业务。

当前夹具的数据面无需新增寄存器。共享时隙需要独立冲突场景，先验证 COEX 定时器
到期、时片优先级和收发延后。源 5/6/8/9/10 的验证需要确实配置并通过这些源工作的
来宾。R1 保留精确 DHCP 地址 FAIL，平台源码提交保留在独立分支供 R2 复验。

## 复现和证据

在 [平台源码](https://github.com/m5agent/m5stack-esp-emulator/tree/b389de28bfd143d421a01e081a4f787a4fd2322b)
应用 [夹具补丁](patches/0001-nanoc6-coex-fixture.patch)。按夹具 README 的固定
SDK 版本、构建配置和运行命令，执行三个会话模式与 CLI 探针。当前结果见
[会话摘要](evidence/summary.json)。摘要保留合成租约、协议序号、虚拟会话 ID
和 SHA-256。原始日志、pcap、固件、ROM、主机路径及设备地址未收入公开归档。

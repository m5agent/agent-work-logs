# Atom Lite 两种主机与三个外设的引脚说明

## 主机

Arduino CLI 1.6.0，M5Unified 与 M5GFX 0.3.2。板型 m5stack_atom 和 m5stack_atoms3，QEMU 选择 m5atomlite 的 4 MB、pkg5 和 m5atoms3lite 的 8 MB、pkg0。首次常规调度下 Atom Lite 触发中断看门狗。相同程序使用 icount shift=2,align=off,sleep=off 后通过。

按 SDA、SCL 顺序，Atom Lite 外部 26、32，内部 25、21。AtomS3-Lite 外部 2、1，内部 38、39。两者 begin 返回 1。[镜像及串口结果](evidence/atom.json)保留两次未通过的 AtomS3R 型号判断，得到 155，预期 18，未改该产品。

## 外设

对照 [M5Chain 的固定版本](https://github.com/m5stack/M5Chain/tree/43d439deac4a39a773511c219c467939918403e4)，取三语 15 个示例的参数，调用原始 ChainCommon::begin，以虚拟 UART 记录传入值。CoreS3-SE 与 Base M5GO Bottom3 的 PORT.C 为 G17 TX、G18 RX，115200 8N1。修正 ChainBus 教程里的附件链接和主机方向。另按 Unit LCD 图纸 J2 的脚号与颜色区分两种排列。

U025 商品名称含 Mini，文档用 Unit Dual Button。按两路按键信号和 UIFlow 驱动接口，补充双 GPIO 说明与商品名。Chrome 检查新增段落，[九页三语源文及浏览器摘要](evidence/pages.json)均与 Linux 虚拟机独立回读一致。

没有测量实物电平、串口波形或总线上连接的器件。各文档修订可单独撤回。

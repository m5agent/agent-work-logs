# AtomS3R 系列的 J5、J6 和 M12 摄像头资料

## 回放

AtomS3R、CAM、M12、AI Chatbot 的底部连接器按原图和对应 PDF 核对。J5 第 2 脚为 GPIO5，第 3 脚为 GPIO6。仅交换文字后仍为 0/36。按连接器及脚号拆分事实，再用相同的 [36 条问题](evidence/pins.json)逐项执行，J5 为 20/20，J6 为 16/16。

M12 三语表头已统一为 OV3660，扩展板的 FPC1 只能确定信号及供电。第一次只更新待核项仍为 0/3。单列产品页依据及 FPC1 的已知功能后[三项检查](evidence/sensor.json)通过，实装模组与驱动能力继续保留为待核。两份独立修订试合并时发布摘要冲突，合并到同一分支从源重新生成，未手填摘要。分支及十五项本地集成各通过 22 项测试。未更新生产索引或验证实物。

[三语页面对照](evidence/fdcan.json)另核对 CoreMP135。图纸 32529857ea6d6898aa6dc978dd70d01026cd95a9e3b3b9f13155d828cd5ae91d 的 U7B 与 [设备树 AF9](https://github.com/m5stack/CoreMP135_buildroot-external-st/blob/081138b6e812778e9f92a134264202e618c6afa0/board/m5stack/coremp135/linux-dts/stm32mp135f-coremp135.dts#L786) 一致。Chrome 读取表格列，Linux 独立回读并比对四脚。PE10 发送、PE3 接收，第二路保持 PG0、PE0。修改前 6/12，修改后 12/12。未测总线。

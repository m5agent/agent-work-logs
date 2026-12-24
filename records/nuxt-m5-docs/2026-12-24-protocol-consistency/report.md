# 协议预览、标识和 ESPHome 示例的三组差异

## 目标与结论

从产品页点击协议或配置入口，检查预览是否加载、产品标识能否对应、相同示例是否给出一致字段。三语九条路径均取得浏览器证据，三组检查为 **FAIL**。验证限于 Chrome 移动设备模拟与公开文档，类别为 **virtual-device validation**。

## 1. Atom Printer 的预览与完整页

分别从 [中文](https://docs.m5stack.com/zh_CN/atom/Atom_Printer)、[英文](https://docs.m5stack.com/en/atom/Atom_Printer)、[日文](https://docs.m5stack.com/ja/atom/Atom_Printer)产品页打开通信协议。弹窗请求各语言下的 `protocol/K118/UART.md`，首次和点击重试均返回 HTTP 404。弹窗保留加载失败提示。再点弹窗中打开完整页面的图标，同一路径去除 `.md` 后返回 200，三个页面都能看到协议表格。现有证据无法区分发布文件、路由或缓存问题。

[中文完整页](https://docs.m5stack.com/zh_CN/protocol/K118/UART)、[英文完整页](https://docs.m5stack.com/en/protocol/K118/UART)和[日文完整页](https://docs.m5stack.com/ja/protocol/K118/UART)均出现以下差异。

- Setting 和 Print 各自的第 2 条同名，均为 `Set Print Position X mm`。前者说明为位置控制，后者说明却是二维码纠错。浏览器逐字比较两行指令列，结果不同。再将后者与 QRCode 第 1 条对照，结果相同。
- Setting 第 4 条同时提到单字节参数、按毫米数乘 8 和最大走纸距离 956 mm。如果把该距离直接代入同一公式，所得 7648 无法用一个字节表示。需要区分走纸距离与参数范围的适用条件。

建议分别检查预览资源的发布路径和功能表的标注，按原厂文档核对功能名称、行距与走纸距离的关系。未下发指令，未判断打印机的实际行为。

## 2. Stamp Timer Power2 的日文协议字段

打开[日文产品页](https://docs.m5stack.com/ja/stamp/Stamp_Timer_Power2)，点击通信协议。产品页显示 S021，预览中的 SKU 只有 021。信号表内 LED_EN、CHG_EN、BOOST5V_EN、DCDC3V3_EN、LDO3V3_EN 的名称均出现 `PPTICK`，每行末尾还显示一个反引号。

[中文入口](https://docs.m5stack.com/zh_CN/stamp/Stamp_Timer_Power2)和[英文入口](https://docs.m5stack.com/en/stamp/Stamp_Timer_Power2)均显示 S021，对应字段以 `_PP` 结尾。三个预览请求均为 200。建议核实日文 SKU、字段文本及行内代码的配对标记，更新后重查渲染结果。

## 3. Chain DualKey 的左侧 UART 示例

从 [中文](https://docs.m5stack.com/zh_CN/chain/Chain_DualKey)、[英文](https://docs.m5stack.com/en/chain/Chain_DualKey)、[日文](https://docs.m5stack.com/ja/chain/Chain_DualKey)产品页进入 Home Assistant 的 Chain 系列说明，再点击该文末的 DualKey ESPHome 设备入口。以下仅转述同一标识 `chain_uart_left` 在网页中显示的内容，**不能作为接线依据**。

| 语言 | 系列示例 tx_pin / rx_pin | 设备示例 tx_pin / rx_pin |
| --- | --- | --- |
| 中文 | GPIO47 / GPIO48 | GPIO47 / GPIO48 |
| 英文 | GPIO47 / GPIO48 | GPIO48 / GPIO47 |
| 日文 | GPIO47 / GPIO48 | GPIO48 / GPIO47 |

英文和日文的两份示例未统一左侧端口方向。各页对照的右侧示例一致。建议结合板卡版本与主机侧定义核实端口方向，然后统一设备页及引用同一示例的组件页。没有依据这些文档判断哪种接线正确。

## 运行方式与证据

[浏览器观测摘要](evidence/browser-summary.json)按 K118、S021、C147 分组，采集于 2026-12-24T01:34:30Z 至 2026-12-24T01:34:40Z。运行环境为 macOS 26.5.1 arm64、Python 3.13.15、Playwright 1.63.0、Chrome 159.0.8154.113，Pixel 7 移动设备模拟，视口 412 × 839。

准备 Chrome 和独立的 Python 环境后，在记录目录运行以下命令。

```sh
python3 -m pip install -r code/requirements.txt
python3 code/protocol.py new-summary.json
```

每个起始路径均使用新浏览器上下文。脚本只采集必要的响应、可见提示、表格内容标记和 YAML 字段。重放后对比两种协议访问方式、SKU 行及示例配置。若页面结构变更，应先核实入口和定位规则。脚本执行完成仅说明采集完成。

## 分层结果、限制与回滚

| 层级 | 结果 | 依据 |
| --- | --- | --- |
| build | NOT RUN | 直接访问已发布页面 |
| transport | PARTIAL | 九个起始页正常，K118 的六次预览请求均为 404 |
| device_response | FAIL | K118 预览显示加载失败，完整页面可访问 |
| data_behavior | FAIL | 同名功能、SKU、字段格式和 UART 示例存在差异 |
| visual_or_physical | NOT RUN | 未操作实体外设或测量引脚 |

本次未改动文档、发布配置或设备，无需回滚。未验证修复后的表现、打印指令效果或真实电路。上述记录只反映采集时的文档状态。

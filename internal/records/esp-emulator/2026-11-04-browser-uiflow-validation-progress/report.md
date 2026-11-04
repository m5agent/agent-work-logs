# 验证范围与状态

这是进行中目标的内部检查点，采用委派时冻结的已完成集合，不随仍活动的60项矩阵自动更新。源码本地检查点为 `70ebf56ea186cae65666c34ae133cdcf270fb03b`；尚未推送源码分支。各次实际执行以 evidence 内测试脚本、导出、原始 Flash 与运行时 SHA 为准，不能用当前源文件代替旧运行身份。

## 源码构建与启动观察

75层源码构建使用锁定 Emscripten3.1.50、O3、64KiB主栈和pthread栈、栈检查与首次链接符号映射。全部 QEMU 对象重建，保留依赖和完整对应源码哈希。WASM 为 `96ea9f91956aa80926182ed174ea426f3f4c84e96ca58754fa249063fdda5ca1`，12746345字节。0032唤醒轮询修复使用真实通知与重轮询，不改来宾时钟、Flash、MMIO或WDT。构建PASS本身不构成功能PASS。

两款classic使用原有固定探针Flash，各自保持单线程TCG、icount shift5、tb-size128、clockDivisor1、oneInsn关闭：

| 原Flash设备 | 75独立冷启动功能 | 单次点击至ready |
| --- | --- | --- |
| Atom Matrix | 15/15 PASS，输入/原驱动/QOM/RMT/model及普通清场 | 54.775秒 |
| StickC Plus | 26/26 PASS，原显示/按钮及普通清场 | 39.144秒 |

它们不是新的默认工作台Flash，也不能授全部设备性能结论。另一个独立Matrix同页组有53.491秒cold-prime、76.480秒warm，后者更慢；两轮各15项功能及实际五Worker两阶段清场通过。warm明确命中资产与已编译Module内存缓存，保持同URL/timeOrigin，但在两次启动之间公开切换CoreS3再切回Matrix以重建模型。因此不是严格仅点重新运行，也没有建立缓存导致提速的因果结论。未重试抹去变慢结果，另外三组warm仍NOT RUN。

## 已完成的工作台和输入

首轮活动矩阵在StopWatch首帧失败前完成以下八个独立case：

| 设备 | 编辑器 | 普通按钮 |
| --- | --- | --- |
| Atom Matrix | 49 PASS | 10 PASS |
| StickC Plus | 54 PASS | 18 PASS |
| Cardputer-ADV | 54 PASS | 10 PASS，仅G0原BtnA |
| CoreS3 | 54 PASS | 10 PASS |

这些case保留默认UIFlow Flash身份、源传输/执行、输出、会话约束、原始输入和普通清场；不从某个case继承其它设备或旧固定键盘能力。按钮使用固定250ms请求脉冲；实际持续时间保留在各原报告。

StackChan独立体感case35/35通过，Z/X/C与真实鼠标分别触发三区共六次250ms脉冲，原I2C驱动`get_touch`各区3→0，并与真实Si12T控制器掩码48/12/3→0对应。原驱动单独health读取；普通退出及六Worker两阶段关闭完成。它不授PMIC、LCD、舵机、RF或物理触感结论。

Cardputer独立公开IRQ case516/516通过，56个物理键各有键盘和鼠标subject输入，共112项。使用原`MatrixKeyboard.set_callback()`、回调内`get_key()`和公开`is_key_pressed()`按下/释放状态，不调用私有ISR、手工FIFO轮询或替换Pin IRQ。Fn键盘使用现有trusted native alias；鼠标Fn用真实mouse subject并伴随键盘grave，要求原code0与Fn+grave ESC27回调、按下和释放，不能描述为56个纯鼠标组合。该run普通QMP退出且六实际CDP Worker在context关闭前消失；before-iframe两阶段CDP为NOT CAPTURED，不能借其它case补齐。Body与Card允许和主矩阵并行，仅作功能样本。

## StopWatch 首次失败与独立复测

首帧run在41个已完成检查及同guest显示源/stdout通过后，因30秒像素断言超时FAIL。原帧466×466中，170499个圆内像素全部为`0x7800`，46657个圆外像素全部为黑，无其它偏差。实际编译CO5300源使用中心(233,233)、半径233的整数圆mask；圆只占矩形78.5145%，原95%矩形满亮红条件即使全亮也不可能成立。源码默认亮度127预测该RGB565暗红值；量化颜色不能独自反推私有寄存器。

修复仅在观测源显式调用原公开亮度255与rotation0，分别断言SDK逻辑468×468和物理466×466，每个圆内点必须F800、圆外必须0000，不降低95%阈值蒙混。host正控与11负控通过，原失败帧仍被拒绝；独立完整StopWatch编辑器55项PASS，普通QMP退出及六CDP两阶段清场通过。首次失败的普通QMP退出收据NOT CAPTURED，仅实际六CDP关闭已留证；不借后续run补填。

随后默认PM1模式普通按钮case中，A/B四个键鼠输入通过，但PWR250ms未返回BtnPWR事件，guest心跳持续，原失败保留。C的P→PM1路由完整。独立只读guest实际PM1配置49=2a、4a=0、IRQ42=0；此配置默认单击复位且识别上限250ms。实际75未改状态机的host边界对照表明：默认249/250ms会请求复位，251ms不产点击；这不是原guest私有时长的测量。

四个全新诊断VM依次证明：无消费读取配置；不运行M5.update的独占公开Power reader对两个250ms输入仍无事件；真实guest I2C RMW配置49→2d后原BtnPWR键/鼠均wasClicked；精确固件自带公开`M5PM1.disable_single_click_reset()`和`set_button_timing(BUTTON_TIMING_CLICK,500)`也回读2d并产生同样事件。四run均普通QMP退出、各六CDP实际关闭。

最后正式配置模式按钮case19/19 PASS，A/B/PWR键鼠共六脉冲，实际配置、公开API与readback均留证。500ms是显式应用的控制器识别窗口；输入仍250ms。默认Flash、C、WDT和虚拟时钟未改。此结果只能称“配置模式应用PASS”，默认250ms模式FAIL仍保留。默认PWR失败的事后QMP/CDP独立收据当时NOT CAPTURED，后续诊断不补填；未来observer已增加失败后实际stop元数据和before-context CDP收据。

显式PM1 fixture另按固定源码登记StickS3、PaperMono和PaperColor：前两者SCL48/SDA47，PaperColor为SCL2/SDA3，均I2C1/地址0x6e。登记和host检查不能授这三板guest PASS；它们仍等待完整矩阵逐板执行。

## 复现与剩余工作

复现入口及必要环境变量在run.json。使用同源码/锁、精确固件SHA与经过校验的静态导出，并记录Chrome/ANGLE及执行source/hash；重建不能假定字节或耗时自动相同。所有命令必须使用独立输出位置，保留首次FAIL，不覆盖或混拼跨VM证据。

完整60项矩阵仍ACTIVE/PARTIAL。剩余14板工作台与输入、此轮旧fixed20、三组warm、PR、源码推送、部署及线上行为均NOT RUN于此冻结集合。没有物理硬件、RF、电气、光学或物理时序结论。下一次进展追加独立follow-up evidence；本记录不是完整任务收口。回滚/重现以各run原源码与Flash/运行时身份分别执行，禁止用后来的PASS覆盖旧FAIL。

本记录只同步内部归档。证据为有界脱敏派生summary：移除了主机位置、内部端点、会话/进程/Worker标识、原始像素、完整日志和二进制；保留必要SHA、字节数与可执行入口。没有复制未发布实现补丁、固件、ROM或大报告。

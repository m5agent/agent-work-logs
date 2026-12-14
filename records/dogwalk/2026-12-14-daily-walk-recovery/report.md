# DogWalk 首次散步、手表记录与备份恢复

## 目标与结论

[前次复现](https://github.com/m5agent/agent-work-logs/blob/f4706527459a60a363fe70bab7e32e7fbe0098c9/records/dogwalk/2026-12-14-macos-data-roundtrip/report.md)中，删除一个档案使另一只狗的就诊摘要翻倍，手表未选择反应就计入正向进度，应用能写出自身拒绝读取的备份。这次从[上游基线](https://github.com/yuyun2000/dogwalk/tree/1bff1bca3f4e77441b2409fdb9dda0945d0f55b6)修改到[候选提交](https://github.com/m5agent/dogwalk/tree/3e8488391a54e0793ca85906f4319cc337d38bc3)，同时让第一次出门无需填写完整资料。整体 PARTIAL。下表仅对列明的范围给出结果。

## 修复与验证

| 路径 | 状态 | 可复查的观察 |
| --- | --- | --- |
| [首页操作](evidence/home.log) | PASS | 在 Mac 的 375 点宽原生 SwiftUI 窗口发送鼠标事件，空名开始创建一个「我的狗狗」。输入带首尾空格的「汤圆」后先随手记再开始，复用一个档案。完整档案和便便按钮打开对应状态。见[局部渲染](evidence/home.png)。 |
| [手机录制逻辑](evidence/phone.log) | PASS | 恢复计程时跳过暂停期间的缓存定位，用首个有效点重新定位。合成路线保留 4 点，计 11.12 米。注入保存失败后草稿仍在，重新创建会话并重复恢复只留 1 条散步、1 次事件和原备注。两次撤销没有删掉关联散步的事件。 |
| [手表命令和待传文件](evidence/watch.log) | PASS | 两路解码相同目标状态，只触发一次暂停、一次继续。旧散步命令被忽略。用同名目录阻塞原子写入，首次重启仍保留草稿，移开后只生成一个包，重复处理不再入队。损坏草稿原字节单独留存。 |
| [社会化与足迹](evidence/social.log) | PASS | 原先缺失反应按平静处理。现三次都待确认、零正向，同一秒三次打点只改中间一项。写入失败回退，恢复后无重复。相机初始请求次数为 0，点击附近为 1，过期定位不抢视角。 |
| [档案归属](evidence/roundtrip.log) | PASS | 删除 A 保留历史标识。筛选只按所选档案 ID，不再把无归属记录猜给唯一一只狗。B 近 14 天散步、排便均保持 1 次。 |
| [离线备份](evidence/roundtrip.log) | PASS | 原有单包写出与 100 MiB 读取门槛不匹配。兼容入口的 98.67 和 101.34 MiB 均能读回。104 MiB 合成媒体生成两卷，共 138.67 MiB。每组同犬同时间的两条散步与事件均在，二次导入新增 0，照片逐字节相同。单条 97 MiB 照片超过编码后上限，明确拒绝且无图方案可用。 |
| [分卷内存观察](evidence/memory.log) | REVIEW | 单独启动进程，只运行上述 104 MiB 媒体样本的写出、恢复、重复导入和比对。Mac 进程峰值占用 716,489,760 字节，约 683 MiB。该数字不代表 iPhone 进程内存或上限。 |
| [目录输出与 MCP](evidence/roundtrip.log) | PASS | 用户明确选择的完整备份保留合成心率与训练标识。自动 Agent 目录和 MCP 详情不含这两项。11 个工具，统计返回 2 次、20 分钟、1 公里、2 次排便。服务重启后详情和 3 个未确认项可读。 |
| [分享卡](evidence/card.log) | PASS | 1080 × 1440 像素。默认状态修改备注不改变画面，启用备注或地点后画面改变，关闭后逐像素恢复。 |
| [核心测试](evidence/swift.log)与[伴随工具](evidence/python.log) | PASS | Swift 35 项、Python 7 项。覆盖旧反应解码、两条消息通道、资料筛选、体积边界和 Agent 隐私。 |

## 执行环境与替代范围

**hardware validation** 在 Apple Silicon Mac、macOS 26.5.1、Swift 6.3.3、Python 3.13.15 上于 2026-12-14T18:00:58+08:00 至 2026-12-14T18:02:32+08:00 执行。只使用合成记录、隔离偏好选项与临时目录。Mac 文件系统和 Python 标准输入输出链路为实际运行。复现程序从候选提交按名称提取对应方法，链接原共享包。手机侧以内存事务和等价闭包替代 SwiftData 与查询宏，事件、备份和导入保留原业务代码。手表采用本机记录分支，替代 HealthKit、WatchConnectivity、定位回调和触觉。首页在 macOS 以 AppKit 驱动原 SwiftUI 卡片和按钮，弹窗只检查状态。分享卡用 AppKit 图像和测试配色。上述替代结果不能证明移动系统服务或配对行为。

**virtual-device validation** 使用 [Xcode 26.6 模拟器作业](https://github.com/m5agent/dogwalk/actions/runs/49260771484)。应用目录和候选提交相同，额外的脚本只在验证分支的 [工作流](https://github.com/m5agent/dogwalk/tree/69d137f823d7d501b2b8ca0cd6f429a57f306ee5/.github) 中。Debug 版本构建手机、手表和小组件。iOS 26.5 [首次启动](evidence/iphone-first.png)显示名字选填、开始遛狗与随手记。watchOS 26.5 [手表演示](evidence/watch-demo.png)显示 18:42、1.38 公里、尿尿 2 和便便 1，数据来自内置测试夹具，不代表运动测量。

首次尝试由模拟器外部发起三个 URL，停在[系统打开确认框](evidence/system-dialog.png)。[资料库计数](evidence/url-attempt.json)全为零。虽然该作业结束状态为成功，这一步没有执行记录动作，不作为恢复成功的依据。

### 追加复测 · 2026-12-14

为排除外部 URL 确认框对恢复测试的干扰，另用独立工作流向临时构建的原有 URL 处理方法[提供三次输入](https://github.com/m5agent/dogwalk/blob/ec1c3a9c5d2d7ca95e145a12b1b627ee58d894aa/.github/feed-inputs.py)。该输入脚本未进入产品分支。[先启动模拟器的作业](https://github.com/m5agent/dogwalk/actions/runs/49263059532)在构建时取消。[先构建再启动的作业](https://github.com/m5agent/dogwalk/actions/runs/49265484129)编译成功，安装步骤从 10:45:50 到 10:56:03 UTC，超过工作流为该步设置的 10 分钟，首次启动和恢复步骤均跳过。详见[工作流步骤摘要](evidence/ios-retry-summary.json)。此处的超时不证明应用发生故障。

**NOT RUN** iOS 实际 SwiftData 故障恢复尚未取得可用计数。建议在空白资料库点击「开始遛狗」，各记录一次尿尿和便便，完全终止应用后连续打开两次。预期两次均为一个档案、一次散步、两次关联事件。另在签名测试环境中核对手表离线回传。

[合并请求 #4](https://github.com/yuyun2000/dogwalk/pull/4) 对应同一修复提交。后续由维护者核对[健康数据的存储边界](https://github.com/yuyun2000/dogwalk/issues/1)、[手表离线重连](https://github.com/yuyun2000/dogwalk/issues/2)以及[低内存设备的分卷恢复](https://github.com/yuyun2000/dogwalk/issues/3)。

## 复现

使用 Apple Silicon Mac 和上述工具链，将本记录的 [code](code/) 目录放在新的工作目录中。依次执行以下命令，保留输出目录用于核对。

```sh
git clone https://github.com/m5agent/dogwalk.git dogwalk
git -C dogwalk checkout --detach 3e8488391a54e0793ca85906f4319cc337d38bc3
bash code/run.sh dogwalk observations
```

[运行清单](run.json)列出每份证据的 SHA-256。补充分卷测量于 2026-12-14 18:07（UTC+8）复跑，普通场景日志逐字节一致。随机生成的样本标识、时间、测试并发顺序和像素渲染环境会改变输出文件的哈希。复核以各场景内的计数、内容断言与同次生成的文件比对为准。

## 兼容、限制与回滚

建议同时升级两端。表端发送未确认事件时省略可选反应字段，避免旧端拒绝整包。新端将其识别为待确认。旧档已存的「平静」没有标记能区分自动值和主人选择，保留原值并允许逐条更正。每卷上限 128 MiB，按编号逐卷导入。无图备份仍含可识别位置，需保管好未加密的文件。

**REVIEW** 手表和补录写入的散步实体可以携带健康信息。自动目录脱敏没有改变 SwiftData 资料库的同步范围。需要维护者使用签名开发环境核对本机存储承诺，未观测到真实云端传输。**NOT RUN** 包括真实配对断连、二次授权、跨设备同步、户外精度和低内存设备大文件恢复。

回滚前先保留当前资料库和完整分卷，在隔离副本验证。代码回退到基线即可取消本次改动。旧版本不认识新增的待确认枚举，不能承诺旧版能读回所有新备份。请勿直接降级覆盖唯一数据副本。

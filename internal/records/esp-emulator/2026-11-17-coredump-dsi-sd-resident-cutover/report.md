# 常驻服务切换与持久状态回读

## 背景与目标

操作者确认将模拟器工作台、审核设备 worker 和固件审核服务全部切换到已准备的版本。验收覆盖进程就绪、接单能力、发布物一致性以及切换前后的历史状态。

## 切换与回读

- 模拟器工作台和审核设备 worker 使用 `esp-emulator@2db3851c0b7a4980210034d05130224a2ecf6455`，固件审核服务使用 `auto-firmware-review@ad2bd6bd8f323e85bcbb3b30faa37623c57e5cec`。
- 两套 Device Service 达到 ready、可接单且活跃租约为 0，各返回 33 个可创建机型。两套服务的文档和 API 响应均与发布物一致。
- 审核服务达到 ready，回读时队列空闲，页面静态资产与目标源码匹配。已有 97 条任务完整保留，审核历史表哈希一致。既有提交配置与切换前一致，这次切换产生 0 次 Burner 提交。
- 工作台回读 52 条会话记录，以及 98 条事件、14 条幂等记录、7 条预览、7 条 revision pin 和 7 条运行记录。审核设备 worker 的会话清单回读计数为 100，持久化清单计数为 116。两个计数来自各自的回读范围。
- 审核设备 worker 切换前有 264 条事件，其中 258 条原事件在切换后逐条一致，6 条已满 24 小时的事件按既有保留策略到期。已核对事件下界与到期范围，切换前备份保留这 6 条事件。工作台无到期事件。
- OpenAPI 版本 `1.70.0`。OpenAPI 发布物 SHA-256 为 `dd5e1fdf282b8940b7696733fe50e995bcfb02413ce41a0506c0f9b75318a409`。浏览器清单 SHA-256 为 `14c311ad20bc2b095c75b9145749192f0817b722403f8032097ff3c30011fad9`。与原常驻版本相比，浏览器导出的 2,178 个资源逐字节一致。本次部署目标为本机常驻服务。

验证所用操作为读取服务健康和 worker 接单状态，核对会话与审核数据库的切换前后清单，比较服务响应与发布物的文档、API 和静态资产。两份脱敏摘要的字节数和 SHA-256 记录在 [结构化记录](run.json)；原始持久化数据和本机配置保存在切换备份中。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| 发布前自动化检查 | PASS | 平台套件报告 2,355 项用例，其中 10 项跳过。审核服务套件报告 173 项。 |
| transport | PASS | 三套服务的预期 HTTP 响应均完成回读。 |
| device_response | PASS | 两套 Device Service 可接单，各列出 33 个可创建机型。审核服务队列空闲，页面静态资产匹配。 |
| data_behavior | PASS | 状态清单和审核历史表回读一致，记录 6 条按既有 24 小时策略到期的事件及备份保留情况。 |
| delivery | PASS | 三套常驻服务均运行目标版本，两套 Device Service 的文档和 API 均匹配发布物。 |
| 实机和浏览器来宾交互 | NOT RUN | 本次验收读取部署和持久状态。原版 dry-run 使用本机审核队列和原生模拟器。 |

## 原版 BIN 常驻 dry-run

从原任务的保存快照读取并比对原始 BIN 哈希及大小，经审核队列在指定板型运行。逐次核对请求标志和审查终态。各次均为 NOT SUBMITTED。

- Cardputer ADV MP3 Player v1.0.0 是 SIM_VERIFIED。压缩包内核对了 SD 夹具哈希、启动串口和两段原版应用分区字节，按 Enter 后画面改变，从无音频到 1,519,104 字节 48 kHz 单声道 PCM，其中 7 个取样窗口符合夹具的 524 Hz 频率。常驻环境使用原有默认诊断设置。[原版复审摘要](evidence/mp3-resident-dry-run-summary.json)
- Core2 2048 Game 1.0 是 SIM_VERIFIED。应用 BIN 在应用地址处逐字节一致，上下左右各两次，逐帧通过合并、移动和新块生成校验。[原版复审摘要](evidence/2048-resident-dry-run-summary.json)
- EMBER 2.1 首轮静态检查与启动界面通过，收集到按钮后的画面变化。就绪后的约 5.5 秒观察窗口内记录到 CPU0 Unhandled debug exception，报告归类为 SIM_PARTIAL / E_SIM_APP_CRASH。ELF 缺失，根因尚无证据。保留首轮串口和完整证据包的 SHA-256。[首轮摘要](evidence/ember-first-resident-dry-run-summary.json)

- EMBER 2.1 单独复跑达到 60.317 秒采样要求，最终串口和后端收据均记录 CPU1 Interrupt wdt timeout，随后出现软件复位，终态仍是 SIM_PARTIAL / E_SIM_APP_CRASH。原版应用字节一致。第二次异常信号与首轮不同，现有证据不足以区分固件与运行时。两次证据独立保留。[单独复跑摘要](evidence/ember-second-resident-dry-run-summary.json)

- 隔离对照固定审核器、原应用 BIN、组合 Flash 哈希、SD 夹具和 Enter 操作。上一个原生版本在 60.010 秒观察内通过，本次新版本在 60.012 秒观察内也通过，均记录一次上电、无复位或崩溃。常驻两轮异常在这组隔离对照中未复现，暂不能归因于版本或固件。保留常驻审核的人工复核结论。[旧版对照](evidence/ember-prior-release-isolated-summary.json) [新版对照](evidence/ember-current-release-isolated-summary.json)
- 审核页只读回读三份报告，静态、虚拟烧录和启动检查均显示通过。EMBER 详情显示来宾异常、CPU1 看门狗和根因待确认。[网页回读](evidence/review-ui-readback-summary.json)

## 回滚

先冻结新接单并等待租约归零，再用切换前备份恢复各服务的启动配置和版本指向。重启后重新核对服务就绪、worker 接单、API 版本及历史记录。若只回退软件版本，保留当前持久化数据。若需要恢复到切换时快照，先备份当前数据和切换后新增任务，确认可完整迁移后再恢复。

# 固件审查原生通道独立复验与合并

## 修正与交付

评审从 !7 的 `0589b7b8029233bdd1d2202fbc877db580c3aee2` 开始。合入前确认基线
`ee2d788c153980f93b43f407b4a6a17bad425cd4` 已在评审分支历史中。
最终评审头为 `18a235ca8fd8e1099d2cda9cd986ce238a2c2143`，GitLab 合并提交为 `c29c109dec20bc85a1f50f23e9b2bdeb6df10d61`。
远端主线合并树与评审树逐字节一致。

- `service/app.py:656` 要求显式原生 Unit、Tab5 扬声器、SD、配网、固定热点和 Dial 旋钮断言具备通过的同会话证据。首次测试复现 PARTIAL 或缺失断言通过了通用判定。修复后这些显式请求进入人工复核。
- `service/app.py:3165` 识别不带 profile 的显式 `network.review_sta`。`service/app.py:5350` 把已知的显式准入拒绝归为人工复核并保留 Device Service 错误。真实 HTTP 409 的首轮结果为 `E_INTERNAL`，复跑为 `E_SIM_COVERAGE`，创建请求只发一次。
- `service/app.py:3219` 对新建会话强制 `esp32sim`。删除已无调用者的旧 STA 选择器，更新审核 Skill 和独立 smoke 请求的运行时。Burner 提交模块和账本文件无变更。实际测试禁用提交并令 Burner 客户端调用立即失败。

## 独立运行

Device Service 固定为 `70b8f57492b1af437870ecf6470ad1a07c2c43a3`，esp32sim 固定为 `67156ebf7c54f71d004cda109c0f76cfa68565bd`。
使用锁定 service overlay 和 ROM 重新构建。构建器为 Rust 1.100.1，服务和 Reviewer 使用 Python 3.13.15，PaperColor BLE 对端使用 Bumble 0.0.226。
运行时二进制、ROM、规范化 Flash、串口、取帧及证据 ZIP 摘要见 [脱敏会话证据](evidence/independent-replay.summary.json)。

| 层级 | 结果 | 观察 |
| --- | --- | --- |
| 契约与源码 | PASS | `python3 -W ignore::ResourceWarning -m unittest discover -s tests -v` 703 项，`ruff check --select F` 和 `git diff --check` 通过。GitLab 未配置本 MR 的流水线。 |
| 新会话与清理 | PASS | 9 条迁移通道实际创建、运行、取证和停止。9 个退役或不支持的用例在人工复核前创建请求为零。全轮共 19 个创建请求，运行时均为 esp32sim，末态活动租约与 Burner 调用均为零。 |
| StickS3 原版配网 | PASS | 同会话门户 GET、表单提交、STA 回连、两次 DHCP 租约以及两条门户流均已复验。 |
| Tab5 原版 I²S1 | PASS | 通过屏幕区域确认点击，前窗双声道 RMS 为 0/0，后窗为 3609.435/4583.315。首轮正向复跑也通过，后窗值为 4150.161/5061.509。 |
| CoreS3 Joystick | PARTIAL | 来宾串口 `I2C_JOYSTICK 37 201 1`，控制器计数不可读。Reviewer 结果为 `manual_review / E_SIM_UNIT_EVIDENCE`。 |
| 网络专用通道 | PARTIAL | StopWatch 原生配网、Cardputer ADV 固定热点、NanoC6 restricted SoftAP、CoreS3 review-sta 和 PaperColor 联合配置均完成会话生命周期。Cardputer ADV 显示示例的固定热点检查停在 DHCP，Reviewer 保留人工复核。NanoC6 BLE 虚拟 central connect 输入获回执。 |
| SD 与 Dial 旋钮 | PARTIAL | Cardputer ADV 读计数证据返回格式不满足 Reviewer 的代次字段校验，写断言缺少当前审核路径准入。Dial 请求的控制器基线未确认。Reviewer 均保持人工复核。 |

## 复现

1. 在固定 Device Service 源码上运行
   `python3 scripts/bootstrap-esp32sim-runtime.py --source "$RUNTIME_CHECKOUT" --rom-dir "$ROM_DIR" --tab5-c6-build "$TAB5_C6_BUILD" --with-classic --with-c6 --with-c61`。
2. 用独立状态目录启动 Device Service 与 Reviewer，关闭云出站、提交及 DSH。将与摘要 SHA 匹配的源固件存为本地快照。对显式网络用例先在源快照中保存对应的网络配置，再调用 `POST /api/reviews/{job_id}/snapshots`。新 job 使用独立幂等键和 `submit=false`。
3. 按摘要校验创建次数、运行时、profile、停止状态及证据 ZIP。SD 样本附 16 MiB 空白 FAT，Dial 样本请求一次顺时针格点。显式 review-sta 负控提供不支持的 security 枚举，等待单次 HTTP 409。
4. 首轮 StopWatch 样本经兼容 retry 入口运行成离线对照。随后由保存的 profile 触发同会话配网配置。摘要区分两次请求。首轮显式网络拒绝的 `E_INTERNAL` 同样保留。

## 未执行与后续

物理硬件、生产部署、Burner 发布、受管 Linux 的原版 StopWatch/NVS 完整执行为 NOT RUN。PaperColor 应用 HTTP/BLE 联合事务和 NanoC6 GATT 为 NOT RUN。需要提升显式覆盖时，优先核对原生 SD 读代次字段、写入准入、Dial 控制器回执与 Joystick 控制器计数；在对应应用与控制器的同一会话中验证。

脱敏摘要省去端点、主机路径、账号、认证字段和原始会话标识。原始会话只保留 SHA-256，原固件与数据面校验以摘要中的独立哈希绑定。

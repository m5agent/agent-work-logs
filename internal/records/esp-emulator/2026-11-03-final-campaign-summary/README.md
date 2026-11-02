# 最终收尾：视觉主机与 Unit 接入战役

- 日期：`2026-11-03`
- 目标仓库：`m5agent/m5stack-esp-emulator`
- 层：内部
- PR：#147（最终 reconciliation：35 层 canonical 链）、#148（最终汇总文档）（均已合入）
- 结果等级：virtual-device PASS（限定路径）；hardware NOT RUN

## 战役结论（main `36e5e11a`）

### 视觉主机（用户 13 款仅视觉主机目标）

- **9 个独立 host 接入**：AtomS3U、Atom VoiceS3R、AtomS3R-CAM（含 SCCB 根因修复+5 档几何/多帧流）、AtomS3R-M12（OV3660）、AtomU（官方 release SHA 固定固件源）、Atom Echo（NS4168 I2S1 + SPM1423 PDM I2S0）、Basic v2.7（IP5306）、M5Stick（SH1107+MPU9250+FactoryTest 提取修正）、M5StickT2（FLIR Lepton 3.0 VoSPI）。
- **5 项边界决策**：AtomS3R-Ext boundary-only；AtomS3R AI Chatbot / CAM AI Chatbot / M12 Volcengine Kit composition-only；StickV（K210）boundary-only。
- 设备 24 → **33 台**。

### Unit（用户 150 款目标）

- **catalog 160 款**（159 产品 + servo8-hat）：**129 implemented** + 31 planned；c 类 25 款明确不可接入（camera/Linux/PoE/passive）→ **184/184 产品覆盖**。
- 10 个研究批（batch1–10）+ 逐批实现/证据；修复 **10+ 个真实模型 bug**（BH1750 掩码、MCP4725 fast-mode、AMeter EEPROM 跨距、写偏移、LCD read-after-command、BMI270 状态/温度、UART responder arming、ASR650x RX 路由等）。
- 31 planned 分三类：DEFER/BLOCKED 7、无 guest 证据 7、planned-only driver-gap 17（均有 blocker 与关闭条件）。

### 工程基础设施

- canonical QEMU 补丁链：**35 层完整可顺序复现序列**（34 native/board + 35 Unit 层 0120–0154）；每层重导出验证 35/35 apply、树一致。
- 固件来源 policy：官方 GitHub release 固定 SHA + M5Burner 来源双通道。
- 证据体系：real Device Service sessions（独立端口/state/token，先 ZIP 后 purge=0）、virtual-device ≠ hardware 边界、PORT.B/C harness 替换记录。
- 测试：1885 OK（skipped=10）；四 check 全绿；docs 契约/链/ledger/snapshot 同步。

## 证据

- `docs/evidence/2026-11-03-visual-campaign-summary/README.md`
- `patches/qemu-m5stack-peripherals/README.md`（canonical 35 层）
- 全量测试 1885 OK；四 check 全绿；PR #147/#148 CI 全绿后合入。

## 未完成/边界

- 31 planned（DEFER/BLOCKED/driver-gap）无 guest 证据或以 blocked 记录，从不为 PASS。
- 所有物理语义（RF/光学/电气/声学/机械/市售）NOT RUN；hardware 未验证。
- 25 款 c 类（camera/Linux/PoE/passive）明确不可接入，只写边界。

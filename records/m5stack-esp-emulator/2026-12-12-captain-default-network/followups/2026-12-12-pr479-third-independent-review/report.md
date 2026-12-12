# PR #479 第三轮独立复核

候选为 `c26ddef7f44a2700e6e47806d8c54107ab9c08bf`。对照为 `4ef5b7658faa5330e3f2cb352601d229747fb82d`。结果为 **修复后合并**。以下来宾执行均为 **virtual-device validation**。物理硬件 `NOT RUN`。评审范围见 [PR #479](https://github.com/m5agent/m5stack-esp-emulator/pull/479)。

## 发现

1. **P2 会话到期后，待恢复记录仍可能阻止所有启动。** `platform/web/public.js:1873`、`platform/web/public-session-controller.js:449`。原服务地址会覆盖新配置，恢复错误会一直保留待恢复记录。用正常续租操作将候选租约设为 30 秒。原生租约到期后服务报告 stopped 和 lease_active=false。清理历史后绑定仍指向一个返回 404 的会话，刷新后的工作台继续阻止启动。原服务停机后，旧地址覆盖新地址，显式浏览器和换服务仍被拦截。建议给已释放绑定返回可验证的终态，并提供基于租约上限或人工确认的恢复出口。创建请求的到期时间不足以证明租约已释放。
2. **P2 带 opener 的同源新标签页会停止原标签页的正常会话。** `platform/web/public-run-recovery.js:19`、`platform/web/public.js:2326`、`platform/web/public.js:2935`。独立标签页打开时原租约仍在。带 opener 的标签页继承待恢复记录，打开时触发清理，原活动租约从 1 变为 0。建议使用跨标签页的活动所有权锁，只有拥有者消失且回收方已接管时才自动清理。
3. **P2 新恢复接口验证绑定所有者，后续读写仍沿用服务级控制权限。** `platform/tools/serve.py:737`、`:1294`、`:1361`。不同的已接受控制凭据得不到原始绑定收据，但普通生命周期仍能读取并停止原会话。这是既有服务级权限模型，候选未满足此次要求的会话级隔离。建议对工作台会话持久化所有者并在枚举、读取和停止时验证，或者提供原子、所有者限定的恢复停止流程，同时约束普通客户端的会话访问。
4. **P3 OpenAPI 创建请求的说明仍缺工作台键。** `docs/device-service.openapi.yaml:5855`。创建字段仅说明普通键和 Reviewer 键，工作台键的持久化范围和到期行为不同。恢复响应的 410 说明也需限定为 Reviewer。建议同步两个协议的创建和恢复响应描述，并补上契约检查。

## 独立对照

| 探针 | 对照 | 候选 |
| --- | --- | --- |
| 原生创建回执被延迟后刷新 | 刷新后启动实际 WASM，原生租约和 WASM Worker 各 1 个同时存在 | 常规刷新和禁用会话存储均保留「重试停止」。自动与显式浏览器均被禁止。服务恢复并提供原控制凭据后，原租约释放，活动会话为 0。 |
| 16 MiB 以 100 KiB/s 发送 | 120.055 秒超时，只确认 8 MiB | 164.406 秒完成上传，165.514 秒完成导入 |
| 创建前设备目录返回 HTML 502 | 两次启动均仍选原生，报无效 JSON | 第一次提示回退，第二次直接进入 WASM，两次均有来宾帧且无原生租约 |

候选停滞约 60 秒退出，下一次从 4 MiB 恢复。同名同大小固件内容改变时从 0 开始，新镜像以不同 SHA-256 导入。

使用两版各自的工作台导出和 Device Service，采用同一固定固件。创建超时场景在后端成功分配后暂扣回执，刷新后用实际工作台动作验证。网关场景仅向创建前设备目录响应注入 HTML 502。上传场景按分块字节数设置确认间隔，使用真实上传、校验和导入。摘要包含固件、原生运行时、浏览器运行时、帧和证据 ZIP 的哈希。

匿名恢复请求返回 401。无效键、过远时间、重复 JSON 字段和非对象请求均返回 400。OpenAPI 指纹变为 `eb223b0008059d9a508122df968b96083e83c760ca644d2003333c0bf231e174`，源于现有恢复操作增加工作台请求形状及设备目录增加协议能力字段。操作清单同步了该指纹和测试夹具说明。

## 回归与集成

Chain Captain 自动模式创建原生 esp32sim 会话。控制器报告 Wi-Fi 链路建立、1 个 DHCP ACK、2 个 DNS 应答和 1 个 NTP 应答。来宾屏幕在开始后约 12.76 秒显示 `Wi-Fi Connected` 和 `Service Online`，之前的采样仍显示 `Service Offline`。同会话串口含启动标记，停止前导出证据 ZIP。

SIGSTOP 和 SIGKILL 分别在 7.55 和 3.19 秒出浏览器来宾帧。点停止后，两次 Worker 都归零。显式浏览器模式正常出帧，原生会话数为零。限制每个设备一个租约时，第二个 Auto 请求明确报告租约上限，未启动 WASM。

`git merge-tree` 对 [PR #478](https://github.com/m5agent/m5stack-esp-emulator/pull/478) 的 `6673beba5fdd83d7a53880c90b8387a2589e3896` 报告两处内容冲突。`platform/web/public.js` 中 `loadServiceUnits` 的异常处理需要同时保留服务失联失效和 Unit 面板错误提示。`docs/project-snapshot.md` 中 Markdown 页数和行数需要合并后重新生成。

Python 3.13.15 定向套件运行 231 项（1 跳过），API 清单专项另通过 1 项。完整 Python 套件运行 2,703 项（11 跳过）并通过。Node 22.23.5 受影响契约通过。全套契约首次用 Chromium headless shell 执行时，Unit audio 的波形断言失败。改用仓库默认 Chrome 后整套通过。项目快照、覆盖率、外设目录、运行时档案和 PR 范围通过。GitHub 的 `platform-contracts` 与 `network-namespace-policy` 均成功。

- [结构化运行记录](run.json)
- [脱敏证据摘要](evidence/summary.json)

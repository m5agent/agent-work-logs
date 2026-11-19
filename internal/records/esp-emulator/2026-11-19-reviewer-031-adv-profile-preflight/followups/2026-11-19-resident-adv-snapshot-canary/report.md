# 常驻 ADV 发音准入与同卷复审

此前准入尝试止于磁盘门槛，已回退原配置并记录为 `NOT RUN`。本次独立复验实际回收 8,293 项已核验的可重建生成物，重新核对保护集 535 份产物的摘要。同卷物理可用空间实测增加 777,281,536 字节，达到本次开跑门槛。记录保留删除范围与保护核验的原始摘要。

复验沿用常驻第一代 Linux Worker 和结果卷。Reviewer 0.31.0 的主入口和受管入口就绪，后者开放既有 Core2 及规范 ADV 档案。两个 Device Service 均按 1.99.3 的契约读回。原版固件、SD 种子和此前验证的固定出口策略均与封存资产一致。

一次原版保存快照获得 202 并完成 `SIM_VERIFIED`。常驻 Linux 保留已有 Core2 和新增 ADV 停止会话，旧 133 条审核及 2,858 个证据文件保持相同。工作 Flash 已释放，现有证据继续可读，活动租约与待对账创建归零。独立认证观察与留存归档重读确认结果，细节见[公开功能记录](../../../../../../records/esp-emulator/2026-11-18-linux-durable-reviewer-pilot/followups/2026-11-19-reviewer-linux-snapshot-routing/followups/2026-11-19-installed-linux-worker-component/followups/2026-11-19-independent-saved-snapshot-clone/followups/2026-11-19-resident-adv-snapshot-canary/report.md)。

不覆盖前序回退证据。若需暂停新增 ADV 审核，可以撤下该档案的新增准入并保留既有绑定和证据。物理设备和浏览器未执行，Burner 未提交。详细目录、原始配置、地址和唯一标识留在私有事务。

## 只读验收后的宿主容量复核

后续另定向回收 1,317 项可重建 SDK 中间文件。实际可用空间从 4,559,028,224 增至 4,670,681,088 字节，增加 111,652,864 字节，保护文件摘要一致。高于 4.20 GiB 发起门槛。此轮额外 4.35 GiB 缓冲目标仍差 95,847 字节，单独记为 `PARTIAL`。本步骤仅涉及宿主存储。

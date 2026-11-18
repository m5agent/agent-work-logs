# Device Service 1.98.0 外层网关恢复常驻回读

两套 Device Service 角色都切换到源码 `dffe87fd60ef34b0c65ddaf7e46ab73fa224d16d`，OpenAPI SHA-256 `bc8340308b18bbe9aaa39990dec65d37c9cd8e9467d5ce4186debd7983a41de9`。工作台及审核用设备服务分别保留 55 条和 92 条历史，前后一致，接口、Tab5 #188 更新后的权威文档等均与固定文件字节一致。两套角色均可接受租约，验收时活跃会话和租约为零。

Reviewer 继续运行 `a295e0173a0e3157c120de8ba6fcec128aa665c1` 的 0.26.0，应用模块未变更，122 条任务历史保持一致。worker 就绪并绑定已验收的设备角色。协调切换后再次独立读取验证通过。未提交 Burner。

本记录覆盖常驻回读，外层进程中断的实际原版固件验证在独立 Linux ARM64 虚拟机完成。[有界回执](evidence/resident-outer-loss-recovery.summary.json)

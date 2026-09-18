# 官方文档依据

来源：OpenAI 官方文档（Codex 安全与审批页面，Network access 一节）。

要点摘录：

- 本地运行时默认**网络访问关闭**：桌面 App、CLI 与 IDE 扩展的 OS 级沙箱默认不联网，
  且写入权限限于当前工作区。
- `workspace-write` 沙箱模式**保持网络关闭，除非在配置中开启**。
- 开启方式（配置表）：
  ```toml
  [sandbox_workspace_write]
  network_access = true
  ```
- 单次会话可用命令行覆盖：
  ```text
  codex -c 'sandbox_workspace_write.network_access=true' ...
  ```
- 开启网络被标注为风险提升项；如需限制目标，可另行启用网络代理特性做域名策略，
  该特性本身不会授予网络访问。
- 交互式预设会就"需要网络访问的命令"请求审批；受控沙箱路径下网络默认不可用。

据此，桥接服务的表现是默认行为，不是故障。

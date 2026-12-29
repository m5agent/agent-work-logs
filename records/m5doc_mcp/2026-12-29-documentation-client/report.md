# 文档 MCP 客户端注册与只读检索

## 客户端

按[官方接入说明](https://github.com/yuyun2000/m5doc_mcp#connect-a-client)在独立空目录设置 CODEX_HOME。用 codex mcp add 注册 m5stack-docs，指定公开文档服务的 Streamable HTTP 地址。再用 codex mcp get m5stack-docs --json 检查启用状态和传输类型，没有改动日常客户端配置。

## 复测

Linux 虚拟机直接调用公开文档服务，按 initialize、tools/list 和 tools/call 顺序验证。只调用 knowledge_search。检查返回的 CoreS3、PORT、G1 和 G2 字符串，另对照产品页 PORT.A 表。详见[参数和返回摘要](evidence/check.json)。未调用问答或提交反馈。客户端配置读回和协议访问分别执行，未发起 AI 会话。

三语说明在 Chrome 中分别打开，逐项检查工具名、示例和返回标记。Linux 虚拟机重新获取源文件比对[页面摘要](evidence/pages.json)。文档修订可单独撤回。[服务源码修订](https://github.com/yuyun2000/m5doc_mcp/pull/5)已合并，未执行部署，线上查询不能用于证明该修订已生效。

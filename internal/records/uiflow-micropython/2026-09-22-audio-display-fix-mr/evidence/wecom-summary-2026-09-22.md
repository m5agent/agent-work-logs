# 企业微信推送记录（2026-09-22）

- 目标会话：群聊「M5 AI推进小组」（从本次 `sessions list` 中按名称唯一匹配）
- 形式：Markdown 单条消息（3255 UTF-8 字节，未超 20480 上限）
- 命令：`wecom-cli message aibot send --json '<本次会话列表中的 chat_id + markdown>'`
- 结果：命令退出码 0、stderr 为空、返回结构化 JSON；本次会话列表的 `last_msg_time` 未变化
  （该字段看起来只反映入站消息），因此**投递效果以群内实际显示为准**，已请用户确认。

## 消息内容纲要（正文未含任何内部标识）

1. 9/21 实机审计：StopWatch 全量文档接口（m5ui 28 控件 / M5.Lcd 38 方法 / Power / RTC / WDT /
   Speaker / Mic / audio / Imu / 按键）+ StickS3 21 项（15 PASS / 2 PARTIAL / 1 FAIL / 3 未验证）；
   uiflow-code-test 技能优化并发布到内部 Skill Hub。
2. 9/22 修复：#6 音量语义、#7 字体参数校验、#8 lv_utils 冻结解耦、#9 文档 9 处代码块与类名/参数、
   #10 ADF 音频根因（esp_codec_dev 在 I2S 重配失败时写地址 0）与修复；StickS3/StopWatch 新固件
   烧录复验结果；文档重新生成后 2543 块 0 语法错误；MR !563（Closes #6 #7 #8 #9 #10）；
   以及 RTC 示例怀疑不成立的更正说明。
3. 向小组确认：是否给机器人申请企业微信「通讯录-读取成员」权限，以便把 issue/评审请求直接发给
   对应负责人、把群内反馈与责任人对应归档；权限范围仍由企业微信后台统一限制。

## 通讯录权限现状（当天实测）

```
wecom-cli contact users search --json '{"keyword":"云"}'
-> errcode 850002 no authorization
```

返回的 help 提示：机器人未获「通讯录」使用权限，可由机器人创建者在企业微信后台授权
（工作台-智能机器人-对应机器人）。

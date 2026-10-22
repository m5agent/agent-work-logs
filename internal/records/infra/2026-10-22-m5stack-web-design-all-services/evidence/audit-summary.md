# M5Stack Web Design audit summary

审计工具：`m5stack-web-design/scripts/audit_tokens.py`

| Web 服务 | Before findings | After findings | 变化 |
| --- | ---: | ---: | ---: |
| M5 AI Operations | 201 | 64 | -68.2% |
| Hardware Test Center | 242 | 143 | -40.9% |
| Firmware Review | 27 | 12 | -55.6% |
| Agent Task Center | 290 | 178 | -38.6% |
| Virtual Device Center | 368 | 373 | +1.4% |

说明：

- 数字包含旧业务样式文件和共享 token 文件本身的扫描结果，不等同于可见页面剩余问题数。
- Dashboard、Hardware、Firmware、Agent 的规范问题显著减少。
- Virtual Device Center 的新品牌外壳已统一，但扫描仍包含 3D 设备外壳、WebGL 交互层和共享 token 文件；
  因此原始总数没有下降。该页面的验收以真实页面、功能测试和四档响应式检查为准。
- 图形/3D 设备内部保留必要的渲染色值，这是设备可视化内容，不作为页面品牌表面使用。

# 高难度设备拟真建模 Backlog 报告

## 背景

用户明确指出现有模拟设备中只有 StopWatch 比较接近真实产品，其他设备的模拟
外观与实物差距明显。当前 Agent 不继续尝试用通用外壳参数逼近，先记录问题、
范围和验收标准，后续交由更强的视觉/3D 专业 Agent 实现。

## 现状审查

`platform/web/device-shell.js` 中的布局主要由固定像素参数、preset 和 CSS
装饰组成。已有官方参考抠图，但没有逐设备的毫米级几何 manifest、真实屏幕
开口、侧/背视图、材质贴图、物理输入热区和视觉回归。

StopWatch 是例外：它有专门页面、专用 SVG 外壳、圆屏开口、黄/蓝/红按键
几何、屏幕 glare 和真实 466×466 framebuffer。

## 已记录的未来工作

新增 `docs/device-visual-fidelity-backlog.md`，包括：

- 每设备 visual-model.json；
- 官方正/背/侧图片和尺寸；
- 机身、边框、屏幕、按键、端口、摄像头、扬声器/麦克风孔；
- 物理输入到设备逻辑输入的映射；
- framebuffer 裁切、缩放和旋转；
- V0–V4 验收等级；
- 逐设备难度优先级；
- 视觉回归和 future agent handoff checklist。

预计在已有官方资料的前提下，剩余 13 台设备串行约 8–12 工作周，并行约
4–6 周。

README 同步做了入口页重构：

- 从 480 行压缩为 180 行；
- “剩余工作”移到“当前状态”之后；
- 高保真外观建模、Tab5、网络、通用固件和服务池全部在顶部待办表可见；
- 原 README 中重复的测试细节、外设细节、CoreS3 示例和长致谢迁回专题文档。

## 验证结果

| 检查 | 状态 | 依据 |
| --- | --- | --- |
| 文档和链接 | PASS | 本地 Markdown 链接检查通过 |
| 平台 Python 测试 | PASS | 56/56 |
| runtime coverage | PASS | 校验通过 |
| peripheral catalog | PASS | 校验通过 |
| 新高保真视觉模型 | NOT RUN | 明确为后续专业 Agent |
| 视觉回归 | NOT RUN | 尚无新模型 |
| 真机外观验证 | NOT RUN | 无真机操作 |

## 边界

- 本次只记录和整理 backlog，没有修改设备外观实现；
- README 只做信息架构简化，没有删除专题文档中的技术细节；
- 不能把通用 CSS shell 称为真实设备模型；
- 不能在没有官方尺寸/参考图的情况下承诺高保真；
- 模拟器功能 PASS 不代表产品外观或真机 PASS。

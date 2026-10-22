# CoreS3 three.js 外壳优化报告

## 背景

用户要求参考 `MarsTechHAN/sticks3.js` 的 `BUILD.md`，把已有 StickS3 的
three.js 外壳复用方法扩展到其他设备，并先完成 CoreS3 的前后视觉对比。

## 官方依据

- <https://docs.m5stack.com/en/core/CoreS3>
- 官方 K128 产品主图、正面/背面/侧面图
- 官方尺寸图和 DXF
- <https://github.com/m5stack/M5GFX/blob/master/src/M5GFX.cpp>

官方资料确认：

- CoreS3 本体尺寸为 `54 × 54 × 15.5 mm`；
- 面板为 `320 × 240` ILI9342C/E；
- 默认 M5GFX rotation 为横屏；
- 官方展示配置包含 DinBase，安装耳使总高约为 `62 mm`，整体深度约为
  `31.5 mm`；
- CoreS3 通过 AXP2101、AW9523、GC0308、LTR553、BMI270 + BMM150、
  FT6336U 等组成前脸与侧边结构。

模型使用 `40.64 × 30.48 mm` 的 2.0 英寸、4:3 有效 LCD 区域。这是由官方
2.0 英寸对角线和 320×240 像素比例推导出的物理尺寸。

## 实现

### 共享 three.js 设备适配器

原有 StickS3 适配器被抽成共享 `ThreeDeviceShell`：

- 统一设备帧、图片帧、显示覆盖层、视图切换和 LED；
- 统一按钮与触摸事件回调；
- 统一 WebGL/模块失败回退；
- StickS3 与 CoreS3 各自只负责模型工厂和控制 ID 映射。

### CoreS3 模型

CoreS3 模型包含：

- 54×54 mm 圆角主机前后壳、分模线、顶部细节和底部结构；
- 320×240 LCD、透明玻璃和黑色边框；
- 中央相机、金属圈、镜头、接近传感器、麦克风孔和状态灯；
- 左侧电源键；
- 右侧 USB-C、红色 M-Bus；
- 底部 Port.B/Port.C 插座；
- DinBase 主体、四角安装耳、顶部卡扣、背面安装环和四颗螺丝。

### 页面接入

- `devices/catalog.source.json` 为 CoreS3 增加
  `shell.renderer = cores3-three`；
- 设备页和目录页按 renderer 字段动态加载专用外壳；
- Live sessions 对 CoreS3 使用同一 3D 外壳；
- 真实 `frame.png` 绘入模型 LCD；
- 3D 屏幕触摸会调用既有 `/input` QMP 触摸桥；
- 未支持 three.js 的浏览器继续使用原通用外壳。

## 验证

### 修改前

原 CoreS3 页面是一个深色圆角矩形，包含平面屏幕、PWR 标签、几个圆点和一个
蓝色 LED，没有真实厚度、DinBase、安装耳、相机或物理接口。

### 修改后

- 正面屏幕、相机和状态灯位于官方参考图中的相对位置；
- 3/4 视图能看到主机厚度、DinBase、顶部卡扣、安装耳、USB-C 和 M-Bus；
- CoreS3 会话的 320×240 实帧可显示到 3D LCD；
- 点击 3D 屏幕会产生 `touch:99,70` QMP 输入；
- 模型 RGB565 红色像素测试通过，帧序号保持；
- 电源键映射为项目 `power` 控制；
- WebGL 禁用时页面正常回退；
- 桌面、平板页面无横向溢出；移动端 3 px 溢出与既有通用页面一致。

自动化结果：

- 平台 Python 测试：75/75 PASS；
- UI smoke：PASS；
- runtime coverage：PASS；
- peripheral catalog：PASS；
- patch apply check：PASS。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | JS/Python 语法、页面模块加载 |
| transport | PASS | 真实 QEMU framebuffer 与 QMP touch |
| device_response | PASS | CoreS3 参考固件运行并返回 320×240 帧 |
| data_behavior | PASS | RGB565 像素、帧序号、电源键、触摸坐标 |
| visual_or_physical | PARTIAL | 前后对比和 3D 外形 PASS；真机外观未验证 |
| delivery | PARTIAL | 工作区 patch 可应用；源码尚未提交 |

## 边界

- 模型不是 CAD/STEP 文件，不能承诺工业级机械公差。
- 官方展示包含 DinBase；设备档案仍只把 CoreS3 本体记录为
  `54 × 54 × 15.5 mm`，本次没有改写真实硬件参数。
- 背面内部结构、螺丝型号和材质反光仅按公开图像近似。
- 本轮未修改 CoreS3 QEMU 控制器、外设数据面或固件。
- 不接受模拟截图作为真机外观或硬件行为验收。

## 回滚

移除 CoreS3 的 `shell.renderer` 即可回到通用 CSS 外壳；删除
`cores3-viewer.js` 和 `CoreS3.js` 即可移除专用模型。固件、QEMU 和外设契约
不需要回滚。

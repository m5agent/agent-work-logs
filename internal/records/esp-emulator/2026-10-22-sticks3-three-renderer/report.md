# StickS3 three.js 外壳复用与接入报告

## 背景

用户指出现有 StickS3 结构外壳比例和机械细节不足，并提供了
`https://github.com/MarsTechHAN/sticks3.js`。目标是确认该模型能否接入当前
`esp-emulator`，且不能把视觉外壳误当成 QEMU、固件或真机验证。

## 可行性判断

上游是独立的 three.js 仿真前端，边界清晰：

- 设备行为、固件执行和时序属于模拟器；
- 上游只负责几何外壳、显示器、按键、端口和输入/显示桥；
- 上游 StickS3 的机身尺寸与项目设备档案一致；
- 上游 LCD 为 `135 × 240`，物理有效区与项目 `ST7789P3` 档案一致；
- 上游通过 `writeRGB565()` 接收 framebuffer；
- 上游物理按键事件可转换为项目已有的 `control` 回调。

因此可直接复用代码，但需要 vendoring `three`、导入映射、生命周期适配和输入 ID
映射。上游不是 QEMU 的替代品，也没有提供真机证据。

## 改动范围

- 将上游 `src/core/` 和 `src/devices/sticks3/` 固定到 commit
  `974ebaa7ff35ad0ed9079211ef21b020cf0b7bcb` 后本地化；
- vendor `three` `0.186.1` 及 `RoomEnvironment`；
- 新增 `StickS3ThreeShell`，适配现有设备页接口：
  `setFrame`、`setViewMode`、`setLed`、`showOverlay`、`frameDataUrl`；
- 将 `BtnA/BtnPWR` 映射到 `a/b/power`，GPIO 元数据从模型组件读取；
- 新增异步 shell factory，只在 `shell.renderer = sticks3-three` 时加载 three.js；
- 增加 WebGL/依赖失败回退到原 `M5DeviceShell`；
- 更新设备和目录页面 import map、UI 回归和视觉建模文档。

未修改 QEMU 板级定义、外设契约、固件数据面或设备真实参数。

## 验证环境

- 源码 base：`2368007`
- 浏览器：Chrome headless，桌面/平板/移动视口
- Web 服务：本地静态设备服务
- 依赖：vendored `three` `0.186.1`
- 上游源码 commit：`974ebaa7ff35ad0ed9079211ef21b020cf0b7bcb`

## 执行与证据

### 语法和 UI

- JavaScript 语法检查通过；
- UI 回归确认 14 台设备目录、StickS3 外设面板和 three.js 根节点；
- 桌面、平板、移动页面无 `pageerror`；
- 移动端页面存在 3 px 横向溢出，但同一检查在 CoreS3 通用外壳上结果相同，属于
  页面既有布局问题，本次未扩大范围修改。

### 显示桥

向适配器写入顶-left RGB565 红色 `0xF800`：

- 输入字节：`F8 00`
- LCD 缓冲：`[255, 0, 0]`
- frame sequence：`7`

### 输入桥

上游 `BtnA` 的模拟按下/释放产生：

```text
a:down:11
a:up:11
```

说明物理模型事件已映射到项目控制 ID，并保留 GPIO 11。真实页面指针点击蓝键也能
产生 `A pressed/released` 输入日志。

### 回归

- 平台 Python 单元测试：72/72 PASS
- `runtime_coverage.py --check`：PASS
- `peripheral_catalog.py --check`：PASS
- UI smoke：PASS
- patch 对 base `2368007` 的 `git apply --check`：PASS
- 禁用 WebGL/3D API 后页面仍可启动，并自动回退到通用外壳：PASS

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | JS 语法、页面模块加载、三方依赖本地化 |
| transport | PASS | framebuffer 与物理按键在浏览器内通过适配器传递 |
| device_response | NOT RUN | 未启动同实例 QEMU 并向本页面实时送帧 |
| data_behavior | PASS | RGB565 红色像素、frame sequence、BtnA GPIO 映射 |
| visual_or_physical | PARTIAL | 3D 外壳和响应式截图通过；真机外观未验证 |
| delivery | PARTIAL | 工作区 patch 可应用；源码尚未提交 |

## 边界与风险

- three.js 外壳是可视化层，不能证明固件执行、外设行为或真机一致。
- 当前页面默认仍显示官方实物图；用户切换到“结构图”后进入 3D 外壳。
- 上游仓库在固定 commit 上只有 README/package 的 MIT 声明，没有独立 LICENSE
  文件。接入记录保留来源、commit 和第三方说明；正式再分发前应补齐许可文件。
- 桌面首屏约 2.3 MB patch 主要来自 `three` 和上游源码；静态文件按需动态导入，
  非 StickS3 页面不会加载 three.js 渲染器。
- 未运行全量 67 项矩阵，因为未修改共享 SoC/QEMU 控制器或外设数据面。

## 回滚

将 StickS3 的 `shell.renderer` 移除即可回到原通用外壳；新增文件可整体删除，
QEMU、固件、外设和设备中心接口不需要回滚。

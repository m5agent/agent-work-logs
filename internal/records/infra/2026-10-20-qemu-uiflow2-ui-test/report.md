# 报告：在 QEMU 中运行本地 UIFlow2 UI 代码

## 1. 目标

在已经能启动官方 UIFlow2 的基础上，验证：

1. UIFlow2 是否会执行用户文件系统中的 `main.py`；
2. `M5.Display` 是否能输出画面；
3. `M5.Touch` 是否能读取 QEMU 注入的触摸；
4. 触摸是否能改变应用状态并刷新画面。

## 2. 测试镜像的制作

官方镜像分区：

| 分区 | Offset | Size |
| --- | --- | --- |
| app | `0x10000` | `0x710000` |
| sys | `0x720000` | `0x100000` |
| vfs | `0x820000` | `0x7DF000` |

`vfs` 是 LittleFS，包含 `boot.py`、`main.py`、`apps/`、`libs/`、`res/` 等。测试使用 `littlefs-python 0.19.0` 挂载 `vfs`：

1. 删除原 `boot.py` 和 `main.py`；
2. 写入最小 `boot.py`（不启动 UIFlow2 菜单）；
3. 写入测试 `main.py`；
4. 把修改后的 `vfs` 拼回 16 MiB merged image。

app、bootloader、sys 分区完全不变。

## 3. 测试代码

代码见 `code/stopwatch_ui_test/main.py`，核心路径：

```python
import M5
import time

M5.begin()
M5.Display.setRotation(0)
M5.Display.setBrightness(255)

while True:
    M5.update()
    if M5.Touch.getCount() > 0:
        x = M5.Touch.getX()
        y = M5.Touch.getY()
        # 在按钮区域内则计数，并重绘状态
```

按钮区域为 `(83, 300)..(383, 396)`，触摸注入点为 `(233, 348)`。

## 4. 执行

```bash
python3 -m pip install littlefs-python
python3 tests/uiflow2/stopwatch_ui_test/run_test.py \
  --base /path/to/UIFlow2-StopWatch-v2.5.3-16MiB.bin
```

脚本会启动 QEMU、等待 UI、抓取 `before.ppm`、注入一次触摸、抓取 `after.ppm`，并比较两张图。

实际结果：

```text
PASS before=.../before.ppm after=.../after.ppm serial=.../serial.log
```

## 5. 画面证据

- 触摸前：`touches: 0`、`READY - tap the blue button`
- 触摸后：`touches: 1`、`BUTTON OK count=1`、触摸点绿色圆点

见 `evidence/ui-test-before.png` 和 `evidence/ui-test-after.png`。

StopWatch 的 CO5300 framebuffer 是 466×466 方形内存，实际面板是圆形。QEMU console 输出已应用内切圆 mask；截图的四角黑色区域是面板外区域，不是 UI 背景。

## 6. 验收

| 层级 | 结果 | 说明 |
| --- | --- | --- |
| image build | PASS | vfs LittleFS 重写并拼回 16 MiB 镜像 |
| boot/load | PASS | QEMU 启动官方 UIFlow2 app，执行 `/flash/main.py` |
| display | PASS | 466×466 UI 正常出图 |
| input | PASS | QMP 触摸被 `M5.Touch` 读取 |
| data behavior | PASS | `touches` 从 0 变为 1，状态行更新 |
| visual | PASS | 前后截图不同，绿色圆点出现在触摸点 |
| network | NOT RUN | 未连接 Wi-Fi/M5Things |
| REPL | NOT RUN | 未验证交互式串口 REPL |

## 7. 边界与后续

- 该测试证明“本地用户代码 + UI + 触摸”链路可用，但不等于完整 UIFlow2 云端/下载流程已验收。
- 下一步可以把测试扩展到：按钮 A/B、页面切换、`Widgets`/LVGL 组件、真实项目 `.m5f2` 资源。
- 若要接设备中心，建议把 `run_test.py` 的 QMP 触摸注入替换为设备中心的输入 API，并保留截图差异断言。

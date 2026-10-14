# 相机缩略图修复：修复前 / 修复后（已脱敏）

- 修复提交：`e29770c`（内部仓库 main 分支，m5agent <dev.bot@m5stack.com>）
- 基线：`35a2efd`；patch 见 `patches/0001-fix-camera-thumbnails.patch`
- 变更文件：`store.py`、`main.py`、`requirements.txt`、`tests/test_control_plane.py`（未触碰该仓库既有未提交改动）
- 数值来自同一台带 DUT 相机的节点，服务重启后实测

## 修复前（2026-10-14 首次复查）

| 项 | 数值 |
| --- | --- |
| `/camera/latest.jpg` | 19016 B，sha `afa7958c…` |
| `/camera/latest-thumb.jpg` | 19016 B，sha `afa7958c…`（与全图字节相同） |
| 旧帧 `cap-65fd00f07889490a` 的 `/image` | 20616 B，sha `7248b9e6…` |
| 同帧 `/thumb` | 19016 B，sha `afa7958c…`＝**最新帧画面** |
| 全库 `thumb_path` 去重 | 424 帧仅 3 个不同取值（每节点一个共享镜像） |

## 修复后（重启服务，同一节点重新抓拍）

| 项 | 数值 |
| --- | --- |
| 新帧 `cap-6f3cc7552c434288` 的 `/image` | 640×480，20380 B，sha `5cb780a4…` |
| 同帧 `/thumb` | **320×240，7405 B**，sha `78f99b3c…` |
| `/camera/latest-thumb.jpg` | 7405 B（= 该帧缩略图，不再等于全图） |
| 旧帧 `cap-65fd00f07889490a` 的 `/thumb` | 20616 B，sha `7248b9e6…`＝**本帧自己的图**（回退，不再返回最新帧） |
| 旧帧 `cap-271baa5fdf494160` 的 `/thumb` | 11976 B，sha `0e309e04…`＝本帧自己的图 |

缩略图体积从 19016 B 降到 7405 B（约为原图 36%），尺寸 640×480 → 320×240。

## 自动化验证

- 在 `35a2efd` 的干净 worktree 上 `git apply --check` 通过，套用 patch 后全量测试：**175 passed**
- 新增 3 个回归用例：逐帧缩略图归属与降采样、旧行回退到自身图像、清理时删除本帧缩略图但保留共享镜像
- 生产服务重启后：`/health` 200、版本 0.1.7、抓拍/取图链路实测正常

## 未覆盖

- 仅验证 JPEG；非 JPEG 载荷会走"拷贝原图"的降级路径（保持正确帧，不做缩放）。
- 未在 Linux/Docker 部署形态下验证 Pillow 可用性；缺失时自动降级为全尺寸同帧拷贝。
- 未改动配额统计口径（仍只累计帧 `size`，未计入镜像与缩略图文件）。

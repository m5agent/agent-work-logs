# 相机取图链路复查（已脱敏）

- 采集时间：2026-10-14 上午（CST）后续复查
- 对象：`POST /camera/capture`、`/camera/latest*.jpg`、`/camera/frames/{frame_id}/image|thumb`、
  帧入库与配额清理（`ingest_camera_frame` / `_prune_camera_frames_for_node_locked`）
- 脱敏：节点标识与端点不记录；保留帧 ID、字节数、SHA256 前缀

## 1. 顺的部分（实测）

| 路径 | 观察 |
| --- | --- |
| 新鲜抓拍（`max_age_ms=0`，无在途命令） | 200，端到端约 0.82–1.02 s，内联返回帧 |
| 复用近帧（`max_age_ms=60000`） | 200，约 5 ms 返回缓存帧 |
| 无在途命令但抓拍超时 | 202 + `queued:true`，提示轮询 latest |
| `/camera/latest.jpg`、`/frames/{id}/image` | 200 `image/jpeg`，带 `etag`/`last-modified`/`accept-ranges` |
| 配额 | 单节点 200 MiB，按最旧优先清理并保留最新帧 |
| 命令生命周期 | `camera_capture` 命令 created→done 约 1.3–1.5 s |

## 2. 问题一：逐帧 thumb 返回的是最新帧，不是该帧（正确性）

数据库中 424 条帧记录只有 **3 个不同的 `thumb_path`**（每节点一个共享的 `latest-thumb.jpg`）。
实测两帧：

| 帧 | `/image` | `/thumb` | 结论 |
| --- | --- | --- | --- |
| `cap-65fd00f07889490a` | 20616 B，sha `7248b9e6…` | 19016 B，sha `afa7958c…` | thumb ≠ 本帧，等于最新帧 |
| `cap-271baa5fdf494160` | 11976 B，sha `0e309e04…` | 19016 B，sha `afa7958c…` | 同上 |

`CameraFrameView.thumb_url` 正是这个路径，因此任何按 `thumb_url` 取图的调用方（含视觉证据流程）
拿到的是**另一帧的画面**。

## 3. 问题二：thumb 并未生成缩略图（性能与语义）

`latest-thumb.jpg` 是 `shutil.copyfile(path, latest_thumb)` 生成的整幅拷贝：

- `/camera/latest.jpg` 与 `/camera/latest-thumb.jpg`：同为 19016 B，SHA256 完全相同（`afa7958c…`）
- 即"缩略图"没有任何降采样，带宽与解码成本与全图一致

## 4. 其他观察

- 配额统计只累计帧 `size`，未计入每节点两份镜像文件（`latest.jpg`、`latest-thumb.jpg`）。
- `409 camera_capture_active` 不含等待提示；在约 1.5 s 的命令窗口内连续请求新鲜抓拍会得到 409，
  调用方需要自行猜测重试间隔。
- 图片响应使用 `content-disposition: attachment`；浏览器直接打开会下载而非展示，且未设置
  `Cache-Control`（仅有 ETag）。
- 没有"列出帧"的专用端点：帧 ID 只能来自 `/overview.camera_activity`（每节点最新一条）、
  `/camera/sessions` 或任务证据，`/dashboard/summary` 不含相机活动。

## 5. 建议

1. 为每帧生成独立缩略图（如 320 px 宽 JPEG）并把 `thumb_path` 指向它；若不做降采样，
   应删除 thumb 端点以免误用。
2. 若保留共享 `latest-thumb.jpg`，逐帧 `thumb_url` 必须返回 404/409 而不是"最新帧"，
   避免静默给出错误画面。
3. `camera_capture_active` 增加 `retry_after_ms`/`remaining_ms`。
4. 图片响应改为 `inline` 并补 `Cache-Control`（帧内容不可变，可按 `frame_id` 长缓存）。
5. 增加 `GET /nodes/{id}/camera/frames?limit=` 列表端点，便于取图自动化。

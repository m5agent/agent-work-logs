# 实机任务与边界行为证据（已脱敏）

- 采集时间：2026-10-14 上午（CST）
- 环境：内部控制台（未公开端点），5 台 P4 测试节点在线空闲，节点固件均为 0.2.10
- 脱敏：节点标识写为 `<node-A>`…`<node-E>`；保留任务/命令 ID 与计量值

## 1. 真实相机帧（节点 A，带 DUT）

- `POST /api/v1/nodes/<node-A>/camera/capture` 返回：`640x480` JPEG、`size=19016`、
  `sha256=afa7958c…3cb`、`frame_id=cap-28964c98e22a42ad`
- `GET /api/v1/nodes/<node-A>/camera/latest.jpg` 返回 `HTTP 200`、`image/jpeg`、19016 字节；
  本地 `file` 判定为 baseline JPEG 640x480，与抓拍记录的字节数一致
- 结论：相机抓拍、帧索引与 latest 取图链路在实机上可用

## 2. 治具电测量（节点 A）

- `GET /api/v1/nodes/<node-A>/fixture-measurements`：`sample_valid=true`、`stale=false`
- 三通道读数：`dc12vout=0mV`、`batout=0mV`、`five_vout=8mV/0mA`
- 结论：INA3221 采样链路有效，但当时治具输出处于关闭状态（读数接近零）。本次未做加电验证。

## 3. 复位 + 串口抓取任务（节点 A，真实任务）

任务 `task-925cd6f36ce94aa4`，计划 `monitor_close → reset_target → monitor_open(115200)`，
`run_duration_ms=12000`：

- 三步命令全部 `done`，任务终态 `passed`，`finished_at` 有值
- 任务执行期间该节点为 `node_state=busy`、`allocatable=false`
- 串口尾部抓到 DUT 启动输出（节选）：

```text
E (2022) i2c.master: this port has not been initialized, please initialize it first
       _  __ _               
 _   _(_)/ _| | _____      __
| | | | | |_| |/ _ \ \ /\ / /
| |_| | |  _| | (_) \ V  V / 
 \__,_|_|_| |_|\___/ \_/\_/  V2.5.3

Startup with network type: WIFI
WiFi initialized
```

- 任务结束后节点回到 `idle` / `allocatable=true`，`target_state=running`
- 结论：任务编排、串口监控、DUT 复位与日志留存链路实机可用

## 4. 并发与资源互斥（真实节点）

| 场景 | 结果 |
| --- | --- |
| 两个并发 lease 争抢同一空闲节点 | 1×200（获得 lease）、1×409 `node_reserved`；主动释放后节点恢复可分配 |
| 两个并发任务创建争抢同一空闲节点 | 1×200、1×409 `node_busy`（带 `current_task_id`/`task_state`/`current_step`） |
| 取消运行中的任务 | `POST /tasks/{id}/cancel` → 任务 `cancelled`，节点回到 `idle`/可分配 |
| 同一节点连续两次 `serial/open` | 两条命令均 `done`、均返回 `open:true`；会话表中该节点仅 1 个 `open` 会话（旧会话被自动关闭） |
| 任务运行中再建任务 | 409 `node_busy` |

## 5. 固件制品上传校验

| 场景 | 结果 |
| --- | --- |
| 声明 sha256 与实际内容不符 | 422 `sha256_mismatch`（返回 got/want），未落盘 |
| sha256 与内容一致 | 上传成功；下载内容 sha256 完全一致（24 字节测试载荷） |

## 6. 复核结论

- 通过：并发互斥（lease/task）、取消回收、制品校验、相机/串口/测量实机链路、任务生命周期。
- 遗留风险见 `report.md`：重启打断任务后的任务级回收缺失、跨节点结果上报未校验。

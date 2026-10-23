# ESP Emulator 存储清理与会话历史占用分析报告

## 背景

- 来源：用户要求执行此前识别的前两项低影响清理，并调查会话历史的容量增长。
- 约束：不能影响当前 Device Service、活动 QEMU、调试中的 build、源码和工具链。
- 目标：回收空间，定位批量测试时的线性存储来源，并给出上线前需要的控制。

## 清理执行

### 第一项：历史 `/private/tmp` 输出

使用 24 小时修改时间筛选 `/private/tmp/m5-*`，生成 827 个路径清单并验证：

- 所有目标直接位于 `/private/tmp`；
- 名称以 `m5-` 开头；
- 目标是目录且不是 symlink；
- 当前 worktree、活动 QEMU 和最近测试目录不满足 24 小时条件。

827 个目录全部删除，失败 0 个，清理前体积约 46.35 GiB。

### 第二项：过期的 UIFlow/Core2 build

筛选 `*-uart`、旧 base build 和已由更新目录替代的 HCI build，共 18 个。
删除前检查进程和打开文件，发现 `build-M5STACK_Core2` 正被 PID 13683 的
`xtensa-esp-elf-gdb` 读取，因此跳过该目录，实际删除其余 17 个。

清理后：

```text
filesystem 460 GiB
before: used 288 GiB, available 138 GiB
after:  used 229 GiB, available 197 GiB
net recovery: 59 GiB

.work: 52 GiB -> 39 GiB
/private/tmp/m5-*: 56.8 GiB -> 10.52 GiB
```

Device Service `/health` 仍返回正常，活动会话仍存在，调试中的 GDB build
仍保留。

## 会话历史根因

盘点时默认 state directory 的结构如下：

| 存储 | 占用 |
| --- | ---: |
| `sessions/` | 2958.93 MiB |
| `artifacts/` | 1278.03 MiB |
| `firmware/` | 1060.25 MiB |
| `flash-cache/` | 699.49 MiB |

`sessions/` 内部：

| 类别 | 占用 |
| --- | ---: |
| 独立 `virtual-flash.bin` | 2544.00 MiB（234 份） |
| network 原固件副本 | 244.00 MiB（23 份） |
| 其他二进制/日志/JSON/PNG | 约 170.93 MiB |

因此日志不是主因。每创建一个 session，服务都会准备一份设备完整 Flash，
再复制到 session 私有目录：

```text
artifact raw image
  -> padded firmware image
  -> prepared flash-cache image
  -> per-session mutable virtual-flash.bin
```

对于 16 MiB 设备且每次都是新固件，当前实现可能同时保留四份完整镜像；
network session 还会在 session 内再保存一份原始固件。会话停止时默认
`purge=false`，TTL janitor 也只调用 `session.stop()`，不自动 purging。
因此 stopped/failed 历史会跨重启永久保留。

现有数据也证明重复率很高：

- 234 份虚拟 Flash 只有 127 个唯一内容，重复占用约 1084 MiB；
- artifact/firmware/flash-cache 共 260 个内容条目，只有 171 个唯一 SHA，
  另有约 1040 MiB 跨存储重复。

## 对自动审查和批量测试的影响

当前没有以下限制：

- stopped/failed 会话总数或总字节数；
- history 最大保留时长；
- session Flash 保留策略；
- artifact + firmware + flash-cache 的总容量或 LRU GC；
- 建会话前的剩余磁盘预留检查。

按当前策略估算：

- 同一 8 MiB 固件重复 100 次：约 0.78 GiB 的新增 session Flash；
- 同一 16 MiB 固件重复 100 次：约 1.56 GiB；
- 每次引入新的 16 MiB 固件且执行完整路径：每轮最多保留约 64 MiB；
- 同样场景叠加 network 原固件副本：每轮最多约 80 MiB。

因此 100 个唯一 16 MiB network 测试可能增长约 7.8 GiB；1000 个可达约
78 GiB。批量自动化上线前若不增加 retention/GC，确实存在填满磁盘的风险。

## 建议

优先级从高到低：

1. 为 stopped/failed 会话增加按数量、字节数和时间的自动 retention。
2. 默认保留 metadata、事件、串口、末帧和 SHA；完整 virtual flash 改为
   opt-in，仅在 flash diff/snapshot 需要时保留。
3. 对停机会话 Flash 做内容寻址或 hardlink/reflink；当前重复内容至少可省
   1 GiB。
4. 去掉 artifact、firmware、flash-cache 的重复完整镜像，增加引用计数和
   LRU GC；一次性 merged artifact 在固件合成后可释放。
5. 批量任务使用 job-scoped state directory，任务结束导出 evidence 后整体
   回收。
6. 增加磁盘水位检查，低于安全阈值时拒绝新任务而不是写满磁盘。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | `NOT RUN` | 本次未修改或重建源码 |
| service | `PASS` | `/health` 正常，活动 session 保持运行 |
| storage_cleanup | `PASS` | 827 + 17 个目录删除成功，0 失败 |
| capacity_analysis | `PASS` | 逐文件、逐 session 和 SHA 去重统计完成 |
| hardware | `NOT RUN` | 本任务不涉及硬件 |

## 风险与回滚

删除的 `/private/tmp` 历史输出和旧 build 不在 Git 中，无法从仓库恢复；它们
属于临时测试结果和可重建构建目录。仍被 GDB 使用的 build 未删除。未清理
session、artifact、firmware、flash-cache 或 CardputerZero 镜像。

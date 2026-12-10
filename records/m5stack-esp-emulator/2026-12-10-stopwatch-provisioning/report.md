# StopWatch 原版配网迁移至 esp32sim

## 根因与修复

在平台 f3f88f2e907ffdaf0b03000e45dc894999fb9a53 上，显式请求 StopWatch 门户 profile 时，平台准入把它归到 QEMU 专用 fixture。10 次请求全部返回 invalid_network，来宾运行次数为 0，1 分钟负载均为 4.76。

2026-11-23 的 67e78237fe35a1b81b0e2e3070c72b7e415dc4bf22e3506162c78a2c51da609a 是历史 QEMU 组合二进制。两轮都完成全部门户交换，退出后分别在 STA 等待阶段停止和到达 station-dhcp-arp 超时。两轮最终抓包都只有 AP 的 DORA。5b8b3f24b9d2c757a21b1d17d635218348167d258b3e3677b69c3196cdf5d4db 在匹配对照中通过。开启 trace 后两份历史二进制均通过。历史抓包足以界定失败阶段，具体时序差异和历史宿主负载缺乏证据。

平台现将该 profile 接入 esp32sim 已有的双角色 Wi-Fi 以太网中继。虚拟客户端依照来宾 SoftAP 的 SSID 接入，原应用保留 JSON submit、done 和 exit 的处理。开放实验网络继续使用暂态隔离 socketpair，并通过原来宾的 MAC、DMA、DHCP 和 ARP 路径。固件、底层运行时和既有断言沿用固定版本。

## 复现

使用与 [逐轮摘要](evidence/provisioning-summary.json) 相同 SHA 的 Demo Plus V0.6-OPT 备份。保持原始 NVS 全擦除。在独立 Device Service 注册为 StopWatch merged image。目标运行时为 esp32sim 6647ee1b0f923af638447b461299b08086451a7a，执行文件 03f4fa6456ad922ca5ba4c391fc04504230db6965043dd13eddf566117a44c42，S3 ROM c0ce0f338d1de1bdc6efbef1591779a2a42c1ab7d759d3c6ae8ae63a7dd34cfd。平台的 service-control overlay 身份也在摘要中。

向 POST /api/v1/sessions 提交 device_id=stopwatch、firmware_id 为刚注册的镜像、runtime=esp32sim、network.profile=stopwatch-open-softap-provisioning。轮询面板 RGB 区域。摘要的 navigation 字段保存了逐步 SHA-256 与动作。以真实按键和触摸依次退出教程、定位设置卡片、打开设置、滚动至 Wi-Fi、打开 Wi-Fi 页面、开启无线。随后读取串口、帧和 network 回执。先取 evidence ZIP，再用 purge=0 停止会话，并以停止后的 network 回执核对完整 PCAP 和 fixture 释放。接口在支持的运行时中保持现有服务 ACL。

## 结果与边界

路线为 macOS arm64 的 virtual-device validation。候选串行 10/10 PASS，起跑 1 分钟负载 3.81–4.78，含清理的每轮墙钟 17.79–18.30 秒。十轮各有 2 次 DORA、4 条双向 TCP 流和 STA ARP。串口依次记录 Config exit requested from web、Starting station 和 Got IP，最终帧显示 Connected。由 0.5 秒轮询观察到的门户退出至 STA DHCP 中位数为 3.04 秒，至 STA ARP 为 4.56 秒。预停机网络回执显示 CAPTURING，ZIP 留存串口、帧和运行时身份。最终判定使用同会话停机后的完整抓包和 peer 回执。该证据覆盖现行运行时的固定开放实验网络，历史 QEMU 的两次 PARTIAL 仍保留在原记录中。

独立保存重启 1/1 PASS，起跑 1 分钟负载 9.67。复位后的新抓包区间记录第 3 次 DORA，新一代 peer 取得 ACK 与 ARP。UIFlow2 v2.5.5 默认会话 1/1 PASS，起跑负载 7.72，验证彩色 466×466 帧和 DORA。预配网 review-sta、Arduino Display 和 Quickstart Bargraph 各 1/1 PASS，起跑负载 7.51。所有 guest 均完成停机和证据归档。现行 esp32sim 的实验 AP 默认工作在信道 6，历史 QEMU 证据使用信道 1。

NOT RUN 包括退役 QEMU 历史时序的复跑、独立 managed Reviewer 编排、WPA2 与外网、浏览器 guest、实体设备与 RF。fork 源码与运行时锁沿用已固定版本，因此本次未重跑 fork Cargo 全量、Clippy 和格式检查。回退本次平台提交可恢复原 profile 准入。

## 源码和检查

平台候选提交为 `2d0285964bde3c2eaef8621dbbb0a69265a2dc34`，基线为 `f3f88f2e907ffdaf0b03000e45dc894999fb9a53`。首次平台全量有一项 API 审计清单失败。核对 107 个端点与方法组合均保持一致后，将清单绑定到已复验的 OpenAPI schema。复跑共 2665 项，11 项按仓库条件跳过，0 失败，耗时 236.715 秒。Node v20.20.2 契约通过。针对性的 esp32sim 服务、StopWatch peer、Wi-Fi 证据、文档与 API 审计清单检查也通过。

```sh
PYTHONPATH=platform/tools python3 -m unittest discover -s platform/tests -p 'test_*.py'
npm run --prefix platform/tests test:contracts
python3 platform/tools/runtime_coverage.py --check
python3 platform/tools/peripheral_catalog.py --check
python3 platform/tools/qemu_profiles.py --check
python3 platform/tools/project_snapshot.py --check
git diff --check
python3 platform/tools/check_pr_scope.py --base origin/main --head HEAD
```

共享重负载锁保护 guest 和全量套件。测试运行器将临时 TCP 绑定限制在验证端口范围，保留各项断言。原始私有材料中独有的串口、帧、抓包和 ZIP 保留在本地，公开摘要仅含可复核的哈希、动作、状态和统计。

# UIFlow2 原厂回归复核

在此目录使用 Python 3.12 以上版本。离线复核只验证公开摘要、源代码摘要、串口偏移以及覆盖范围。公开文件不含原始证据包，也无法替代来宾复跑。

```sh
python3 check_matrix.py ../evidence
```

## 原生虚拟设备复跑

复跑需要本机独立的 Device Service 实例、独立数据目录和控制文件。只使用已验证原厂镜像。先将官方 BIN 按设备放入所用模拟器源码中的 `platform/.cache/firmware/<device>/uiflow2.bin`。实例使用对应的原生运行时、ROM 和默认网络规则。脚本按摘要检查每份镜像、补齐后会话镜像、板型、运行时提交、补丁、可执行文件及 ROM。

在环境变量 `SERVICE_TOKEN_FILE` 中指定该测试实例的控制文件，`SERVICE_PORT` 指定它的本机监听端口，`ESP_EMULATOR_CHECKOUT` 指定对应源码目录，`ESP_RUNTIME_JSON` 指定该运行时的 runtime.json。请把 `PRIVATE_OUTPUT` 指向新建私有目录，该目录承载包含会话信息与配对画面的原始证据，不能公开。

```sh
export MATRIX_SUMMARY=../evidence/uiflow.summary.json
python3 verify.py "$SERVICE_PORT" refs stock
python3 verify.py "$SERVICE_PORT" bins upload
python3 verify.py "$SERVICE_PORT" cloud cloud cores3 --wait 15
```

按名称追加板型可选择子集。默认逐个运行。测试并发导入时，使用新的批次名与至少六个空闲会话，例如运行下列一组。每个批次目录只能使用一次。

```sh
python3 verify.py "$SERVICE_PORT" simultaneous upload \
  atom-matrix atom-matrix-v11 stickc-plus stickc-plus-se \
  atoms3r-cam atoms3r-m12 --workers 6 --wait 11
```

检查每个 result.json 的串口、控制器计数和 TCP 策略记录。除 Tab5 以外应有前后 DHCP ACK，Tab5 运行额外的来宾联网断言。除 Atom Echo 和 AtomU 以外，若未观察到允许 1883 的请求，需延长启动窗口复测。配对验证仅观察 CoreS3 启动画面，没有执行账号绑定。

可在配备 Vision 和 Pillow 的 macOS 环境中运行下列可选检查。图像仅在本地识别，输出只包含布尔值与文本条数。必须同时观察到配对相关字段和六位数字。

```sh
swiftc frame_status.swift -o frame_status
python3 frame.py "$PRIVATE_OUTPUT/cloud/cores3/pairing-private.png"
```

## 时间窗口和批次

`uiflow.initial.summary.json` 为第一次候选服务的单独记录。后续候选和第一次候选使用相同的固件摘要、板型、运行时、串口通道及测试代码模板。两个版本的会话和证据包独立计数。

试验中的 `status` 表示控制台操作及会话证据检查结果。联网按设备和模式单独统计。默认 `--host-timeout 120` 表示等待来宾启动的宿主秒数上限。每行 `settle` 和命令中的 `--wait` 均表示目标来宾秒数。若宿主等待到期且没有观测到预期外联，该会话保留 `policy_observation`，此时必须补测。Fire v2.6 的追加验证使用下列命令。

```sh
python3 verify.py "$SERVICE_PORT" firestock stock fire-v26 --wait 12 --host-timeout 240
python3 verify.py "$SERVICE_PORT" fireupload upload fire-v26 --wait 12 --host-timeout 240
```

Tab5 还会在 STDIN 结果之后执行 `sources.link`。此时第六个偏移指向来宾输出 `GUEST_STA True`。配对验证只覆盖目录中提供独立云启动选项的 CoreS3。未授权的 443 外联会继续按原规则拒绝。

# ESP-Emulator 53 项外设矩阵与剩余设备契约报告

## 目标

在当前 ESP32 虚拟主机上完成所有已登记外设的最终回归，并把尚未具备后端或
控制器能力的设备外设明确放入 planned，避免出现“设备页面已存在但没有外设
契约”的情况。

## 结果

### 回归

- 外设矩阵：`53 PASS`
- 设备矩阵：`13 PASS / 1 EXCLUDED / 0 FAIL`
- CardputerZero：`EXCLUDED`，明确为 Linux ARM64 独立后端

### 目录

```text
54 models
47 simulated
0 partial
9 planned
```

新增契约：

- CardputerZero：TCA8418、M5IOE1、BMI270、BMM150、RX8130、BQ27220、
  ES8389、AW8737A、IMX219、SR9900A、USB Host、IR、SD；
- Nesso N1：ESP32-C6 RMT 红外、LEDC/GPIO 蜂鸣器；
- 既有高带宽项：ES8388、SC2356、USB Host、ST25R3916 SPI。

## 验证边界

- 53 PASS 是仿真结果，不是真机验收。
- CardputerZero 目前没有可启动的 Linux ARM64 镜像和 QEMU aarch64 后端。
- Tab5 使用 esp-emu，当前没有可用的 ES8388/SC2356/USB Host 控制器数据面。
- ESP32-C6 RMT/LEDC 的音频与红外输出仍缺少控制器级捕获模型。

## 风险与回滚

- 没有不可逆操作。
- 运行结果来自 `0128afd` 之前的同一运行代码；目录契约提交不改变执行路径。

# M5GFX #475 Light_PWM LEDC 重初始化修复复核报告

## 背景

- 来源：`m5stack/M5GFX#475`（作者 ainyan03，英文，OPEN，处理前无评论与 review）。
- 现象或需求：Arduino-ESP32 3.x/4.x 下，`lgfx::pinMode()` 会把引脚输出选择改回
  `SIG_GPIO_OUT_IDX` 而不更新 Arduino periman。`Light_PWM::init()` 在同一引脚上再次调用时，
  `ledcAttach()` 因 periman 仍记录为 `ESP32_BUS_TYPE_LEDC` 而失败，LEDC 无法重新连接，背光保持熄灭。
- 目标：只读复核改动正确性、影响面与可验证性；在可用的虚拟 Dial 上复现 base/head 差异；
  只发一条英文回复，不关闭、不 push、不改上游代码。

## 结论

- 状态：无阻塞问题（PR 保持 OPEN，未关闭、未 push、未改上游）。
- 关键判断：
  1. diff 只改 `src/lgfx/v1/platforms/esp32/Light_PWM.inl`，在 Arduino-ESP32 >= 3.0.0 且存在
     `esp32-hal-periman.h` 时，先检查 `perimanGetPinBusType(pin_bl) == ESP32_BUS_TYPE_LEDC`，
     写入 off duty 后 `ledcDetach()`，再 `ledcAttach()`；初始 init 不会再触发无意义的 detach 报错。
  2. detach 前写 off duty 与 `setBrightness()` 的 invert 公式一致（`1u << PWM_BITS` / 0），
     重新 attach 时 Arduino 核心通过 `ledc_get_duty()` 载入旧 duty，因此可避免短暂回放旧亮度。
  3. 1.x/2.x 宏签名同步增加 `invert` 参数但仍忽略；ESP-IDF 路径完全未改；无其他调用点遗漏。
  4. 虚拟 Dial 对照：base `2df4bfb` 上第二次 `Light_PWM::init()` 全部返回 `false`，
     `func_sel` 停留在 256（`SIG_GPIO_OUT_IDX`），频率保持 44053 Hz，帧全黑；
     head `1fe4e90` 上全部返回 `true`，频率按请求更新为 44053/20000/1200 Hz，`func_sel=73`、
     duty=257，帧正常显示。
- 改动范围：`src/lgfx/v1/platforms/esp32/Light_PWM.inl`（+33/-3）。

## 证据

### 代码或配置

```text
#define LGFX_LEDCINIT(pin_bl, freq, bits, pwm_channel, invert) lgfx_ledc_init(pin_bl, freq, bits, invert)
static inline bool lgfx_ledc_init(uint8_t pin_bl, uint32_t freq, uint8_t bits, bool invert) {
  const uint32_t off_duty = invert ? (1u << bits) : 0u;
#if defined ( LGFX_LEDC_HAS_PERIMAN )
  if (perimanGetPinBusType(pin_bl) == ESP32_BUS_TYPE_LEDC) {
    ledcWrite(pin_bl, off_duty);
    ledcDetach(pin_bl);
  }
#else
  ledcWrite(pin_bl, off_duty);
  ledcDetach(pin_bl);
#endif
  return ledcAttach(pin_bl, freq, bits);
}
```

### 执行

- 环境：macOS arm64，arduino-cli 1.6.0，Arduino-ESP32 3.3.13；Device Service `dial` profile
  （esp32sim，`peripheral_status=partial`，240x240 GC9A01）。
- 构建（PR head `1fe4e90` 与 base `2df4bfb`，同一 sketch、同一 FQBN）：
  `arduino-cli compile --fqbn esp32:esp32:m5stack_dial --library <M5GFX> --warnings none ...`
  - head：flash 425831 B（32%），RAM 23348 B（7%），exit 0；merged bin 4 MiB，
    SHA-256 `03ece453…440a3d`。
  - base：flash 425779 B（32%），RAM 23348 B（7%），exit 0；merged bin 4 MiB，
    SHA-256 `dd13585d…4694da`。
- 虚拟设备（`runtime=esp32sim`，`device_id=dial`，ready marker `M5GFX_PR475_PROBE_READY`）：
  - head session `5440ac3a2c134864bb9c2e6c4a107eb6`；
  - base session `a6543b7be8404e01a165010e4f576aa1`；
  - 两者均完成创建、烧录、启动、串口采集、帧采集与停止清理。
  - 串口关键行：
    - 初始 `display.init()` 后（base/head 相同）：`freq=44053 duty=255 func_sel=73 bus=10`。
    - head：`init_44100_b128 ok=1 freq=44053 duty=257 func_sel=73 bus=10`；
      `init_20000_b128 ok=1 freq=20000 duty=257 func_sel=73 bus=10`；
      `init_1200_b128 ok=1 freq=1200 duty=257 func_sel=73 bus=10`；
      `init_44100_b0 ok=1 freq=0 duty=0 func_sel=73 bus=10`（duty=0 时 `ledcReadFreq()` 返回 0）；
      `init_44100_restore ok=1 freq=44053 duty=257 func_sel=73 bus=10`。
    - base：同一组重初始化全部 `ok=0`，`freq=44053 duty=257 func_sel=256 bus=10`
      （输出选择被 `lgfx::pinMode()` 改回 `SIG_GPIO_OUT_IDX`，LEDC 未重新连接）。
  - 帧：head `ddfd3b2f…f05533` 为 240x240 蓝底白字自定义文本；base `4bf6fb04…b5832` 全黑。
    对照运行未重初始化的既有 Dial 显示镜像时帧为正常蓝底白字，说明显示路径本身无回归。
- PR CI：`gh pr checks 475` 全部 pass（Arduino 2.0.17/3.1.3/3.3.13/4.0.0、ESP-IDF
  5.1.6/5.4.3/5.5.2/6.0.2、translation unit consistency 等）。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | head/base 在 Arduino-ESP32 3.3.13 下构建通过；PR CI 多版本全绿 |
| device_response | PASS | 虚拟 Dial 串口：base 重初始化 ok=0，head ok=1 且频率/duty 符合预期 |
| data_behavior | PASS | `GPIO.func_out_sel_cfg[9].func_sel`：head 73（LEDC）vs base 256（GPIO）；head 频率随配置变化 |
| visual_or_physical | PARTIAL | head 虚拟帧正常、base 失败重初始化后全黑；真实亮度与瞬态毛刺未测 |
| hardware_validation | NOT RUN | 本机无 M5Dial 实机 |

## 验证边界

- 仿真器不建模真实 PWM 瞬态波形、模拟亮度与人眼观感，detach 前写 off duty 的防毛刺效果只做代码核对，
  需 M5Dial 实机示波器/亮度复验。
- 本机只构建 Arduino-ESP32 3.3.13；其余 Arduino/ESP-IDF 版本组合由 PR CI 覆盖。
- 虚拟设备只运行了 M5Dial 的非 invert 路径；`invert=true` 与 Arduino 1.x/2.x 路径未本地运行。

## 风险与回滚

- 只读复核，未修改上游仓库、未 push 分支、未关闭 PR；对上游无不可逆操作。
- 若后续发现兼容问题，回滚范围为单个 PR commit `1fe4e90`（恢复 `Light_PWM.inl` 原宏定义）。

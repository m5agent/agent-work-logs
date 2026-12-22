# M5GFX #474: M5Dial 背光 PWM GPIO 驱动能力降为 `GPIO_DRIVE_CAP_1` 报告

## 背景

- 来源：`m5stack/M5GFX#474`（作者 ainyan03，英文，OPEN，处理前无 m5agent 回复与 review）。
- 现象或需求：M5Dial（ESP32-S3）背光 PWM 输出 GPIO9 与内部 I2C（SDA G11 / SCL G12）相邻；
  在中间亮度下对 BM8563（`0x51`）的访问偶发 NACK（`m5stack/M5Unified#473`）。作者把 GPIO9
  驱动能力从默认档降到 `GPIO_DRIVE_CAP_1`（10 mA），并在实机与 CI 上验证。
- 目标：只读复核改动正确性、影响面与可验证性；给出可复现证据与限制；只发一条英文回复。

## 结论

- 状态：无阻塞问题（PR 保持 OPEN，未关闭、未 push、未改上游）。
- 关键判断：
  1. diff 范围最小：`construct_common.inl` 把 `make_pwm_light` 改为
     `template <class LightT = lgfx::Light_PWM>`，既有调用点实例化不变；
     `esp32s3_construct.inl` 新增 `Light_M5Dial` 并只替换 `construct_dial` 的构造。
  2. `Light_M5Dial::init` 先调用 `lgfx::Light_PWM::init(brightness)`，失败直接返回 `false`，
     因此不会对非法引脚调用 `gpio_set_drive_capability`；成功后才对 `config().pin_bl`
     设置 `GPIO_DRIVE_CAP_1`。`Panel_Device::init` 每次执行都会调用 `_light->init(0)`，
     重复初始化路径会再次应用；后续 `setBrightness` 不触碰驱动能力。
  3. 调用顺序：`Light_PWM::init` 先 `lgfx::pinMode(pin, output)`，再经 Arduino `ledcAttach`
     或 ESP-IDF `ledc_channel_config` 接到 LEDC，最后 `setBrightness`；本补丁的
     `gpio_set_drive_capability` 位于其后。ESP32-S3 定义了
     `SOC_GPIO_SUPPORT_RTC_INDEPENDENT=1`，IDF 走 `gpio_hal_set_drive_capability` 直接改焊盘
     驱动能力位，不改变引脚功能/路由或 LEDC 配置。
  4. 虚拟 Dial 运行验证：PR head 与父提交分别构建同一最小 sketch，导入 Device Service 的
     `dial` profile（esp32sim）。head 串口输出 `display.init=1 board=12`、
     `drive_cap_err=0 drive_cap=1`；父提交输出相同初始化结果，读取到仿真器建模的默认值
     `drive_cap=0`。两个会话都渲染出相同 240x240 帧（蓝底白字「M5GFX #474 DIAL」）。
     这证明 head 在真实固件执行路径上成功把 GPIO9 驱动能力设为 CAP_1，且显示初始化/绘制无回归；
     父提交的 0 只是仿真器默认建模值，不能当作实机复位默认档。
- 改动范围：`src/board_detect/m5/construct_common.inl`（+2/-1）、
  `src/board_detect/m5/esp32s3_construct.inl`（+13/-1），仅影响 M5Dial 背光构造。

## 证据

### 代码或配置

```text
src/board_detect/m5/construct_common.inl
  template <class LightT = lgfx::Light_PWM>
  lgfx::ILight* make_pwm_light(const pwm_light_desc_t& desc) { auto target = new LightT(); ... }

src/board_detect/m5/esp32s3_construct.inl
  struct Light_M5Dial : public lgfx::Light_PWM {
    bool init(std::uint8_t brightness) override {
      if (!lgfx::Light_PWM::init(brightness)) { return false; }
      (void)gpio_set_drive_capability(static_cast<gpio_num_t>(config().pin_bl), GPIO_DRIVE_CAP_1);
      return true;
    }
  };
  out.light.reset(make_pwm_light<Light_M5Dial>(light_dial));
```

- `gpio_set_drive_capability` 返回值被忽略，但调用前提由 `Light_PWM::init` 的引脚校验保证；
  ESP32-S3 下 GPIO9 为有效输出 GPIO，`GPIO_DRIVE_CAP_1` 为合法档位。
- 未发现其他板卡或公开接口行为变化；`Light_M5Dial` 为命名空间内类型定义，无新增导出符号。

### 执行

- 环境：macOS arm64，arduino-cli 1.6.0，Arduino-ESP32 3.3.13，Node v26.14.0；
  Device Service `dial` profile（esp32sim，`peripheral_status=partial`，240x240 GC9A01）。
- 构建（对照：PR head `5a26ec3` 与父提交 `16ec9f4`，同一 sketch、同一 FQBN）：
  `arduino-cli compile --fqbn esp32:esp32:m5stack_dial --library <M5GFX> --warnings none ...`
  - head：flash 425127 B（32%），RAM 23348 B（7%），exit 0；
    merged bin 4 MiB，SHA-256 `6ff3deb4…d9618`。
  - base：flash 424743 B（32%），RAM 23348 B（7%），exit 0；
    merged bin 4 MiB，SHA-256 `a949053a…1e744`。
- 虚拟设备（Device Service，`runtime=esp32sim`，`device_id=dial`，ready marker
  `M5DIAL_M5GFX_PROBE_READY`）：
  - head session `d74ef8c58dae4d9ebde29fc95b281c37`：running → ready marker → 帧采集 → stop（保留历史）。
  - base session `ed741f3c7d3944f287b3f8e488afdab3`：同样流程。
  - 串口关键行：
    - head：`display.init=1 board=12` / `drive_cap_err=0 drive_cap=1 (expected 1)`
    - base：`display.init=1 board=12` / `drive_cap_err=0 drive_cap=0 (expected 1)`
  - 帧：两者同一 SHA-256 `588710d959ae6957dd0bce6c1367d97d4121e41c9eda9f8d659f8091531f884d`，
    240x240，画面为蓝底与「M5GFX #474 DIAL」。
- Host 测试（PR head）：
  - `test/board_detect/run.sh`：`C++ test programs: 34 passed`。
  - `extras/board_spec`：`node --test test/*.test.js` 238 总 / 233 通过 / 0 失败 / 5 跳过
    （5 个均因缺同级 M5Unified checkout）；`node cli/spec.js check` 通过（66 boards / 93 combinations）。
- PR CI（head `5a26ec3`）：Arduino Build 2.0.17 / 3.1.3、ESP-IDF Build 5.1.6 / 5.4.3 / 6.0.2、
  Board detection host tests、Board specification、SourceCheck 全部 SUCCESS。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | head/base 在 Arduino-ESP32 3.3.13 下均构建通过；PR CI 多版本全绿 |
| transport | NOT RUN | 电气 I2C NACK 不适用虚拟传输模型；实机 I2C 未跑 |
| device_response | PASS | 虚拟 Dial 串口 `gpio_get_drive_capability(GPIO_NUM_9)` 返回 `ESP_OK` 且 cap=1（head） |
| data_behavior | PASS | head/base 对照：仅 head 执行设置并读到 cap=1；显示初始化成功 |
| visual_or_physical | PARTIAL | 虚拟帧渲染正常且 head/base 帧一致；真实亮度观感与 NACK 抑制未实机复验 |
| host_tests | PASS | board_detect 34/34；board_spec 233/0 fail/5 skip；spec check 通过 |
| hardware_validation | NOT RUN | 本机无 M5Dial 实机，未独立测量 NACK 率与亮度 |

## 验证边界

- 仿真器不建模 LEDC 开关边沿串扰、GPIO 驱动强度模拟效果、上下拉与 BM8563 NACK 行为；
  `drive_cap=1` 仅证明配置写入在固件路径生效，不能替代实机 NACK 与亮度测量。
- 作者的 M5Dial 实机数据（CAP_3 ~70 NACK/s、CAP_2 ~0.6–1.1 NACK/s、CAP_1 0 NACK；
  CAP_0 在 brightness=1 不可见；固定曝光亮度检查）仅作引用，本机未复测。
- 跨设备/批次差异、M5DinMeter 等未改动机型的回归未验证；PR 说明 DinMeter 无 NACK 故仅限 Dial。
- 5 个依赖 M5Unified 源码树的 board_spec 测试因本地无同级 checkout 跳过。
- 未对 Arduino-ESP32 2.0.17 / 3.1.3 与 ESP-IDF 各版本本地重建，引用的是 PR CI 结果。

## 风险与回滚

- 未修改上游仓库、未 push、未关闭 PR；仅发布一条英文评论。本机仅创建并停止两条虚拟会话，
  历史保留、虚拟 Flash 已按默认释放。
- 若维护者认为需要：回滚即撤销该 PR 的两处改动，恢复 `make_pwm_light` 非模板版与
  `construct_dial` 的 `lgfx::Light_PWM` 构造；无持久配置或数据迁移。

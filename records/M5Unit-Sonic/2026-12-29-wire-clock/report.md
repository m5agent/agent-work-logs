# 保留 SONIC_I2C 的完整总线频率参数

## 重放

[探针](evidence/WireProbe.ino)放入同名目录，分别针对 [0.0.2](https://github.com/m5stack/M5Unit-Sonic/tree/a484d1658e2cc149920ae1f9f6eaa3cbc1cb0d4a) 和修订构建。板型、工具、版本、串口输出及摘要见[记录](evidence/clock.json)。每次初始化后读 Wire.getClock() 并释放，单独验证总线已经运行的情形。初始化先把 32 位参数存入 8 位字段造成截断，修订后直接传给 Wire。

200000、100000、400000 原来读到 64、160、128，现读到请求值。0 回退到 100000，大于 1000000 时限制为 1000000。已经以 400000 运行的总线再次 begin 保持原值。在没有外接设备的模型上，setClock 返回 false，但缓存值已变为 100000。以上只检查驱动配置。实际波形、传感器应答、布线和错误 263 均未验证。

Linux 另用记录总线对照 13 次参数传递、6 组距离及 1 组 IO。原 getDistance 实现保留。补充的[七组输入](evidence/values.json)中，requestFrom 返回 0、每次 read 返回 -1 时也会输出 4500 mm。不能从这个值判断是否真的到达量程上限。

## 三语 API 核验

[浏览器回读](evidence/browser.json)对比六页内容和 Linux 访客摘要。使用 [M5Unified 0.3.2](https://github.com/m5stack/M5Unified/tree/9aac9ffe76ad186583d9a155dc45bb98e551976c) 原 RTC 方法和寄存器替身。PCF8563 的秒字节、RX8130 的 VBLF 寄存器各遍历 256 值。只写日期时秒字节维持 0x82，写入 15 秒后为 0x15。另检查禁用、无驱动及 PowerHub。未模拟实际掉电或时钟漂移。

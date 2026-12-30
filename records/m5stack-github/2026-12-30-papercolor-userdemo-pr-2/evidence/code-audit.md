# 代码级核对：SPA06 系数解析

源码位置：`main/hal/hal.cpp:178-191`（PR head `3cb3075`）。

SPA06-003 系数从寄存器 0x10 起共 21 字节，读入 `b[0..20]`：

- `b[18]` = 寄存器 0x22 = `c31[11:4]`
- `b[19]` = 寄存器 0x23 = `c31[3:0] << 4 | c40[11:8]`
- `b[20]` = 寄存器 0x24 = `c40[7:0]`

官方 M5Stack M5Unit-ENV `unit_SPA06_data.hpp` `parse_coeffs()`（第 151-152 行）：

```cpp
c.c31 = sign_extend((uint32_t(r[18]) << 4) | (r[19] >> 4), 12);
c.c40 = sign_extend(((uint32_t(r[19]) & 0x0F) << 8) | r[20], 12);
```

Paparazzi `spa06.c` `parse_calib_data()` 使用相同打包。参考链接：

- https://m5stack.github.io/M5Unit-ENV/unit___s_p_a06__data_8hpp_source.html
- https://raw.githubusercontent.com/paparazzi/paparazzi/master/sw/airborne/peripherals/spa06.c

PR head `main/hal/hal.cpp:190-191`：

```cpp
c.c31 = sext12(((b[18] & 0x0F) << 8) | b[19]);
c.c40 = sext12(((b[19] & 0x0F) << 8) | b[20]);
```

`c40` 与官方一致；`c31` 使用了 `b[18]` 的低 4 位和 `b[19]` 全部 8 位，既丢弃
`b[18]` 高 4 位，又把 `b[19]` 重复并入 `c40`，解析结果与数据手册不符。`c31` 进入
`max_spa06_read()` 的 `p_comp += t_sc * (... + p_sc * c31)` 项，会导致 MAX 的气压补偿值错误。

建议修复：

```cpp
c.c31 = sext12(((int32_t)b[18] << 4) | (b[19] >> 4));
```

## 次要观察

`main/hal/hal.cpp:231-244` 的 `max_spa_measure()` 先在轮询循环中等待最多 `wait_ms`，超时后
再执行一次 `vTaskDelay(wait_ms)`；注释说明当前样品 ready 位可能不拉高，因此每次读取会等待约
`2 * wait_ms`（温度约 230 ms、气压约 308 ms），建议改为按已耗时补齐或去掉重复延时。

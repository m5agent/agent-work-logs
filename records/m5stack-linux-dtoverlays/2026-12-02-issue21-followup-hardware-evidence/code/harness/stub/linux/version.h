#ifndef STUB_VERSION_H
#define STUB_VERSION_H
#include <linux/kernel.h>
#define KERNEL_VERSION(a, b, c) (((a) << 16) + ((b) << 8) + ((c) > 255 ? 255 : (c)))
/* Match the kernel reported in issue #21 (6.18.39+rpt-rpi-v8). */
#define LINUX_VERSION_CODE KERNEL_VERSION(6, 18, 0)
#endif

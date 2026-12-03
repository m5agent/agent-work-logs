/* Minimal hosted stand-in for the Linux kernel APIs used by m5ioe1.c.
 * Purpose: run the real driver source (probe + IIO read_raw) on the host.
 * Not a kernel: no locking, integer-only regmap, no sysfs/proc plumbing. */
#ifndef STUB_KERNEL_H
#define STUB_KERNEL_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <errno.h>
#include <unistd.h>

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef int32_t s32;
typedef unsigned int uint;
typedef unsigned long kernel_ulong_t;
typedef long long s64;
typedef unsigned long long u64;
typedef size_t ssize_t_;
typedef long long loff_t;
#define __user
#define __init
#define __exit
#define __iomem
#define THIS_MODULE ((struct module *)0)
#define ARRAY_SIZE(a) (sizeof(a) / sizeof((a)[0]))
#define BIT(n) (1U << (n))
#define GENMASK(h, l) (((~0U) << (l)) & (~0U >> (31 - (h))))
#define NSEC_PER_SEC 1000000000ULL
#define DIV_ROUND_CLOSEST_ULL(x, y) (((x) + (y) / 2) / (y))
#define ERANGE 34

struct module { int unused; };
#define GFP_KERNEL 0
#define ENOTSUPP 524
struct device { const char *init_name; void *driver_data; };
struct device_node { int unused; };
struct mutex { int locked; };          /* no-op: copy semantics not modeled */
struct file { int unused; };
struct inode { int unused; };

#define IS_ERR(p) ((unsigned long)(void *)(p) >= (unsigned long)-4095)
#define ERR_PTR(e) ((void *)(long)(e))
#define PTR_ERR(p) ((long)(p))
#define IS_ERR_OR_NULL(p) (!(p) || IS_ERR(p))

#define dev_info(d, ...) do { printf("[info] "); printf(__VA_ARGS__); } while (0)
#define dev_warn(d, ...) do { printf("[warn] "); printf(__VA_ARGS__); } while (0)
#define dev_err(d, ...) do { printf("[err ] "); printf(__VA_ARGS__); } while (0)
#define dev_dbg(d, ...) do { if (getenv("STUB_DEBUG")) { printf("[dbg ] "); printf(__VA_ARGS__); } } while (0)

static inline void *devm_kzalloc(struct device *d, size_t size, unsigned gfp)
{ (void)d; (void)gfp; return calloc(1, size); }
static inline void mutex_init(struct mutex *m) { m->locked = 0; }
static inline void mutex_destroy(struct mutex *m) { (void)m; }
static inline void mutex_lock(struct mutex *m) { (void)m; }
static inline void mutex_unlock(struct mutex *m) { (void)m; }

static inline void msleep(unsigned int ms) { (void)ms; }
static inline void usleep_range(unsigned long a, unsigned long b) { (void)a; (void)b; }

static inline unsigned long msecs_to_jiffies(unsigned int ms) { return ms; }
extern unsigned long stub_jiffies;
#define jiffies stub_jiffies
static inline int time_before(unsigned long a, unsigned long b) { return a < b; }

static inline int scnprintf(char *buf, size_t size, const char *fmt, ...)
{ (void)buf; (void)size; (void)fmt; return 0; }
static inline ssize_t_ simple_read_from_buffer(void __user *to, size_t n,
					       loff_t *ppos,
					       const void *from, size_t a)
{ (void)to; (void)n; (void)ppos; (void)from; (void)a; return 0; }

#define MODULE_LICENSE(x)
#define MODULE_AUTHOR(x)
#define MODULE_DESCRIPTION(x)
#define MODULE_DEVICE_TABLE(t, n)
#define module_init(x)
#define module_exit(x)
#define subsys_initcall(x)
#define late_initcall(x)
#define of_match_ptr(x) (x)
#define ACPI_PTR(x) (x)
#define pde_data(inode) (NULL)

#endif

/*
 * Host-level harness for bq27220_battery_clear_stuck_fcc() from
 * m5stack/m5stack-linux-dtoverlays PR #22 (head 0f2a619).
 *
 * The function body is extracted verbatim from the patched source
 * (clear_stuck_fcc.inc) and linked against stubs for the kernel/I2C
 * primitives.  This checks trigger boundary, call order and error paths
 * only; it does not exercise a real gauge or the kernel build.
 */
#include <stdio.h>
#include <stdbool.h>
#include <string.h>

#define BQ27220_MAC_RESET 0x0041
#define BQ27XXX_REG_FCC 4
#define BQ27XXX_REG_RC 5

struct device { const char *name; };

struct bq27xxx_device_info {
	struct device *dev;
	int script_fcc;
	int script_rc;
	int script_unseal_ret;
	int script_mac_ret;
	int unseal_calls;
	int mac_calls;
	int mac_cmd;
	int msleep_ms;
	int warn_count;
	int read_calls;
	int read_order[4];
	int unseal_before_mac; /* 1 if unseal happened before MAC write */
};

static struct device fake_dev = { "bq27220-test" };

static int bq27xxx_read(struct bq27xxx_device_info *di, int reg, bool single)
{
	(void)single;
	if (di->read_calls < 4)
		di->read_order[di->read_calls] = reg;
	di->read_calls++;
	if (reg == BQ27XXX_REG_FCC)
		return di->script_fcc;
	if (reg == BQ27XXX_REG_RC)
		return di->script_rc;
	return -22;
}

static int bq27xxx_battery_unseal(struct bq27xxx_device_info *di)
{
	di->unseal_calls++;
	return di->script_unseal_ret;
}

static int bq27220_battery_mac_cmd(struct bq27xxx_device_info *di, int cmd)
{
	di->mac_calls++;
	di->mac_cmd = cmd;
	di->unseal_before_mac = di->unseal_calls > 0;
	return di->script_mac_ret;
}

#define BQ27XXX_MSLEEP(ms) do { di->msleep_ms += (ms); } while (0)
#define dev_warn(dev, fmt, ...) do { di->warn_count++; printf("  [warn] " fmt, ##__VA_ARGS__); } while (0)

#include "clear_stuck_fcc.inc"

struct test_case {
	const char *name;
	int fcc, rc;
	int unseal_ret, mac_ret;
	int want_unseal, want_mac, want_msleep, want_warn;
};

static int failures;

static void run(struct test_case *t)
{
	struct bq27xxx_device_info di;

	memset(&di, 0, sizeof(di));
	di.dev = &fake_dev;
	di.script_fcc = t->fcc;
	di.script_rc = t->rc;
	di.script_unseal_ret = t->unseal_ret;
	di.script_mac_ret = t->mac_ret;

	bq27220_battery_clear_stuck_fcc(&di);

	int ok = di.unseal_calls == t->want_unseal &&
		 di.mac_calls == t->want_mac &&
		 di.msleep_ms == t->want_msleep &&
		 di.warn_count == t->want_warn &&
		 (di.mac_calls == 0 || (di.mac_cmd == BQ27220_MAC_RESET &&
					di.unseal_before_mac));

	printf("%-42s fcc=%6d rc=%6d -> unseal=%d reset=%d msleep=%d warn=%d  %s\n",
	       t->name, t->fcc, t->rc, di.unseal_calls, di.mac_calls,
	       di.msleep_ms, di.warn_count, ok ? "PASS" : "FAIL");
	if (!ok)
		failures++;
}

int main(void)
{
	struct test_case cases[] = {
		/* healthy gauge: never touch it */
		{ "healthy 1350/1350", 1350, 1350, 0, 0, 0, 0, 0, 0 },
		/* observed failure value 0x8546 = 34118 mAh on both */
		{ "stuck 0x8546/0x8546", 0x8546, 0x8546, 0, 0, 1, 1, 2050, 1 },
		/* either register alone triggers */
		{ "stuck FCC only", 0x8546, 1350, 0, 0, 1, 1, 2050, 1 },
		{ "stuck RC only", 1350, 0x8546, 0, 0, 1, 1, 2050, 1 },
		/* boundary: 32767 is still spec-valid, 32768 is not */
		{ "boundary 32767/32767", 32767, 32767, 0, 0, 0, 0, 0, 0 },
		{ "boundary 32768/0", 32768, 0, 0, 0, 1, 1, 2050, 1 },
		/* read error: negative is treated as "do not touch" */
		{ "I2C error -5/-5", -5, -5, 0, 0, 0, 0, 0, 0 },
		{ "one read error -5, RC stuck", -5, 0x8546, 0, 0, 1, 1, 2050, 1 },
		/* unseal rejected: no RESET, no 2 s wait */
		{ "unseal fails", 0x8546, 0x8546, -13, 0, 1, 0, 0, 1 },
		/* RESET rejected: no 2 s wait */
		{ "reset write fails", 0x8546, 0x8546, 0, -5, 1, 1, 50, 1 },
	};
	unsigned int i;

	for (i = 0; i < sizeof(cases) / sizeof(cases[0]); i++)
		run(&cases[i]);

	printf("\n%d/%zu cases passed\n", (int)(sizeof(cases) / sizeof(cases[0])) - failures,
	       sizeof(cases) / sizeof(cases[0]));
	return failures ? 1 : 0;
}

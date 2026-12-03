/*
 * Host-level A/B state-machine harness for the bq27220 probe path.
 *
 * LEFT  (base a3fd3e8): bq27220_battery_read_design_dt() without the new
 *                      clear_stuck_fcc() call.
 * RIGHT (head 0f2a619): same function plus bq27220_battery_clear_stuck_fcc().
 *
 * Both function bodies are extracted verbatim from the two commits; the
 * surrounding kernel/I2C/data-memory behaviour is a model built from the
 * driver source and the hardware log in the PR description:
 *   RESET 0x0041 -> DesignCapacity 3000 (ROM default), FCC/RC no longer
 *   0x8546; program_config() then writes DC 1750 and FCC min(1350, DC)=1350.
 * This is NOT a kernel build and NOT a gauge test.
 */
#include <stdio.h>
#include <errno.h>
#include <stdbool.h>
#include <string.h>

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef unsigned long long u64;

#define BQ27XXX_REG_FCC 4
#define BQ27XXX_REG_RC 5
#define BQ27XXX_REG_DCAP 6
#define BQ27220_MAC_RESET 0x0041
#define BQ27220_FCC_INIT_USE_RECOMMENDED 1350
#define BQ27220_DEFAULT_FCC_MAH 3000

struct device { int dummy; };
static struct device fake_dev;

struct bq27xxx_device_info { struct device *dev; };

static struct {
	int dc, fcc, rc;
	int sealed;
	int reset_calls;
	int unseal_calls;
	int program_calls;
	int msleep_ms;
	int mac_cmd;
} gauge;

static struct {
	const char *name;
	u64 value;
	int is_bool;
} props[8];
static int prop_count;

static void props_reset(void)
{
	prop_count = 0;
}

static void prop_add(const char *name, u64 value)
{
	props[prop_count].name = name;
	props[prop_count].value = value;
	prop_count++;
}

static int prop_find(const char *name, u64 *out)
{
	int i;

	for (i = 0; i < prop_count; i++) {
		if (!strcmp(props[i].name, name)) {
			*out = props[i].value;
			return 0;
		}
	}
	return -2; /* -ENOENT */
}

static int device_property_read_bool(struct device *dev, const char *name)
{
	u64 v;
	(void)dev;
	return prop_find(name, &v) == 0 && v != 0;
}

static int device_property_read_u64(struct device *dev, const char *name,
				    u64 *val)
{
	(void)dev;
	return prop_find(name, val);
}

static int device_property_read_u32(struct device *dev, const char *name,
				    u32 *val)
{
	u64 v;
	int ret = prop_find(name, &v);

	(void)dev;
	if (!ret)
		*val = (u32)v;
	return ret;
}

static u64 div64_u64(u64 a, u64 b) { return a / b; }

#define dev_info(dev, fmt, ...) do { printf("    info: " fmt, ##__VA_ARGS__); } while (0)
#define dev_err(dev, fmt, ...)  do { printf("    err : " fmt, ##__VA_ARGS__); } while (0)
#define dev_warn(dev, fmt, ...) do { printf("    warn: " fmt, ##__VA_ARGS__); } while (0)

static int bq27xxx_read(struct bq27xxx_device_info *di, int reg, bool single)
{
	(void)di; (void)single;
	switch (reg) {
	case BQ27XXX_REG_FCC: return gauge.fcc;
	case BQ27XXX_REG_RC:  return gauge.rc;
	case BQ27XXX_REG_DCAP: return gauge.dc;
	default: return -22;
	}
}

static int bq27xxx_battery_unseal(struct bq27xxx_device_info *di)
{
	(void)di;
	gauge.unseal_calls++;
	gauge.sealed = 0;
	return 0;
}

static int bq27220_battery_mac_cmd(struct bq27xxx_device_info *di, u16 cmd);

/* Model of program_config(): write DC, then FCC=min(1350, DC), seal. */
static int bq27220_battery_program_config(struct bq27xxx_device_info *di,
					  int capacity_mah,
					  int design_voltage_mv,
					  int fixed_edv0_mv,
					  bool external_ntc, bool force)
{
	(void)design_voltage_mv; (void)fixed_edv0_mv;
	(void)external_ntc; (void)force;
	gauge.program_calls++;
	if (capacity_mah > 0) {
		gauge.dc = capacity_mah;
		gauge.fcc = capacity_mah < 1350 ? capacity_mah : 1350;
	}
	gauge.sealed = 1;
	return 0;
}

#define BQ27XXX_MSLEEP(ms) do { gauge.msleep_ms += (ms); } while (0)

static int bq27220_battery_mac_cmd(struct bq27xxx_device_info *di, u16 cmd)
{
	(void)di;
	gauge.mac_cmd = cmd;
	gauge.reset_calls++;
	if (cmd != BQ27220_MAC_RESET)
		return -22;
	/* Full reset: data memory back to ROM defaults. */
	gauge.dc = 3000;
	gauge.fcc = 1350;
	gauge.rc = 0;
	return 0;
}

static int bq27220_battery_nah_to_mah(struct bq27xxx_device_info *di,
				      u64 capacity_nah);

#include "clear_stuck_fcc.inc"

static int bq27220_battery_nah_to_mah(struct bq27xxx_device_info *di,
				      u64 capacity_nah)
{
	u64 capacity_mah;

	if (!capacity_nah)
		return -22;

	capacity_mah = div64_u64(capacity_nah + 500000, 1000000);
	if (capacity_mah > 32767) {
		dev_err(di->dev, "invalid bq27220 design capacity %llu nAh\n",
			capacity_nah);
		return -22;
	}

	return (int)capacity_mah;
}

#ifdef PATCHED
#include "read_dt_patched.inc"
#else
#include "read_dt_base.inc"
#endif

struct scenario {
	const char *name;
	int dc, fcc, rc;
	int with_props;
};

static void run_one(const struct scenario *s)
{
	struct bq27xxx_device_info di;
	bool found = false;

	memset(&gauge, 0, sizeof(gauge));
	gauge.dc = s->dc;
	gauge.fcc = s->fcc;
	gauge.rc = s->rc;
	gauge.sealed = 1;

	props_reset();
	if (s->with_props) {
		prop_add("ti,design-capacity-nanoamp-hours", 1750000000ULL);
		prop_add("ti,design-voltage-microvolt", 3700000);
	}

	di.dev = &fake_dev;
	printf("  [%s]\n", s->name);
	bq27220_battery_read_design_dt(&di, false, &found);
	printf("  %-34s reset=%d program=%d -> DC=%d FCC=%d sealed=%d found=%d %s\n",
	       "", gauge.reset_calls, gauge.program_calls,
	       gauge.dc, gauge.fcc, gauge.sealed, found,
	       (gauge.fcc <= 32767 && gauge.fcc > 0) ? "VALID-FCC" : "INVALID-FCC");
}

int main(void)
{
	struct scenario cases[] = {
		{ "stuck + DC already 1750 (field)", 1750, 0x8546, 0x8546, 1 },
		{ "healthy", 1750, 1350, 1350, 1 },
		{ "stuck + DC 3000 (first boot)", 3000, 0x8546, 0x8546, 1 },
		{ "no capacity/voltage props", 3000, 0x8546, 0x8546, 0 },
	};
	unsigned int i;

	for (i = 0; i < sizeof(cases) / sizeof(cases[0]); i++)
		run_one(&cases[i]);
	return 0;
}

#ifndef STUB_REGMAP_H
#define STUB_REGMAP_H
#include <linux/kernel.h>

struct regmap_config {
	int reg_bits;
	int val_bits;
	unsigned int max_register;
	bool (*readable_reg)(struct device *dev, unsigned int reg);
	bool (*writeable_reg)(struct device *dev, unsigned int reg);
	bool (*volatile_reg)(struct device *dev, unsigned int reg);
	const void *reg_defaults;
	unsigned int num_reg_defaults;
	unsigned int cache_type;
};

enum regcache_type {
	REGCACHE_NONE = 0,
	REGCACHE_RBTREE,
	REGCACHE_FLAT,
};

struct regmap_bus {
	int (*reg_write)(void *context, unsigned int reg, unsigned int val);
	int (*reg_read)(void *context, unsigned int reg, unsigned int *val);
};

struct regmap {
	u8 regs[256];
	unsigned int reads[256];
	unsigned int writes[256];
};

struct regmap *stub_regmap(void);
struct regmap *devm_regmap_init(struct device *dev, void *bus,
				struct i2c_client *client,
				const struct regmap_config *cfg);
int regmap_read(struct regmap *m, unsigned int reg, unsigned int *val);
int regmap_write(struct regmap *m, unsigned int reg, unsigned int val);
int regmap_update_bits(struct regmap *m, unsigned int reg,
		       unsigned int mask, unsigned int val);

/* shortcut used by the stub i2c shim */
struct i2c_client;
#endif

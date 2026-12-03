#ifndef STUB_I2C_H
#define STUB_I2C_H
#include <linux/kernel.h>

struct i2c_client {
	struct device dev;
	const char *name;
	unsigned short addr;
	void *driver_data;          /* set by i2c_set_clientdata */
	struct adapter { int unused; } *adapter;
	const struct i2c_device_id *id;
};

struct i2c_device_id {
	char name[20];
	kernel_ulong_t driver_data;
};

struct of_device_id {
	char compatible[32];
	const void *data;
};

struct acpi_device_id {
	char id[16];
	kernel_ulong_t driver_data;
};

struct i2c_driver {
	struct {
		const char *name;
		const struct of_device_id *of_match_table;
		const struct acpi_device_id *acpi_match_table;
	} driver;
	int (*probe)(struct i2c_client *client);
	void (*remove)(struct i2c_client *client);
	void (*shutdown)(struct i2c_client *client);
	const struct i2c_device_id *id_table;
};

static inline void i2c_set_clientdata(struct i2c_client *c, void *d)
{ c->driver_data = d; }
static inline void *i2c_get_clientdata(const struct i2c_client *c)
{ return c->driver_data; }
static inline int i2c_check_functionality(struct i2c_client *c, u32 f)
{ (void)c; (void)f; return 1; }
static inline int i2c_add_driver(struct i2c_driver *d) { (void)d; return 0; }
static inline void i2c_del_driver(struct i2c_driver *d) { (void)d; }
static inline s32 i2c_smbus_read_byte_data(struct i2c_client *c, u8 r)
{ (void)c; (void)r; return 0; }
static inline s32 i2c_smbus_write_byte_data(struct i2c_client *c, u8 r, u8 v)
{ (void)c; (void)r; (void)v; return 0; }

const struct i2c_device_id *i2c_client_get_device_id(struct i2c_client *c);
#define to_i2c_client(d) ((struct i2c_client *)((char *)(d) - offsetof(struct i2c_client, dev)))
#define I2C_FUNC_SMBUS_BYTE_DATA 0x00000001
#ifndef ENOTSUPP
#define ENOTSUPP 524
#endif
#endif

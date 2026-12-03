/* Hosted harness: compiles the real m5ioe1.c against stub kernel APIs and
 * exercises the probe -> IIO attribute path that issue #21 reports. */
#include <linux/i2c.h>
#include <linux/regmap.h>
#include <linux/gpio/driver.h>
#include <linux/pwm.h>
#include <linux/iio/iio.h>
#include <linux/pinctrl/pinctrl.h>
#include <linux/proc_fs.h>

unsigned long stub_jiffies = 1000;
static struct regmap g_regmap;
static struct iio_dev *g_indio;
static struct pinctrl_dev *g_pctldev;

struct regmap *stub_regmap(void) { return &g_regmap; }

struct regmap *devm_regmap_init(struct device *dev, void *bus,
				struct i2c_client *client,
				const struct regmap_config *cfg)
{ (void)dev; (void)bus; (void)client; (void)cfg; return &g_regmap; }

int regmap_read(struct regmap *m, unsigned int reg, unsigned int *val)
{
	if (!m || reg > 255) return -EIO;
	m->reads[reg]++;
	*val = m->regs[reg];
	return 0;
}

int regmap_write(struct regmap *m, unsigned int reg, unsigned int val)
{
	if (!m || reg > 255) return -EIO;
	m->writes[reg]++;
	m->regs[reg] = (u8)val;
	return 0;
}

int regmap_update_bits(struct regmap *m, unsigned int reg,
		       unsigned int mask, unsigned int val)
{
	if (!m || reg > 255) return -EIO;
	m->writes[reg]++;
	m->regs[reg] = (u8)((m->regs[reg] & ~mask) | (val & mask));
	return 0;
}

struct iio_dev *devm_iio_device_alloc(struct device *dev, size_t sizeof_priv)
{
	struct iio_dev *d = calloc(1, sizeof(*d) + sizeof_priv);
	(void)dev;
	if (d) g_indio = d;
	return d;
}

struct pwm_chip *devm_pwmchip_alloc(struct device *dev, unsigned int npwm,
				    size_t sizeof_priv)
{
	struct pwm_chip *c = calloc(1, sizeof(*c) + sizeof_priv);
	(void)dev;
	if (c) { c->npwm = npwm; c->dev = dev; }
	return c;
}

struct pinctrl_dev *devm_pinctrl_register(struct device *dev,
					  struct pinctrl_desc *desc,
					  void *driver_data)
{
	struct pinctrl_dev *p = calloc(1, sizeof(*p) + sizeof(void *));
	(void)dev; (void)desc;
	if (!p) return ERR_PTR(-ENOMEM);
	*(void **)((char *)p + sizeof(*p)) = driver_data;
	g_pctldev = p;
	return p;
}

const struct i2c_device_id *i2c_client_get_device_id(struct i2c_client *c)
{ return c->id; }

#include DRV

static void seed_regs(void)
{
	memset(&g_regmap, 0, sizeof(g_regmap));
	g_regmap.regs[0x02] = 0x5A;              /* M5IOE1_REV */
	unsigned int vref = getenv("STUB_VREF0") ? 0 : 3388;
	g_regmap.regs[0x27] = vref & 0xFF;       /* REF_VOLT_L */
	g_regmap.regs[0x28] = (vref >> 8) & 0xFF;/* REF_VOLT_H */
	g_regmap.regs[0xB8] = 0x06;              /* HW_VERSION (0x06 per issue) */
	/* ADC data registers hold raw sample 2424 = 0x978 */
	g_regmap.regs[0x16] = 0x78;              /* ADC_D_L: 2424 & 0xff */
	g_regmap.regs[0x17] = 0x09;              /* ADC_D_H: 2424 >> 8 */
}

static int read_attr(struct iio_dev *d, int idx, int *val)
{
	int v2 = 0;
	int rc = m5ioe1_iio_read_raw(d, &m5ioe1_iio_channels[idx], val, &v2,
				     IIO_CHAN_INFO_SCALE);
	if (rc < 0) return rc;
	return v2;
}

static long read_raw_int(struct iio_dev *d, int idx)
{
	int v = -1, v2 = 0;
	int rc = m5ioe1_iio_read_raw(d, &m5ioe1_iio_channels[idx], &v, &v2,
				     IIO_CHAN_INFO_RAW);
	if (rc < 0) return rc;
	return v;
}

static double scale_val(struct iio_dev *d, int idx, int *rc)
{
	int v = 0, v2 = 0;
	*rc = m5ioe1_iio_read_raw(d, &m5ioe1_iio_channels[idx], &v, &v2,
				  IIO_CHAN_INFO_SCALE);
	if (*rc < 0) return -1.0;
	return (double)v / (double)(1 << v2);
}

int main(void)
{
	struct i2c_client client;
	static const struct i2c_device_id id = { "m5ioe1", 0 };
	int rc;
	double before, after, after_vref0;

	seed_regs();
	memset(&client, 0, sizeof(client));
	client.dev.init_name = "1-004f";
	client.name = "m5ioe1-gpio";
	client.addr = 0x4f;
	client.id = &id;

	rc = m5ioe1_probe(&client);
	if (rc) { printf("probe failed: %d\n", rc); return 1; }
	if (!g_indio) { printf("no iio_dev captured\n"); return 1; }

#ifdef PRINT_COPY
	{
		struct m5ioe1_priv *parent = i2c_get_clientdata(&client);
		struct m5ioe1_priv *copy = iio_priv(g_indio);
		printf("PROBE_STATE parent->vref_mv=%u iio_copy->vref_mv=%u\n",
		       parent->vref_mv, copy->vref_mv);
	}
#endif

	before = scale_val(g_indio, 0, &rc);
	printf("in_voltage0_raw            = %ld\n", read_raw_int(g_indio, 0));
	printf("in_voltage0_scale (first)  = %.9f\n", before);
	printf("in_voltage5_raw (VREF)     = %ld\n", read_raw_int(g_indio, 5));
	after = scale_val(g_indio, 0, &rc);
	printf("in_voltage0_scale (after)  = %.9f\n", after);
	printf("vref_chan_info_mask        = 0x%lx\n",
	       (unsigned long)m5ioe1_iio_channels[5].info_mask_separate);
	printf("vref_scale_present         = %d\n",
	       !!(m5ioe1_iio_channels[5].info_mask_separate & BIT(IIO_CHAN_INFO_SCALE)));
	printf("normal_scale_present       = %d\n",
	       !!(m5ioe1_iio_channels[0].info_mask_separate & BIT(IIO_CHAN_INFO_SCALE)));

#ifdef PRINT_COPY
	{
		struct m5ioe1_priv *parent = i2c_get_clientdata(&client);
		struct m5ioe1_priv *copy = iio_priv(g_indio);
		printf("POST_VREF parent->vref_mv=%u iio_copy->vref_mv=%u same_object=%d\n",
		       parent->vref_mv, copy->vref_mv, parent == copy);
	}
#endif

	/* residual hazard: a transient 0 VREF read after the fix */
	seed_regs();
	g_regmap.regs[0x27] = 0; g_regmap.regs[0x28] = 0;
	(void)read_raw_int(g_indio, 5);
	after_vref0 = scale_val(g_indio, 0, &rc);
	printf("scale after zero-VREF raw  = %.9f\n", after_vref0);

	printf("RESULT before=%.9f after=%.9f\n", before, after);
	return 0;
}

/* pinctrl generic helpers referenced by the ops tables */
int pinconf_generic_dt_node_to_map_pin(struct pinctrl_dev *pctldev,
				       struct device_node *np,
				       struct pinctrl_map **map,
				       unsigned *num_maps)
{ (void)pctldev; (void)np; (void)map; (void)num_maps; return -ENOTSUPP; }
void pinconf_generic_dt_free_map(struct pinctrl_dev *pctldev,
				 struct pinctrl_map *map, int num_maps)
{ (void)pctldev; (void)map; (void)num_maps; }

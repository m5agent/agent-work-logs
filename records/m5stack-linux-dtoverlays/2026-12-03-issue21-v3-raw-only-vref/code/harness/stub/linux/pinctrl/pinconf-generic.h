#ifndef STUB_PINCONF_GENERIC_H
#define STUB_PINCONF_GENERIC_H
#include <linux/kernel.h>
enum pin_config_param {
	PIN_CONFIG_BIAS_DISABLE = 1,
	PIN_CONFIG_BIAS_PULL_UP,
	PIN_CONFIG_BIAS_PULL_DOWN,
	PIN_CONFIG_DRIVE_PUSH_PULL,
	PIN_CONFIG_DRIVE_OPEN_DRAIN,
};
static inline enum pin_config_param pinconf_to_config_param(unsigned long c)
{ return (enum pin_config_param)(c & 0xff); }
static inline u32 pinconf_to_config_argument(unsigned long c)
{ return (u32)(c >> 8); }
static inline unsigned long pinconf_to_config_packed(enum pin_config_param p, u32 a)
{ return (unsigned long)((p & 0xff) | (a << 8)); }
int pinconf_generic_dt_node_to_map_pin(struct pinctrl_dev *pctldev,
				       struct device_node *np,
				       struct pinctrl_map **map,
				       unsigned *num_maps);
void pinconf_generic_dt_free_map(struct pinctrl_dev *pctldev,
				 struct pinctrl_map *map, int num_maps);
#endif

#ifndef STUB_PINCTRL_H
#define STUB_PINCTRL_H
#include <linux/kernel.h>

struct pinctrl_dev { int unused; };
struct pinctrl_map;
struct pinctrl_pin_desc { unsigned number; const char *name; };
struct pinctrl_ops {
	int (*get_groups_count)(struct pinctrl_dev *);
	const char *(*get_group_name)(struct pinctrl_dev *, unsigned);
	int (*get_group_pins)(struct pinctrl_dev *, unsigned,
			      const unsigned **, unsigned *);
	int (*dt_node_to_map)(struct pinctrl_dev *, struct device_node *,
			      struct pinctrl_map **, unsigned *);
	void (*dt_free_map)(struct pinctrl_dev *, struct pinctrl_map *, int);
};
#define PINCTRL_PIN(a, b) { .number = (a), .name = (b) }

struct pinmux_ops {
	int (*get_functions_count)(struct pinctrl_dev *);
	const char *(*get_function_name)(struct pinctrl_dev *, unsigned);
	int (*get_function_groups)(struct pinctrl_dev *, unsigned,
				   const char * const **, unsigned * const);
	int (*request)(struct pinctrl_dev *, unsigned);
	int (*free)(struct pinctrl_dev *, unsigned);
	int (*set_mux)(struct pinctrl_dev *, unsigned, unsigned);
};
struct pinconf_ops {
	int (*pin_config_get)(struct pinctrl_dev *, unsigned, unsigned long *);
	int (*pin_config_set)(struct pinctrl_dev *, unsigned, unsigned long *,
			      unsigned);
	bool is_generic;
};
struct pinctrl_desc {
	const char *name;
	const struct pinctrl_pin_desc *pins;
	unsigned int npins;
	const struct pinctrl_ops *pctlops;
	const struct pinmux_ops *pmxops;
	const struct pinconf_ops *confops;
	struct module *owner;
};

struct pinctrl_dev *devm_pinctrl_register(struct device *dev,
					  struct pinctrl_desc *desc,
					  void *driver_data);
static inline void *pinctrl_dev_get_drvdata(struct pinctrl_dev *p)
{ return *(void **)((char *)p + sizeof(struct pinctrl_dev)); }
#endif

#ifndef STUB_GPIO_H
#define STUB_GPIO_H
#include <linux/kernel.h>

struct gpio_chip {
	const char *label;
	struct module *owner;
	struct device *parent;
	int (*get_direction)(struct gpio_chip *, unsigned);
	int (*direction_input)(struct gpio_chip *, unsigned);
	int (*direction_output)(struct gpio_chip *, unsigned, int);
	int (*get)(struct gpio_chip *, unsigned);
	int (*set)(struct gpio_chip *, unsigned, int);
	int (*set_config)(struct gpio_chip *, unsigned, unsigned long);
	int (*to_irq)(struct gpio_chip *, unsigned);
	unsigned ngpio;
	int base;
	bool can_sleep;
	void *drvdata;
};

struct gpio_desc { int gpio; };
#define GPIO_LINE_DIRECTION_IN 1
#define GPIO_LINE_DIRECTION_OUT 0
#define GPIOD_OUT_HIGH 1
#define GPIOD_OUT_LOW 0

static inline void *gpiochip_get_data(struct gpio_chip *c) { return c->drvdata; }
static inline int devm_gpiochip_add_data(struct device *d, struct gpio_chip *c,
					 void *data)
{ (void)d; c->drvdata = data; return 0; }
static inline struct gpio_desc *devm_gpiod_get_optional(struct device *d,
							const char *n, int f)
{ (void)d; (void)n; (void)f; return NULL; }
static inline int desc_to_gpio(const struct gpio_desc *g) { return g->gpio; }
static inline void gpiod_set_value(struct gpio_desc *g, int v)
{ (void)g; (void)v; }
#endif

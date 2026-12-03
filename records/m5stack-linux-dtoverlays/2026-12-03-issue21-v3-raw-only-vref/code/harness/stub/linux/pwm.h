#ifndef STUB_PWM_H
#define STUB_PWM_H
#include <linux/kernel.h>

struct pwm_device { unsigned hwpwm; };
enum pwm_polarity { PWM_POLARITY_NORMAL = 0, PWM_POLARITY_INVERSED = 1 };
struct pwm_state { u64 period; u64 duty_cycle; enum pwm_polarity polarity; bool enabled; };
struct pwm_chip {
	struct device *dev;
	const struct pwm_ops *ops;
	unsigned int npwm;
	void *drvdata;
	char priv_tail[];   /* stands in for the trailing driver-private area */
};
struct pwm_ops {
	int (*apply)(struct pwm_chip *, struct pwm_device *,
		     const struct pwm_state *);
};

struct pwm_chip *devm_pwmchip_alloc(struct device *dev, unsigned int npwm,
				    size_t sizeof_priv);
static inline void pwmchip_set_drvdata(struct pwm_chip *c, void *d)
{ c->drvdata = d; }
static inline void *pwmchip_get_drvdata(struct pwm_chip *c) { return c->drvdata; }
static inline int devm_pwmchip_add(struct device *d, struct pwm_chip *c)
{ (void)d; (void)c; return 0; }
#endif

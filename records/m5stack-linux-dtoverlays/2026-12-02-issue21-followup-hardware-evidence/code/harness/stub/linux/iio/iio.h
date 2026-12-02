#ifndef STUB_IIO_H
#define STUB_IIO_H
#include <linux/kernel.h>

enum iio_chan_type { IIO_VOLTAGE = 0, IIO_TEMP = 1 };
enum iio_chan_info_mask {
	IIO_CHAN_INFO_RAW = 0,
	IIO_CHAN_INFO_SCALE = 1,
};
#define IIO_VAL_INT 1
#define IIO_VAL_FRACTIONAL_LOG2 4
#define INDIO_DIRECT_MODE 0x01

struct iio_chan_spec {
	enum iio_chan_type type;
	int indexed;
	int channel;
	long info_mask_separate;
	const char *datasheet_name;
};

struct iio_info {
	int (*read_raw)(struct iio_dev *, struct iio_chan_spec const *,
			int *, int *, long);
};

struct iio_dev {
	const char *name;
	int modes;
	const struct iio_info *info;
	const struct iio_chan_spec *channels;
	int num_channels;
	/* driver-private area follows this struct, like the kernel */
	char priv[];
};

struct iio_dev *devm_iio_device_alloc(struct device *dev, size_t sizeof_priv);
static inline void *iio_priv(const struct iio_dev *d)
{ return (void *)((char *)d + sizeof(struct iio_dev)); }
static inline int devm_iio_device_register(struct device *d, struct iio_dev *i)
{ (void)d; (void)i; return 0; }
#endif

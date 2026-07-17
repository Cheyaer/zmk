/* input_mx8650.h */

#ifndef ZEPHYR_DRIVERS_INPUT_INPUT_MX8650_H_
#define ZEPHYR_DRIVERS_INPUT_INPUT_MX8650_H_

#include <zephyr/device.h>
#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>

#include "mx8650_bitbang.h"
#include "mx8650_motion.h"

struct mx8650_config {
    struct gpio_dt_spec motswk;
    struct gpio_dt_spec sdio;
    struct gpio_dt_spec irq;
    uint16_t poll_interval_ms;
    uint16_t cpi;
};

struct mx8650_data {
    const struct device *dev;

    struct mx8650_bb bb;

    struct k_work work;
    struct k_timer timer;

    struct gpio_callback irq_cb;

    struct mx8650_motion motion;
};

#endif /* ZEPHYR_DRIVERS_INPUT_INPUT_MX8650_H_ */

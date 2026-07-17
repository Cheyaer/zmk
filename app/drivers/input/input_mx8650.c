/* input_mx8650.c */

#define DT_DRV_COMPAT zmk_mx8650

#include <errno.h>
#include <limits.h>

#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/input/input.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include "input_mx8650.h"
#include "mx8650_regs.h"

LOG_MODULE_REGISTER(input_mx8650, CONFIG_INPUT_LOG_LEVEL);

static int mx8650_report_motion(const struct device *dev, struct mx8650_motion *motion) {
    int err;

    if (!mx8650_motion_available(motion)) {
        return 0;
    }

    if (mx8650_motion_overflow(motion)) {
        mx8650_motion_limit(motion, INT8_MAX);
    }

    mx8650_motion_apply_deadzone(motion, CONFIG_INPUT_MX8650_DEADZONE);

    if (!mx8650_motion_has_delta(motion)) {
        return 0;
    }

    if (motion->dx != 0) {
        err = input_report_rel(dev, INPUT_REL_X, motion->dx, motion->dy == 0, K_NO_WAIT);
        if (err) {
            return err;
        }
    }

    if (motion->dy != 0) {
        err = input_report_rel(dev, INPUT_REL_Y, motion->dy, true, K_NO_WAIT);
        if (err) {
            return err;
        }
    }

    return 0;
}

static void mx8650_work_handler(struct k_work *work) {
    struct mx8650_data *data = CONTAINER_OF(work, struct mx8650_data, work);
    int err;

    err = mx8650_motion_read(&data->bb, &data->motion);
    if (err) {
        LOG_DBG("motion read failed: %d", err);
        return;
    }

    err = mx8650_report_motion(data->dev, &data->motion);
    if (err) {
        LOG_DBG("input report failed: %d", err);
    }
}

static void mx8650_timer_handler(struct k_timer *timer) {
    struct mx8650_data *data = CONTAINER_OF(timer, struct mx8650_data, timer);

    k_work_submit(&data->work);
}

static void mx8650_irq_handler(const struct device *port, struct gpio_callback *cb, uint32_t pins) {
    struct mx8650_data *data = CONTAINER_OF(cb, struct mx8650_data, irq_cb);

    ARG_UNUSED(port);
    ARG_UNUSED(pins);

    k_work_submit(&data->work);
}

static int mx8650_irq_init(const struct device *dev) {
    const struct mx8650_config *cfg = dev->config;
    struct mx8650_data *data = dev->data;
    int err;

    if (cfg->irq.port == NULL) {
        return 0;
    }

    if (!gpio_is_ready_dt(&cfg->irq)) {
        return -ENODEV;
    }

    err = gpio_pin_configure_dt(&cfg->irq, GPIO_INPUT);
    if (err) {
        return err;
    }

    gpio_init_callback(&data->irq_cb, mx8650_irq_handler, BIT(cfg->irq.pin));

    err = gpio_add_callback(cfg->irq.port, &data->irq_cb);
    if (err) {
        return err;
    }

    return gpio_pin_interrupt_configure_dt(&cfg->irq, GPIO_INT_EDGE_TO_ACTIVE);
}

static int mx8650_init(const struct device *dev) {
    const struct mx8650_config *cfg = dev->config;
    struct mx8650_data *data = dev->data;
    int err;

    data->dev = dev;
    data->bb.motswk = cfg->motswk;
    data->bb.sdio = cfg->sdio;

    k_msleep(50);

    err = mx8650_motion_init(&data->bb);
    if (err) {
        LOG_ERR("MX8650 init failed: %d", err);
        return err;
    }

    err = mx8650_motion_set_cpi(&data->bb, cfg->cpi);
    if (err) {
        LOG_WRN("CPI configuration skipped: %d", err);
    }

    k_work_init(&data->work, mx8650_work_handler);
    k_timer_init(&data->timer, mx8650_timer_handler, NULL);

    err = mx8650_irq_init(dev);
    if (err) {
        LOG_WRN("IRQ disabled: %d", err);
    }

    k_timer_start(&data->timer, K_MSEC(cfg->poll_interval_ms), K_MSEC(cfg->poll_interval_ms));
    k_work_submit(&data->work);

    LOG_INF("MX8650 input driver initialized");

    return 0;
}

#define MX8650_INIT(inst)                                                                         \
    static struct mx8650_data mx8650_data_##inst;                                                 \
    static const struct mx8650_config mx8650_config_##inst = {                                    \
        .motswk = GPIO_DT_SPEC_INST_GET(inst, motswk_gpios),                                      \
        .sdio = GPIO_DT_SPEC_INST_GET(inst, sdio_gpios),                                          \
        .irq = GPIO_DT_SPEC_INST_GET_OR(inst, irq_gpios, {0}),                                    \
        .poll_interval_ms = DT_INST_PROP_OR(inst, poll_interval_ms,                               \
                                            CONFIG_INPUT_MX8650_POLL_INTERVAL_MS),                \
        .cpi = DT_INST_PROP_OR(inst, cpi, 800),                                                   \
    };                                                                                            \
    DEVICE_DT_INST_DEFINE(inst, mx8650_init, NULL, &mx8650_data_##inst,                           \
                          &mx8650_config_##inst, POST_KERNEL, CONFIG_INPUT_INIT_PRIORITY, NULL);

DT_INST_FOREACH_STATUS_OKAY(MX8650_INIT)

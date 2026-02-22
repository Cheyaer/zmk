/*
 * MX86xx / ADNS-2610 Optical Trackball Sensor Driver
 * For ZMK (Zephyr-based Mechanical Keyboard firmware)
 * 
 * References: MX8650/ADNS-2610 datasheets
 * Register protocol: SPI, MSB first, 8-bit words
 * Motion data: DX, DY signed 8-bit or 16-bit (depending on config)
 */

#include <zephyr/device.h>
#include <zephyr/drivers/spi.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include <zephyr/logging/log.h>
#include <zephyr/input/input.h>
#include <zephyr/dt-bindings/input/input-event-codes.h>
#include <zmk/events/layer_state_changed.h>
#include <zmk/event_manager.h>

LOG_MODULE_REGISTER(mx8650, LOG_LEVEL_INF);

/* Register addresses (ADNS-2610 compatible) */
#define MX8650_REG_PRODUCT       0x00
#define MX8650_REG_REVISION      0x01
#define MX8650_REG_MOTION        0x02
#define MX8650_REG_DELTA_X       0x03
#define MX8650_REG_DELTA_Y       0x04
#define MX8650_REG_SQUAL         0x05
#define MX8650_REG_CONFIG        0x0A
#define MX8650_REG_POWER_DOWN    0x3B
#define MX8650_REG_RESET         0x3A

/* Motion reg bits */
#define MX8650_MOTION_BIT (1 << 7)

/* Scroll layer ID (matches keymap LAYER_SCROLL = 1) */
#define MX8650_SCROLL_LAYER 1

/* Default initialization priority: after INPUT, before normal devices */
#ifndef CONFIG_MX8650_INIT_PRIORITY
#define CONFIG_MX8650_INIT_PRIORITY 70
#endif

struct mx8650_config {
    struct spi_dt_spec spi;
    struct gpio_dt_spec irq_gpio;
};

struct mx8650_data {
    const struct device *dev;
    struct k_work irq_work;
    struct gpio_callback irq_cb;
    int16_t x, y;
    /* Scroll mode: 0 = normal cursor movement, 1 = scroll */
    uint8_t scroll_mode;
};

/* Global scroll mode flag */
static uint8_t mx8650_scroll_mode = 0;

/* Layer state event handler */
static int mx8650_layer_listener(const zm_event_t *eh) {
    const struct layer_state_changed *ev = as_layer_state_changed(eh);
    
    if (ev->layer == MX8650_SCROLL_LAYER) {
        mx8650_scroll_mode = ev->state;
        LOG_INF(\"MX8650 Scroll mode: %s (layer %u state %u)\", 
                ev->state ? \"ON\" : \"OFF\", ev->layer, ev->state);
    }
    
    return 0;
}

ZMK_LISTENER(mx8650_layer, mx8650_layer_listener);
ZMK_SUBSCRIPTION(mx8650_layer, layer_state_changed);

static int mx8650_read_reg(const struct device *dev, uint8_t reg, uint8_t *value) {
    const struct mx8650_config *cfg = dev->config;
    uint8_t addr = reg & 0x7F; /* Read operation bit 7 = 0 */
    uint8_t rx[2] = {0};
    uint8_t tx[2] = {addr, 0};
    
    const struct spi_buf tx_buf = {.buf = tx, .len = sizeof(tx)};
    const struct spi_buf rx_buf = {.buf = rx, .len = sizeof(rx)};
    const struct spi_buf_set tx_set = {.buffers = &tx_buf, .count = 1};
    const struct spi_buf_set rx_set = {.buffers = &rx_buf, .count = 1};
    
    int rc = spi_transceive_dt(&cfg->spi, &tx_set, &rx_set);
    if (rc != 0) {
        LOG_ERR(\"MX8650 SPI read failed: %d\", rc);
        return rc;
    }
    
    *value = rx[1];
    return 0;
}

static int mx8650_write_reg(const struct device *dev, uint8_t reg, uint8_t value) {
    const struct mx8650_config *cfg = dev->config;
    uint8_t addr = reg | 0x80; /* Write operation bit 7 = 1 */
    uint8_t tx[2] = {addr, value};
    
    const struct spi_buf tx_buf = {.buf = tx, .len = sizeof(tx)};
    const struct spi_buf_set tx_set = {.buffers = &tx_buf, .count = 1};
    
    int rc = spi_transceive_dt(&cfg->spi, &tx_set, NULL);
    if (rc != 0) {
        LOG_ERR(\"MX8650 SPI write failed: %d\", rc);
        return rc;
    }
    
    return 0;
}

static void mx8650_irq_work_handler(struct k_work *work) {
    struct mx8650_data *data = CONTAINER_OF(work, struct mx8650_data, irq_work);
    const struct device *dev = data->dev;
    
    uint8_t motion = 0, dx = 0, dy = 0;
    int rc = 0;
    
    /* Read motion register */
    rc = mx8650_read_reg(dev, MX8650_REG_MOTION, &motion);
    if (rc != 0) {
        LOG_ERR(\"Failed to read motion register\");
        return;
    }
    
    if (motion & MX8650_MOTION_BIT) {
        /* Motion detected, read DX and DY */
        rc = mx8650_read_reg(dev, MX8650_REG_DELTA_X, &dx);
        if (rc != 0) {
            LOG_ERR(\"Failed to read DX\");
            return;
        }
        
        rc = mx8650_read_reg(dev, MX8650_REG_DELTA_Y, &dy);
        if (rc != 0) {
            LOG_ERR(\"Failed to read DY\");
            return;
        }
        
        /* Convert to signed 8-bit */
        data->x = (int8_t)dx;
        data->y = (int8_t)dy;
        
        LOG_DBG(\"Motion detected: DX=%d, DY=%d\", data->x, data->y);
        
        /* Report input event: scroll or cursor movement */
        if (mx8650_scroll_mode) {
            /* Scroll mode: report vertical and horizontal scroll events */
            input_report_rel(dev, REL_WHEEL, -data->y);  /* Y axis -> scroll wheel */
            input_report_rel(dev, REL_HWHEEL, data->x);  /* X axis -> horizontal scroll */
            LOG_DBG(\"Scroll: V=%d, H=%d\", -data->y, data->x);
        } else {
            /* Normal cursor mode: report relative mouse movement */
            input_report_rel(dev, REL_X, data->x);
            input_report_rel(dev, REL_Y, data->y);
            LOG_DBG(\"cursor: X=%d, Y=%d\", data->x, data->y);
        }
        
        input_sync(dev);
    }
}

static void mx8650_irq_callback(const struct device *port, struct gpio_callback *cb,
                                 gpio_port_pins_t pins) {
    struct mx8650_data *data = CONTAINER_OF(cb, struct mx8650_data, irq_cb);
    k_work_submit(&data->irq_work);
}

static int mx8650_init(const struct device *dev) {
    const struct mx8650_config *cfg = dev->config;
    struct mx8650_data *data = dev->data;
    int rc = 0;
    uint8_t product_id = 0;
    
    data->dev = dev;
    data->scroll_mode = 0;
    k_work_init(&data->irq_work, mx8650_irq_work_handler);
    
    /* Verify SPI bus is available */
    if (!spi_is_ready_dt(&cfg->spi)) {
        LOG_ERR(\"SPI device not ready\");
        return -ENODEV;
    }
    
    /* Verify GPIO is available */
    if (!gpio_is_ready_dt(&cfg->irq_gpio)) {
        LOG_ERR(\"GPIO device not ready\");
        return -ENODEV;
    }
    
    /* Configure interrupt GPIO */
    rc = gpio_pin_configure_dt(&cfg->irq_gpio, GPIO_INPUT);
    if (rc != 0) {
        LOG_ERR(\"GPIO configure failed: %d\", rc);
        return rc;
    }
    
    /* Initialize interrupt callback */
    gpio_init_callback(&data->irq_cb, mx8650_irq_callback, BIT(cfg->irq_gpio.pin));
    rc = gpio_add_callback_dt(&cfg->irq_gpio, &data->irq_cb);
    if (rc != 0) {
        LOG_ERR(\"GPIO callback add failed: %d\", rc);
        return rc;
    }
    
    /* Enable interrupt on FALLING edge */
    rc = gpio_pin_interrupt_configure_dt(&cfg->irq_gpio, GPIO_INT_EDGE_FALLING);
    if (rc != 0) {
        LOG_ERR(\"GPIO interrupt configure failed: %d\", rc);
        return rc;
    }
    
    /* Verify sensor by reading product ID */
    rc = mx8650_read_reg(dev, MX8650_REG_PRODUCT, &product_id);
    if (rc != 0) {
        LOG_ERR(\"Failed to read product ID: %d\", rc);
        return rc;
    }
    
    LOG_INF(\"MX8650 initialized, Product ID: 0x%02X\", product_id);
    
    return 0;
}

static const struct input_device_api mx8650_api = {};

#define DT_INST_FOREACH_STATUS_OKAY(fn) \
    COND_CODE_1(DT_NODE_EXISTS(DT_INST(0, mx_mx8650)), \
                (fn(0)), ())

#define MX8650_INIT(inst) \
    static const struct mx8650_config mx8650_config_##inst = { \
        .spi = SPI_DT_SPEC_INST_GET(inst, SPI_OP_MODE_MASTER | SPI_TRANSFER_MSB, 0), \
        .irq_gpio = GPIO_DT_SPEC_INST_GET(inst, int_gpios), \
    }; \
    \
    static struct mx8650_data mx8650_data_##inst = {}; \
    \
    DEVICE_DT_INST_DEFINE(inst, mx8650_init, NULL, \
                          &mx8650_data_##inst, \
                          &mx8650_config_##inst, \
                          POST_KERNEL, \
                          CONFIG_MX8650_INIT_PRIORITY, \
                          &mx8650_api);

DT_INST_FOREACH_STATUS_OKAY(MX8650_INIT)

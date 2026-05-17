#define DT_DRV_COMPAT zmk_mx8650

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/input/input.h>
#include <zephyr/logging/log.h>
#include <stdlib.h>
#include <zephyr/sys/util.h>

LOG_MODULE_REGISTER(mx8650, LOG_LEVEL_DBG);

/* -------------------------------------------------------------------------- */
/* Registers                                                                  */
/* -------------------------------------------------------------------------- */

#define MX8650_REG_PID1        0x00
#define MX8650_REG_PID2        0x01
#define MX8650_REG_STATUS      0x02
#define MX8650_REG_DELTA_X     0x03
#define MX8650_REG_DELTA_Y     0x04

/* -------------------------------------------------------------------------- */
#define MOVE_DEADZONE              3      
#define MX8650_DELAY_US            2
#define MX8650_POLL_INTERVAL_MS   20

/* -------------------------------------------------------------------------- */

struct mx8650_config {
    struct gpio_dt_spec sdio_gpio;
    struct gpio_dt_spec sclk_gpio;
};

struct mx8650_data {
    const struct device *dev;
    struct k_timer timer;
    struct k_work work;
};

/* -------------------------------------------------------------------------- */
/* GPIO Helpers                                                               */
/* -------------------------------------------------------------------------- */

static inline void mx8650_delay(void)
{
    k_busy_wait(MX8650_DELAY_US);
}

static inline void mx8650_clk_hi(
    const struct mx8650_config *cfg)
{
    gpio_pin_set_dt(&cfg->sclk_gpio, 1);
}

static inline void mx8650_clk_lo(
    const struct mx8650_config *cfg)
{
    gpio_pin_set_dt(&cfg->sclk_gpio, 0);
}

static inline void mx8650_sdio_output(
    const struct mx8650_config *cfg)
{
    gpio_pin_configure_dt(
        &cfg->sdio_gpio,
        GPIO_OUTPUT
    );
}

static inline void mx8650_sdio_input(
    const struct mx8650_config *cfg)
{
    /*
     * MX8650 requires controller Hi-Z
     * after address phase.
     *
     * Use INPUT mode instead of
     * GPIO_DISCONNECTED because
     * nRF52 may disable input buffer.
     */
    gpio_pin_configure_dt(
        &cfg->sdio_gpio,
        GPIO_INPUT);
}

static inline void mx8650_sdio_write(
    const struct mx8650_config *cfg,
    int value)
{
    gpio_pin_set_dt(
        &cfg->sdio_gpio,
        value
    );
}

static inline int mx8650_sdio_read(
    const struct mx8650_config *cfg)
{
    return gpio_pin_get_dt(
        &cfg->sdio_gpio
    );
}

/* -------------------------------------------------------------------------- */
/* Write Register                                                             */
/* -------------------------------------------------------------------------- */

static void mx8650_write_reg(const struct device *dev,
                             uint8_t reg,
                             uint8_t data)
{
    const struct mx8650_config *config = dev->config;

    uint8_t addr = reg | 0x80;

    gpio_pin_set_dt(&config->sclk_gpio, 1);

    gpio_pin_configure_dt(&config->sdio_gpio, GPIO_OUTPUT);

    /* address */
    for (int i = 7; i >= 0; i--) {

        mx8650_clk_lo(config);

        gpio_pin_set_dt(&config->sdio_gpio,
                        (addr >> i) & 1);

        mx8650_delay();

        mx8650_clk_hi(config);

        mx8650_delay();
    }

    /* data */
    for (int i = 7; i >= 0; i--) {

        mx8650_clk_lo(config);

        gpio_pin_set_dt(&config->sdio_gpio,
                        (data >> i) & 1);

        mx8650_delay();

        mx8650_clk_hi(config);

        mx8650_delay();
    }

    /* release bus */
    gpio_pin_configure_dt(&config->sdio_gpio, GPIO_INPUT);
}

/* -------------------------------------------------------------------------- */
/* Read Register                                                              */
/* -------------------------------------------------------------------------- */

static uint8_t mx8650_read_reg(const struct device *dev, uint8_t reg)
{
    const struct mx8650_config *config = dev->config;
    uint8_t addr = reg & 0x7F;
    uint8_t val = 0;

    /* idle high */
    gpio_pin_set_dt(&config->sclk_gpio, 1);

    /* SDIO output */
    gpio_pin_configure_dt(&config->sdio_gpio, GPIO_OUTPUT);

    /* address write */
    for (int i = 7; i >= 0; i--) {

        /* falling edge */
        mx8650_clk_lo(config);

        /* controller changes data on falling edge */
        gpio_pin_set_dt(&config->sdio_gpio, (addr >> i) & 1);

        mx8650_delay();

        /* rising edge */
        mx8650_clk_hi(config);

    }

    /*
     * IMPORTANT:
     * controller must release SDIO
     * AFTER last address bit
     */
    gpio_pin_configure_dt(&config->sdio_gpio, GPIO_INPUT);

    mx8650_delay();

    /* data read */
    int bit = 0;
    for (int i = 7; i >= 0; i--) {

        /* falling edge */
        mx8650_clk_lo(config);

         /* sensor updates data on falling edge */
        mx8650_delay();

        /* rising edge */
        mx8650_clk_hi(config);

        /* controller samples data on rising edge */
        mx8650_delay();

        bit = gpio_pin_get_dt(&config->sdio_gpio);

        val |= (bit << i);

        mx8650_delay();

    }

    return val;
}

/* -------------------------------------------------------------------------- */
/* Poll                                                                       */
/* -------------------------------------------------------------------------- */

static void mx8650_poll_work_handler(
    struct k_work *work)
{
    struct mx8650_data *data =
        CONTAINER_OF(
            work,
            struct mx8650_data,
            work
        );

    const struct device *dev = data->dev;

    uint8_t status =
        mx8650_read_reg(
            dev,
            MX8650_REG_STATUS
        );

    // LOG_DBG("status=0x%02x", status);

    /*
     * BIT7 = motion detected
     */
    if (!(status & BIT(7))) {
        return;
    }

    int8_t dx =
        (int8_t)mx8650_read_reg(
            dev,
            MX8650_REG_DELTA_X
        );

    int8_t dy =
        (int8_t)mx8650_read_reg(
            dev,
            MX8650_REG_DELTA_Y
        );

    bool sendDx = (abs(dx) > MOVE_DEADZONE);
    bool sendDy = (abs(dy) > MOVE_DEADZONE);
    if (sendDx || sendDy) {
        LOG_DBG("dx=%d dy=%d", dx, dy);
    }

    if (sendDx) {
        input_report_rel(
            dev,
            INPUT_REL_X,
            dx,
            !sendDy,
            K_NO_WAIT
        );
    }
    if(sendDy) {
        input_report_rel(
            dev,
            INPUT_REL_Y,
            dy,
            true,
            K_NO_WAIT
        );
    }
}

static void mx8650_timer_handler(
    struct k_timer *timer)
{
    struct mx8650_data *data =
        CONTAINER_OF(
            timer,
            struct mx8650_data,
            timer
        );

    k_work_submit(
        &data->work
    );
}

/* -------------------------------------------------------------------------- */
/* Init                                                                       */
/* -------------------------------------------------------------------------- */

static int mx8650_init(
    const struct device *dev)
{
    const struct mx8650_config *cfg =
        dev->config;

    struct mx8650_data *data =
        dev->data;

    LOG_INF(
        "MX8650: Initializing driver instance %p",
        dev
    );

    data->dev = dev;

    if (!gpio_is_ready_dt(&cfg->sdio_gpio) ||
        !gpio_is_ready_dt(&cfg->sclk_gpio)) {

        LOG_ERR("GPIO not ready");

        return -ENODEV;
    }

    /*
     * idle clock = HIGH
     */
    gpio_pin_configure_dt(
        &cfg->sclk_gpio,
        GPIO_OUTPUT_HIGH
    );

    mx8650_sdio_output(cfg);

    /*
     * sensor startup delay
     */
    k_sleep(K_MSEC(50));

    uint8_t pid1 =
        mx8650_read_reg(
            dev,
            MX8650_REG_PID1
        );

    uint8_t pid2 =
        mx8650_read_reg(
            dev,
            MX8650_REG_PID2
        );

    LOG_INF(
        "MX8650 PID1=0x%02x PID2=0x%02x",
        pid1,
        pid2
    );

    if (pid1 == 0xFF &&
        pid2 == 0xFF) {

        LOG_WRN(
            "Communication failed or SDIO floating"
        );
    }

    k_work_init(
        &data->work,
        mx8650_poll_work_handler
    );

    k_timer_init(
        &data->timer,
        mx8650_timer_handler,
        NULL
    );

    k_timer_start(
        &data->timer,
        K_MSEC(MX8650_POLL_INTERVAL_MS),
        K_MSEC(MX8650_POLL_INTERVAL_MS)
    );

    return 0;
}

/* -------------------------------------------------------------------------- */
/* Device                                                                     */
/* -------------------------------------------------------------------------- */

static struct mx8650_data mx8650_data_0;

static const struct mx8650_config mx8650_config_0 = {
    .sdio_gpio =
        GPIO_DT_SPEC_GET(
            DT_NODELABEL(mx8650),
            sdio_gpios
        ),

    .sclk_gpio =
        GPIO_DT_SPEC_GET(
            DT_NODELABEL(mx8650),
            sclk_gpios
        ),
};

DEVICE_DT_DEFINE(
    DT_NODELABEL(mx8650),
    mx8650_init,
    NULL,
    &mx8650_data_0,
    &mx8650_config_0,
    POST_KERNEL,
    CONFIG_SENSOR_INIT_PRIORITY,
    NULL
);


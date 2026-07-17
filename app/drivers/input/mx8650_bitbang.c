/* mx8650_bitbang.c */

#include <errno.h>
#include <stdbool.h>

#include <zephyr/kernel.h>
#include <zephyr/sys/util.h>

#include "mx8650_bitbang.h"
#include "mx8650_regs.h"

static void bb_delay(void) {
    k_busy_wait(MX8650_TCLK_US);
}

static int bb_sdio_output(struct mx8650_bb *bb) {
    return gpio_pin_configure_dt(&bb->sdio, GPIO_OUTPUT_HIGH);
}

static int bb_sdio_input(struct mx8650_bb *bb) {
    return gpio_pin_configure_dt(&bb->sdio, GPIO_INPUT);
}

static void bb_clk_set(struct mx8650_bb *bb, int value) {
    (void)gpio_pin_set_dt(&bb->motswk, value);
}

static void bb_sdio_set(struct mx8650_bb *bb, int value) {
    (void)gpio_pin_set_dt(&bb->sdio, value);
}

static int bb_sdio_get(struct mx8650_bb *bb) {
    return gpio_pin_get_dt(&bb->sdio);
}

static void bb_write_bit(struct mx8650_bb *bb, uint8_t bit) {
    bb_clk_set(bb, 0);
    bb_sdio_set(bb, bit != 0U);
    k_busy_wait(MX8650_TSETUP_US);

    bb_clk_set(bb, 1);
    k_busy_wait(MX8650_THOLD_US);
}

static uint8_t bb_read_bit(struct mx8650_bb *bb) {
    uint8_t bit;

    bb_clk_set(bb, 0);
    bb_delay();

    bb_clk_set(bb, 1);
    bb_delay();

    bit = bb_sdio_get(bb) > 0 ? 1U : 0U;

    return bit;
}

static void bb_write_byte(struct mx8650_bb *bb, uint8_t value) {
    for (int bit = 7; bit >= 0; bit--) {
        bb_write_bit(bb, (value >> bit) & 0x01U);
    }
}

static uint8_t bb_read_byte(struct mx8650_bb *bb) {
    uint8_t value = 0U;

    for (int bit = 7; bit >= 0; bit--) {
        value |= bb_read_bit(bb) << bit;
    }

    return value;
}

static void bb_finish(struct mx8650_bb *bb) {
    bb_clk_set(bb, 0);
    (void)bb_sdio_output(bb);
    bb_sdio_set(bb, 1);
    bb_delay();
}

static int bb_send_address(struct mx8650_bb *bb, uint8_t reg, bool write) {
    int err = bb_sdio_output(bb);

    if (err) {
        return err;
    }

    bb_write_byte(bb, write ? (reg | BIT(7)) : (reg & ~BIT(7)));

    return 0;
}

int mx8650_bb_init(struct mx8650_bb *bb) {
    int err;

    if (bb == NULL) {
        return -EINVAL;
    }

    if (!gpio_is_ready_dt(&bb->motswk) || !gpio_is_ready_dt(&bb->sdio)) {
        return -ENODEV;
    }

    err = gpio_pin_configure_dt(&bb->motswk, GPIO_OUTPUT_LOW);
    if (err) {
        return err;
    }

    err = gpio_pin_configure_dt(&bb->sdio, GPIO_OUTPUT_HIGH);
    if (err) {
        return err;
    }

    k_busy_wait(MX8650_TRESYNC_US);

    return 0;
}

int mx8650_bb_read_reg(struct mx8650_bb *bb, uint8_t reg, uint8_t *value) {
    int err;

    if ((bb == NULL) || (value == NULL)) {
        return -EINVAL;
    }

    err = bb_send_address(bb, reg, false);
    if (err) {
        bb_finish(bb);
        return err;
    }

    err = bb_sdio_input(bb);
    if (err) {
        bb_finish(bb);
        return err;
    }

    *value = bb_read_byte(bb);
    bb_finish(bb);

    return 0;
}

int mx8650_bb_write_reg(struct mx8650_bb *bb, uint8_t reg, uint8_t value) {
    int err;

    if (bb == NULL) {
        return -EINVAL;
    }

    err = bb_send_address(bb, reg, true);
    if (err) {
        bb_finish(bb);
        return err;
    }

    bb_write_byte(bb, value);
    bb_finish(bb);

    return 0;
}

int mx8650_bb_burst_read(struct mx8650_bb *bb, uint8_t start_reg, uint8_t *buffer, size_t length) {
    int err;

    if ((bb == NULL) || (buffer == NULL) || (length == 0U)) {
        return -EINVAL;
    }

    err = bb_send_address(bb, start_reg, false);
    if (err) {
        bb_finish(bb);
        return err;
    }

    err = bb_sdio_input(bb);
    if (err) {
        bb_finish(bb);
        return err;
    }

    for (size_t i = 0U; i < length; i++) {
        buffer[i] = bb_read_byte(bb);
    }

    bb_finish(bb);

    return 0;
}

int mx8650_reg_read(struct mx8650_bb *bb, uint8_t reg, uint8_t *value) {
    return mx8650_bb_read_reg(bb, reg, value);
}

int mx8650_reg_write(struct mx8650_bb *bb, uint8_t reg, uint8_t value) {
    return mx8650_bb_write_reg(bb, reg, value);
}

int mx8650_reg_update(struct mx8650_bb *bb, uint8_t reg, uint8_t mask, uint8_t value) {
    uint8_t reg_value;
    int err;

    err = mx8650_reg_read(bb, reg, &reg_value);
    if (err) {
        return err;
    }

    reg_value = (reg_value & ~mask) | (value & mask);

    return mx8650_reg_write(bb, reg, reg_value);
}

int mx8650_reg_set_bits(struct mx8650_bb *bb, uint8_t reg, uint8_t mask) {
    return mx8650_reg_update(bb, reg, mask, mask);
}

int mx8650_reg_clear_bits(struct mx8650_bb *bb, uint8_t reg, uint8_t mask) {
    return mx8650_reg_update(bb, reg, mask, 0U);
}

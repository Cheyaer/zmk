/* mx8650_bitbang.h */

#ifndef ZEPHYR_DRIVERS_INPUT_MX8650_BITBANG_H_
#define ZEPHYR_DRIVERS_INPUT_MX8650_BITBANG_H_

#include <stddef.h>
#include <stdint.h>

#include <zephyr/drivers/gpio.h>

struct mx8650_bb {
    struct gpio_dt_spec motswk;
    struct gpio_dt_spec sdio;
};

int mx8650_bb_init(struct mx8650_bb *bb);

int mx8650_bb_read_reg(struct mx8650_bb *bb, uint8_t reg, uint8_t *value);
int mx8650_bb_write_reg(struct mx8650_bb *bb, uint8_t reg, uint8_t value);
int mx8650_bb_burst_read(struct mx8650_bb *bb, uint8_t start_reg, uint8_t *buffer, size_t length);

int mx8650_reg_read(struct mx8650_bb *bb, uint8_t reg, uint8_t *value);
int mx8650_reg_write(struct mx8650_bb *bb, uint8_t reg, uint8_t value);
int mx8650_reg_update(struct mx8650_bb *bb, uint8_t reg, uint8_t mask, uint8_t value);
int mx8650_reg_set_bits(struct mx8650_bb *bb, uint8_t reg, uint8_t mask);
int mx8650_reg_clear_bits(struct mx8650_bb *bb, uint8_t reg, uint8_t mask);

#endif /* ZEPHYR_DRIVERS_INPUT_MX8650_BITBANG_H_ */

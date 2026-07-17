/* mx8650_motion.c */

#include <errno.h>
#include <stdlib.h>
#include <string.h>

#include "mx8650_motion.h"
#include "mx8650_regs.h"

static int mx8650_motion_decode(const uint8_t *buf, struct mx8650_motion *motion) {
    motion->motion = (buf[0] & MX8650_MOTION_MOT) != 0U;
    motion->overflow = (buf[0] & MX8650_MOTION_OVF) != 0U;
    motion->dx = (int16_t)(int8_t)buf[1];
    motion->dy = (int16_t)(int8_t)buf[2];
    motion->squal = buf[3];
    motion->shutter = ((uint16_t)buf[5] << 8) | (uint16_t)buf[4];

    return 0;
}

int mx8650_motion_init(struct mx8650_bb *bb) {
    uint8_t pid1;
    uint8_t pid2;
    int err;

    if (bb == NULL) {
        return -EINVAL;
    }

    err = mx8650_bb_init(bb);
    if (err) {
        return err;
    }

    err = mx8650_reg_read(bb, MX8650_REG_PID1, &pid1);
    if (err) {
        return err;
    }

    err = mx8650_reg_read(bb, MX8650_REG_PID2, &pid2);
    if (err) {
        return err;
    }

    if ((pid1 != MX8650_PRODUCT_ID1) || ((pid2 & MX8650_PRODUCT_ID2_MASK) != MX8650_PRODUCT_ID2)) {
        return -ENODEV;
    }

    return 0;
}

int mx8650_motion_poll(struct mx8650_bb *bb, struct mx8650_motion *motion) {
    int err = mx8650_motion_read(bb, motion);

    if (err) {
        return err;
    }

    return motion->motion ? 0 : -EAGAIN;
}

int mx8650_motion_read(struct mx8650_bb *bb, struct mx8650_motion *motion) {
    uint8_t buf[6];
    int err;

    if ((bb == NULL) || (motion == NULL)) {
        return -EINVAL;
    }

    err = mx8650_bb_burst_read(bb, MX8650_REG_MOTION, buf, sizeof(buf));
    if (err) {
        return err;
    }

    return mx8650_motion_decode(buf, motion);
}

int mx8650_motion_read_burst(struct mx8650_bb *bb, struct mx8650_motion *motion) {
    return mx8650_motion_read(bb, motion);
}

int mx8650_motion_set_cpi(struct mx8650_bb *bb, uint16_t cpi) {
    uint8_t reg_value = BIT(2);

    if (bb == NULL) {
        return -EINVAL;
    }

    switch (cpi) {
    case 800:
        reg_value |= 0U;
        break;
    case 1000:
        reg_value |= 1U;
        break;
    case 1200:
        reg_value |= 2U;
        break;
    case 1600:
        reg_value |= 3U;
        break;
    default:
        return -EINVAL;
    }

    return mx8650_reg_write(bb, MX8650_REG_CONFIGURATION, reg_value);
}

int mx8650_motion_get_cpi(struct mx8650_bb *bb, uint16_t *cpi) {
    uint8_t reg_value;
    int err;

    if ((bb == NULL) || (cpi == NULL)) {
        return -EINVAL;
    }

    err = mx8650_reg_read(bb, MX8650_REG_CONFIGURATION, &reg_value);
    if (err) {
        return err;
    }

    switch (reg_value & 0x03U) {
    case 0:
        *cpi = 800U;
        break;
    case 1:
        *cpi = 1000U;
        break;
    case 2:
        *cpi = 1200U;
        break;
    default:
        *cpi = 1600U;
        break;
    }

    return 0;
}

int mx8650_motion_sleep(struct mx8650_bb *bb) {
    return mx8650_reg_set_bits(bb, MX8650_REG_OPERATION_MODE, MX8650_OPERATION_MODE_SLEEP);
}

int mx8650_motion_wakeup(struct mx8650_bb *bb) {
    return mx8650_reg_clear_bits(bb, MX8650_REG_OPERATION_MODE, MX8650_OPERATION_MODE_SLEEP);
}

int mx8650_motion_set_led_mode(struct mx8650_bb *bb, bool enable) {
    return mx8650_reg_update(bb, MX8650_REG_CONFIGURATION, MX8650_CONFIGURATION_LED_DISABLE,
                             enable ? 0U : MX8650_CONFIGURATION_LED_DISABLE);
}

int mx8650_motion_get_squal(struct mx8650_bb *bb, uint8_t *squal) {
    if ((bb == NULL) || (squal == NULL)) {
        return -EINVAL;
    }

    return mx8650_reg_read(bb, MX8650_REG_SQUAL, squal);
}

int mx8650_motion_get_shutter(struct mx8650_bb *bb, uint16_t *shutter) {
    uint8_t low;
    uint8_t high;
    int err;

    if ((bb == NULL) || (shutter == NULL)) {
        return -EINVAL;
    }

    err = mx8650_reg_read(bb, MX8650_REG_SHUTTER_LOWER, &low);
    if (err) {
        return err;
    }

    err = mx8650_reg_read(bb, MX8650_REG_SHUTTER_UPPER, &high);
    if (err) {
        return err;
    }

    *shutter = ((uint16_t)high << 8) | low;

    return 0;
}

int mx8650_motion_get_frame_rate(struct mx8650_bb *bb, uint16_t *fps) {
    uint8_t low;
    uint8_t high;
    int err;

    if ((bb == NULL) || (fps == NULL)) {
        return -EINVAL;
    }

    err = mx8650_reg_read(bb, MX8650_REG_FRAME_PERIOD_LOWER, &low);
    if (err) {
        return err;
    }

    err = mx8650_reg_read(bb, MX8650_REG_FRAME_PERIOD_UPPER, &high);
    if (err) {
        return err;
    }

    *fps = ((uint16_t)high << 8) | low;

    return 0;
}

int mx8650_motion_get_image_quality(struct mx8650_bb *bb, uint8_t *quality) {
    if ((bb == NULL) || (quality == NULL)) {
        return -EINVAL;
    }

    return mx8650_reg_read(bb, MX8650_REG_IMAGE_QUALITY, quality);
}

int mx8650_motion_clear_motion(struct mx8650_bb *bb) {
    uint8_t value;

    if (bb == NULL) {
        return -EINVAL;
    }

    return mx8650_reg_read(bb, MX8650_REG_MOTION, &value);
}

bool mx8650_motion_available(const struct mx8650_motion *motion) {
    return (motion != NULL) && motion->motion;
}

bool mx8650_motion_has_delta(const struct mx8650_motion *motion) {
    return (motion != NULL) && ((motion->dx != 0) || (motion->dy != 0));
}

bool mx8650_motion_overflow(const struct mx8650_motion *motion) {
    return (motion != NULL) && motion->overflow;
}

bool mx8650_motion_is_zero(const struct mx8650_motion *motion) {
    return (motion == NULL) || ((motion->dx == 0) && (motion->dy == 0));
}

bool mx8650_motion_is_valid(const struct mx8650_motion *motion) {
    return (motion != NULL) && !motion->overflow;
}

void mx8650_motion_reset(struct mx8650_motion *motion) {
    mx8650_motion_zero(motion);
}

void mx8650_motion_zero(struct mx8650_motion *motion) {
    if (motion != NULL) {
        memset(motion, 0, sizeof(*motion));
    }
}

void mx8650_motion_copy(struct mx8650_motion *dst, const struct mx8650_motion *src) {
    if ((dst != NULL) && (src != NULL)) {
        *dst = *src;
    }
}

int mx8650_motion_accumulate(struct mx8650_motion *accum, const struct mx8650_motion *sample) {
    if ((accum == NULL) || (sample == NULL)) {
        return -EINVAL;
    }

    accum->motion |= sample->motion;
    accum->overflow |= sample->overflow;
    accum->dx += sample->dx;
    accum->dy += sample->dy;
    accum->squal = MAX(accum->squal, sample->squal);
    accum->shutter = sample->shutter;

    return 0;
}

int mx8650_motion_merge(struct mx8650_motion *dst, const struct mx8650_motion *src) {
    return mx8650_motion_accumulate(dst, src);
}

int mx8650_motion_average(struct mx8650_motion *motion, uint8_t samples) {
    if ((motion == NULL) || (samples == 0U)) {
        return -EINVAL;
    }

    motion->dx /= samples;
    motion->dy /= samples;

    return 0;
}

int mx8650_motion_scale(struct mx8650_motion *motion, uint8_t multiplier) {
    if ((motion == NULL) || (multiplier == 0U)) {
        return -EINVAL;
    }

    motion->dx *= multiplier;
    motion->dy *= multiplier;

    return 0;
}

int mx8650_motion_clamp(struct mx8650_motion *motion, int16_t minimum, int16_t maximum) {
    if ((motion == NULL) || (minimum > maximum)) {
        return -EINVAL;
    }

    motion->dx = CLAMP(motion->dx, minimum, maximum);
    motion->dy = CLAMP(motion->dy, minimum, maximum);

    return 0;
}

void mx8650_motion_limit(struct mx8650_motion *motion, int16_t limit) {
    if ((motion == NULL) || (limit < 0)) {
        return;
    }

    (void)mx8650_motion_clamp(motion, -limit, limit);
}

void mx8650_motion_apply_deadzone(struct mx8650_motion *motion, uint8_t deadzone) {
    if (motion == NULL) {
        return;
    }

    if (abs(motion->dx) <= deadzone) {
        motion->dx = 0;
    }

    if (abs(motion->dy) <= deadzone) {
        motion->dy = 0;
    }
}

void mx8650_motion_swap_xy(struct mx8650_motion *motion) {
    int16_t tmp;

    if (motion == NULL) {
        return;
    }

    tmp = motion->dx;
    motion->dx = motion->dy;
    motion->dy = tmp;
}

void mx8650_motion_rotate_90(struct mx8650_motion *motion) {
    int16_t x;

    if (motion == NULL) {
        return;
    }

    x = motion->dx;
    motion->dx = -motion->dy;
    motion->dy = x;
}

void mx8650_motion_rotate_180(struct mx8650_motion *motion) {
    if (motion != NULL) {
        motion->dx = -motion->dx;
        motion->dy = -motion->dy;
    }
}

void mx8650_motion_rotate_270(struct mx8650_motion *motion) {
    int16_t x;

    if (motion == NULL) {
        return;
    }

    x = motion->dx;
    motion->dx = motion->dy;
    motion->dy = -x;
}

void mx8650_motion_invert_x(struct mx8650_motion *motion) {
    if (motion != NULL) {
        motion->dx = -motion->dx;
    }
}

void mx8650_motion_invert_y(struct mx8650_motion *motion) {
    if (motion != NULL) {
        motion->dy = -motion->dy;
    }
}

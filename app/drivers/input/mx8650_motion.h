/* mx8650_motion.h */

#ifndef ZEPHYR_DRIVERS_INPUT_MX8650_MOTION_H_
#define ZEPHYR_DRIVERS_INPUT_MX8650_MOTION_H_

#include <stdbool.h>
#include <stdint.h>

#include "mx8650_bitbang.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MX8650_CPI_MIN              800U
#define MX8650_CPI_MAX             1600U
#define MX8650_CPI_STEP             200U

struct mx8650_motion {
    bool motion;
    bool overflow;

    int16_t dx;
    int16_t dy;

    uint8_t squal;
    uint16_t shutter;
};

int mx8650_motion_init(struct mx8650_bb *bb);

int mx8650_motion_poll(struct mx8650_bb *bb,
                       struct mx8650_motion *motion);

int mx8650_motion_read(struct mx8650_bb *bb,
                       struct mx8650_motion *motion);

int mx8650_motion_read_burst(struct mx8650_bb *bb,
                             struct mx8650_motion *motion);

int mx8650_motion_set_cpi(struct mx8650_bb *bb,
                          uint16_t cpi);

int mx8650_motion_get_cpi(struct mx8650_bb *bb,
                          uint16_t *cpi);

int mx8650_motion_sleep(struct mx8650_bb *bb);

int mx8650_motion_wakeup(struct mx8650_bb *bb);

int mx8650_motion_set_led_mode(struct mx8650_bb *bb,
                               bool enable);

int mx8650_motion_get_squal(struct mx8650_bb *bb,
                            uint8_t *squal);

int mx8650_motion_get_shutter(struct mx8650_bb *bb,
                              uint16_t *shutter);

int mx8650_motion_get_frame_rate(struct mx8650_bb *bb,
                                 uint16_t *fps);

int mx8650_motion_get_image_quality(struct mx8650_bb *bb,
                                    uint8_t *quality);

int mx8650_motion_clear_motion(struct mx8650_bb *bb);

bool mx8650_motion_available(const struct mx8650_motion *motion);

bool mx8650_motion_has_delta(const struct mx8650_motion *motion);

bool mx8650_motion_overflow(const struct mx8650_motion *motion);

bool mx8650_motion_is_zero(const struct mx8650_motion *motion);

bool mx8650_motion_is_valid(const struct mx8650_motion *motion);

void mx8650_motion_reset(struct mx8650_motion *motion);

void mx8650_motion_zero(struct mx8650_motion *motion);

void mx8650_motion_copy(struct mx8650_motion *dst,
                        const struct mx8650_motion *src);

int mx8650_motion_accumulate(struct mx8650_motion *accum,
                             const struct mx8650_motion *sample);

int mx8650_motion_merge(struct mx8650_motion *dst,
                        const struct mx8650_motion *src);

int mx8650_motion_average(struct mx8650_motion *motion,
                          uint8_t samples);

int mx8650_motion_scale(struct mx8650_motion *motion,
                        uint8_t multiplier);

int mx8650_motion_clamp(struct mx8650_motion *motion,
                        int16_t minimum,
                        int16_t maximum);

void mx8650_motion_limit(struct mx8650_motion *motion,
                         int16_t limit);

void mx8650_motion_apply_deadzone(struct mx8650_motion *motion,
                                  uint8_t deadzone);

void mx8650_motion_swap_xy(struct mx8650_motion *motion);

void mx8650_motion_rotate_90(struct mx8650_motion *motion);

void mx8650_motion_rotate_180(struct mx8650_motion *motion);

void mx8650_motion_rotate_270(struct mx8650_motion *motion);

void mx8650_motion_invert_x(struct mx8650_motion *motion);

void mx8650_motion_invert_y(struct mx8650_motion *motion);

#ifdef __cplusplus
}
#endif

#endif /* ZEPHYR_DRIVERS_INPUT_MX8650_MOTION_H_ */

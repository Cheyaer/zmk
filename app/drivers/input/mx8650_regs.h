/* mx8650_regs.h */

#ifndef ZEPHYR_DRIVERS_INPUT_MX8650_REGS_H_
#define ZEPHYR_DRIVERS_INPUT_MX8650_REGS_H_

#include <zephyr/sys/util.h>

/* Product Identification */

#define MX8650_REG_PID1                     0x00
#define MX8650_REG_PID2                     0x01

/* Motion */

#define MX8650_REG_MOTION                   0x02
#define MX8650_REG_DELTA_X                  0x03
#define MX8650_REG_DELTA_Y                  0x04

/* Configuration */

#define MX8650_REG_CONFIGURATION            0x06
#define MX8650_REG_IMAGE_QUALITY            0x07

/* Performance */

#define MX8650_REG_SHUTTER_LOWER            0x0B
#define MX8650_REG_SHUTTER_UPPER            0x0C

#define MX8650_REG_FRAME_PERIOD_LOWER       0x0D
#define MX8650_REG_FRAME_PERIOD_UPPER       0x0E

#define MX8650_REG_SQUAL                    0x0F

/* Resolution */

#define MX8650_REG_CPI                      0x20

/* Power */

#define MX8650_REG_OPERATION_MODE           0x05

/* Product IDs */

#define MX8650_PRODUCT_ID1                  0x30
#define MX8650_PRODUCT_ID2                  0x50
#define MX8650_PRODUCT_ID2_MASK             0xF0

/* Motion Register */

#define MX8650_MOTION_MOT                   BIT(7)
#define MX8650_MOTION_OVF                   BIT(4)

/* Configuration Register */

#define MX8650_CONFIGURATION_LED_DISABLE    BIT(0)
#define MX8650_CONFIGURATION_DEFAULT        0x00

/* Operation Mode */

#define MX8650_OPERATION_MODE_RUN           0x00
#define MX8650_OPERATION_MODE_SLEEP         BIT(0)

/* Timing (µs) */

#define MX8650_TCLK_US                      1U
#define MX8650_TSETUP_US                    1U
#define MX8650_THOLD_US                     1U
#define MX8650_TRESYNC_US                   4U
#define MX8650_TSIWTT_US                    4U

/* Driver */

#define MX8650_MOVE_DEADZONE                1

#endif /* ZEPHYR_DRIVERS_INPUT_MX8650_REGS_H_ */

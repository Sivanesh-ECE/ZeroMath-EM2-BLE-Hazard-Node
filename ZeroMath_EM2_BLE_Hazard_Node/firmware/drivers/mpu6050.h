#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "sl_status.h"
/* Register map: InvenSense MPU-6000/6050 Register Map RM-MPU-6000A */
#define MPU_REG_ACCEL_CONFIG   0x1C
#define MPU_REG_MOT_THR        0x1F   /* 32 mg/LSB */
#define MPU_REG_MOT_DUR        0x20   /* 1 ms/LSB  */
#define MPU_REG_INT_PIN_CFG    0x37
#define MPU_REG_INT_ENABLE     0x38
#define MPU_REG_INT_STATUS     0x3A
#define MPU_REG_ACCEL_XOUT_H   0x3B
#define MPU_REG_MOT_DETECT_CTRL 0x69
#define MPU_REG_PWR_MGMT_1     0x6B
#define MPU_REG_PWR_MGMT_2     0x6C
#define MPU_REG_WHO_AM_I       0x75
#define MPU_WHO_AM_I_VALUE     0x68
#define MPU_INT_MOT_BIT        0x40   /* INT_ENABLE.MOT_EN / INT_STATUS.MOT_INT */
#define MPU_ACCEL_CFG_2G_HPF5  0x01   /* AFS_SEL=0 (+-2 g, 16384 LSB/g), ACCEL_HPF=1 (5 Hz) */
#define MPU_MOT_DETECT_CTRL_V  0x15   /* ACCEL_ON_DELAY=1, FF_COUNT=1, MOT_COUNT=1 */
#define MPU_INT_PIN_CFG_V      0x20   /* ACTIVE-HIGH, push-pull, LATCH_INT_EN=1, cleared by reading INT_STATUS */
#define MPU_PWR1_CYCLE_TEMPDIS 0x28   /* CYCLE=1, SLEEP=0, TEMP_DIS=1, internal 8 MHz osc */
#define MPU_PWR2_GYRO_STBY     0x07
sl_status_t mpu6050_init(uint8_t *who_am_i);
sl_status_t mpu6050_read_int_status(uint8_t *status);   /* clears latched INT */
sl_status_t mpu6050_read_accel(int16_t *x, int16_t *y, int16_t *z);

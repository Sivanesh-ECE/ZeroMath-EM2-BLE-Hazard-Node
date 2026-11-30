#include "mpu6050.h"
#include "i2c_bus.h"
#include "app_config.h"
static sl_status_t wr(uint8_t reg, uint8_t v){ uint8_t b[2] = { reg, v }; return i2c_bus_write(APP_MPU6050_ADDR, b, 2); }
static sl_status_t rd(uint8_t reg, uint8_t *o, uint16_t n){ return i2c_bus_write_read(APP_MPU6050_ADDR, &reg, 1, o, n); }
static sl_status_t chk(uint8_t reg, uint8_t expect)
{
  uint8_t v = 0; sl_status_t s = rd(reg, &v, 1);
  return (s != SL_STATUS_OK) ? s : ((v == expect) ? SL_STATUS_OK : SL_STATUS_FAIL);
}
sl_status_t mpu6050_init(uint8_t *who)
{
  uint8_t id = 0; sl_status_t s = rd(MPU_REG_WHO_AM_I, &id, 1);
  if (who) { *who = id; }
  if (s != SL_STATUS_OK) { return s; }
  if (id != MPU_WHO_AM_I_VALUE) { return SL_STATUS_NOT_FOUND; }
#define TRY(x) do { s = (x); if (s != SL_STATUS_OK) { return s; } } while (0)
  TRY(wr(MPU_REG_PWR_MGMT_1, 0x00));                       /* leave sleep, accel+gyro on, internal osc */
  TRY(wr(MPU_REG_INT_ENABLE, 0x00));                       /* quiesce while configuring */
  TRY(wr(MPU_REG_ACCEL_CONFIG, MPU_ACCEL_CFG_2G_HPF5));
  TRY(wr(MPU_REG_MOT_THR, APP_MPU_MOT_THR));
  TRY(wr(MPU_REG_MOT_DUR, APP_MPU_MOT_DUR));
  TRY(wr(MPU_REG_MOT_DETECT_CTRL, MPU_MOT_DETECT_CTRL_V));
  TRY(wr(MPU_REG_INT_PIN_CFG, MPU_INT_PIN_CFG_V));
  TRY(wr(MPU_REG_INT_ENABLE, MPU_INT_MOT_BIT));
  TRY(wr(MPU_REG_PWR_MGMT_2, (uint8_t)((APP_MPU_LP_WAKE << 6) | MPU_PWR2_GYRO_STBY)));
  TRY(wr(MPU_REG_PWR_MGMT_1, MPU_PWR1_CYCLE_TEMPDIS));     /* accel-only low-power cycle mode */
  TRY(chk(MPU_REG_INT_ENABLE, MPU_INT_MOT_BIT));           /* read-back verify */
  TRY(chk(MPU_REG_MOT_THR, APP_MPU_MOT_THR));
  uint8_t dummy; return mpu6050_read_int_status(&dummy);   /* clear any stale latch */
#undef TRY
}
sl_status_t mpu6050_read_int_status(uint8_t *st){ return rd(MPU_REG_INT_STATUS, st, 1); }
sl_status_t mpu6050_read_accel(int16_t *x, int16_t *y, int16_t *z)
{
  uint8_t b[6]; sl_status_t s = rd(MPU_REG_ACCEL_XOUT_H, b, 6);
  if (s != SL_STATUS_OK) { return s; }
  *x = (int16_t)((b[0] << 8) | b[1]); *y = (int16_t)((b[2] << 8) | b[3]); *z = (int16_t)((b[4] << 8) | b[5]);
  return SL_STATUS_OK;
}

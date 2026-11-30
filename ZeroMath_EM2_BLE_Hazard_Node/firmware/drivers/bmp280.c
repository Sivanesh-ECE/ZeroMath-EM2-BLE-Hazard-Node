#include "env_sensor.h"
#if APP_ENV_SENSOR == APP_ENV_BMP280
#include "bmp280.h"
#include "i2c_bus.h"
static bmp280_calib_t s_cal;
static sl_status_t wr(uint8_t r, uint8_t v){ uint8_t b[2] = { r, v }; return i2c_bus_write(APP_BMP280_ADDR, b, 2); }
static sl_status_t rd(uint8_t r, uint8_t *o, uint16_t n){ return i2c_bus_write_read(APP_BMP280_ADDR, &r, 1, o, n); }
sl_status_t env_init(uint8_t *id)
{
  uint8_t v = 0, cal[24]; sl_status_t s = rd(BMP280_REG_ID, &v, 1);
  if (id) { *id = v; }
  if (s != SL_STATUS_OK) { return s; }
  if (v != BMP280_ID_BMP280 && v != 0x56 && v != 0x57) { return SL_STATUS_NOT_FOUND; } /* e.g. 0x60 = BME280 */
  s = rd(BMP280_REG_CALIB, cal, 24);
  if (s != SL_STATUS_OK) { return s; }
  bmp280_calib_parse(cal, &s_cal);
  if (s_cal.T1 == 0 || s_cal.P1 == 0) { return SL_STATUS_INVALID_PARAMETER; }
  return wr(BMP280_REG_CONFIG, 0x00);               /* filter off (forced mode only) */
}
sl_status_t env_start(void){ return wr(BMP280_REG_CTRL_MEAS, BMP280_CTRL_FORCED_T1_P4); }
sl_status_t env_read(env_sample_t *o)
{
  uint8_t b[6]; sl_status_t s = rd(BMP280_REG_PRESS_MSB, b, 6);
  if (s != SL_STATUS_OK) { return s; }
  int32_t adc_p = (int32_t)(((uint32_t)b[0] << 12) | ((uint32_t)b[1] << 4) | (b[2] >> 4));
  int32_t adc_t = (int32_t)(((uint32_t)b[3] << 12) | ((uint32_t)b[4] << 4) | (b[5] >> 4));
  if (adc_t == 0x80000 || adc_p == 0x80000) { return SL_STATUS_INVALID_STATE; }   /* "skipped" value */
  int32_t tf, t = bmp280_comp_temp(&s_cal, adc_t, &tf);
  o->temp_cdeg = (int16_t)t; o->value = bmp280_comp_press(&s_cal, adc_p, tf); o->kind = ENV_KIND_PRESSURE_PA;
  return SL_STATUS_OK;
}
#endif

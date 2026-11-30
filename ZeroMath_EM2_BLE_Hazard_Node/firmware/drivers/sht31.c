/* Path B only (APP_ENV_SENSOR == APP_ENV_SHT31). Sampled by single-shot command (0x2400); the SHT31 ALERT
   pin is documented but not used in this build. Conversion helpers are always compiled (host-tested). */
#include "env_sensor.h"
#include "sht31.h"
uint8_t sht31_crc8(const uint8_t *d, int n)
{
  uint8_t c = 0xFF;
  for (int i = 0; i < n; i++) { c ^= d[i]; for (int b = 0; b < 8; b++) { c = (c & 0x80) ? (uint8_t)((c << 1) ^ 0x31) : (uint8_t)(c << 1); } }
  return c;
}
int16_t sht31_conv_temp_cdeg(uint16_t r){ return (int16_t)(-4500 + (int32_t)(((uint32_t)17500 * r) / 65535u)); }
uint16_t sht31_conv_rh_cpct(uint16_t r){ return (uint16_t)(((uint32_t)10000 * r) / 65535u); }
#if APP_ENV_SENSOR == APP_ENV_SHT31
#include "i2c_bus.h"
sl_status_t env_init(uint8_t *id)
{
  const uint8_t st[2] = { 0xF3, 0x2D }; uint8_t b[3];            /* read status register (CRC-checked) = presence test */
  sl_status_t s = i2c_bus_write(APP_SHT31_ADDR, st, 2);
  if (s == SL_STATUS_OK) { s = i2c_bus_read(APP_SHT31_ADDR, b, 3); }
  if (id) { *id = 0x31; }
  if (s != SL_STATUS_OK) { return s; }
  return (sht31_crc8(b, 2) == b[2]) ? SL_STATUS_OK : SL_STATUS_NOT_FOUND;
}
sl_status_t env_start(void){ const uint8_t c[2] = { 0x24, 0x00 }; return i2c_bus_write(APP_SHT31_ADDR, c, 2); }
sl_status_t env_read(env_sample_t *o)
{
  uint8_t b[6]; sl_status_t s = i2c_bus_read(APP_SHT31_ADDR, b, 6);
  if (s != SL_STATUS_OK) { return s; }
  if (sht31_crc8(b, 2) != b[2] || sht31_crc8(b + 3, 2) != b[5]) { return SL_STATUS_INVALID_STATE; }
  o->temp_cdeg = sht31_conv_temp_cdeg((uint16_t)((b[0] << 8) | b[1]));
  o->value = sht31_conv_rh_cpct((uint16_t)((b[3] << 8) | b[4])); o->kind = ENV_KIND_RH_CPCT;
  return SL_STATUS_OK;
}
#endif

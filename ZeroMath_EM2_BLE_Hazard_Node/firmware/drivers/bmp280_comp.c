/* Integer compensation per Bosch BMP280 datasheet BST-BMP280-DS001 s3.11.3 */
#include "bmp280.h"
void bmp280_calib_parse(const uint8_t b[24], bmp280_calib_t *c)
{
  c->T1 = (uint16_t)(b[0] | (b[1] << 8));  c->T2 = (int16_t)(b[2] | (b[3] << 8));  c->T3 = (int16_t)(b[4] | (b[5] << 8));
  c->P1 = (uint16_t)(b[6] | (b[7] << 8));  c->P2 = (int16_t)(b[8] | (b[9] << 8));  c->P3 = (int16_t)(b[10] | (b[11] << 8));
  c->P4 = (int16_t)(b[12] | (b[13] << 8)); c->P5 = (int16_t)(b[14] | (b[15] << 8)); c->P6 = (int16_t)(b[16] | (b[17] << 8));
  c->P7 = (int16_t)(b[18] | (b[19] << 8)); c->P8 = (int16_t)(b[20] | (b[21] << 8)); c->P9 = (int16_t)(b[22] | (b[23] << 8));
}
int32_t bmp280_comp_temp(const bmp280_calib_t *c, int32_t adc_T, int32_t *t_fine)
{
  int32_t v1 = ((((adc_T >> 3) - ((int32_t)c->T1 * 2))) * (int32_t)c->T2) >> 11;
  int32_t d  = (adc_T >> 4) - (int32_t)c->T1;
  int32_t v2 = (((d * d) >> 12) * (int32_t)c->T3) >> 14;
  *t_fine = v1 + v2;
  return (*t_fine * 5 + 128) >> 8;
}
uint32_t bmp280_comp_press(const bmp280_calib_t *c, int32_t adc_P, int32_t t_fine)
{
  int64_t v1 = (int64_t)t_fine - 128000;
  int64_t v2 = v1 * v1 * (int64_t)c->P6;
  v2 = v2 + (v1 * (int64_t)c->P5 * 131072);
  v2 = v2 + ((int64_t)c->P4 * 34359738368LL);
  v1 = ((v1 * v1 * (int64_t)c->P3) >> 8) + (v1 * (int64_t)c->P2 * 4096);
  v1 = ((140737488355328LL + v1) * (int64_t)c->P1) >> 33;   /* 2^47 */
  if (v1 == 0) { return 0; }
  int64_t p = 1048576 - adc_P;
  p = (((p * 2147483648LL) - v2) * 3125) / v1;
  v1 = ((int64_t)c->P9 * (p >> 13) * (p >> 13)) >> 25;
  v2 = ((int64_t)c->P8 * p) >> 19;
  p = ((p + v1 + v2) >> 8) + ((int64_t)c->P7 * 16);
  return (uint32_t)(p >> 8);                       /* Q24.8 -> Pa */
}

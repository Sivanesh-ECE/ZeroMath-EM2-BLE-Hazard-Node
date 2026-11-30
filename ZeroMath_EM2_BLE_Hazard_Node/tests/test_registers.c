#include <stdio.h>
#include <string.h>
#include "mpu6050.h"
#include "bmp280.h"
#include "sht31.h"
#include "env_sensor.h"
#include "mock_i2c_bus.h"
static int fails, total;
#define CHECK(c) do { total++; if (!(c)) { fails++; printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); } } while (0)
int main(void)
{
  /* MPU6050 init sequence/registers against mock register file */
  memset(mock_regs, 0, sizeof mock_regs); mock_regs[0x75] = 0x68; mock_regs[0x3A] = 0x40; mock_nlog = 0;
  uint8_t id = 0; CHECK(mpu6050_init(&id) == SL_STATUS_OK && id == 0x68);
  CHECK(mock_regs[0x1C] == 0x01 && mock_regs[0x1F] == 20 && mock_regs[0x20] == 1 && mock_regs[0x69] == 0x15);
  CHECK(mock_regs[0x37] == 0x20 && mock_regs[0x38] == 0x40 && mock_regs[0x6C] == 0x07 && mock_regs[0x6B] == 0x28);
  CHECK(mock_log[mock_nlog - 1].reg == 0x6B);                       /* cycle mode enabled last */
  CHECK(mock_addr_seen == 0x68);
  mock_regs[0x75] = 0x70; CHECK(mpu6050_init(&id) == SL_STATUS_NOT_FOUND);   /* wrong chip rejected */
  mock_regs[0x75] = 0x68; mock_fail = 1; CHECK(mpu6050_init(&id) != SL_STATUS_OK); mock_fail = 0;
  mock_regs[0x3B] = 0x2D; mock_regs[0x3C] = 0x41; mock_regs[0x3D] = 0xFF; mock_regs[0x3E] = 0xFE; mock_regs[0x3F] = 0x40; mock_regs[0x40] = 0x00;
  int16_t x, y, z; CHECK(mpu6050_read_accel(&x, &y, &z) == SL_STATUS_OK && x == 11585 && y == -2 && z == 16384);
  /* BMP280 datasheet worked example (BST-BMP280-DS001 s3.12) */
  bmp280_calib_t c = { 27504, 26435, -1000, 36477, -10685, 3024, 2855, 140, -7, 15500, -14600, 6000 };
  int32_t tf, t = bmp280_comp_temp(&c, 519888, &tf);
  CHECK(t == 2508 && tf == 128422);
  CHECK(bmp280_comp_press(&c, 415148, tf) == 100653);
  uint8_t raw[24] = { 0x70,0x6B, 0x43,0x67, 0x18,0xFC, 0x7D,0x8E, 0x43,0xD6, 0xD0,0x0B, 0x27,0x0B, 0x8C,0x00, 0xF9,0xFF, 0x8C,0x3C, 0xF8,0xC6, 0x70,0x17 };
  bmp280_calib_t p; bmp280_calib_parse(raw, &p);
  CHECK(!memcmp(&p, &c, sizeof c));
  /* SHT31 (Path B helpers): datasheet CRC example 0xBEEF -> 0x92 */
  const uint8_t d[2] = { 0xBE, 0xEF }; CHECK(sht31_crc8(d, 2) == 0x92);
  CHECK(sht31_conv_temp_cdeg(0) == -4500 && sht31_conv_temp_cdeg(65535) == 13000 && sht31_conv_rh_cpct(65535) == 10000);
  printf("register/driver tests: %d checks, %d failed\n", total, fails); return fails != 0;
}

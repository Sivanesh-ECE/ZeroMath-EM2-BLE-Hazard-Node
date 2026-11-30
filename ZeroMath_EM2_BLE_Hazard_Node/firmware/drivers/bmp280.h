#pragma once
#include <stdint.h>
typedef struct { uint16_t T1; int16_t T2, T3; uint16_t P1; int16_t P2, P3, P4, P5, P6, P7, P8, P9; } bmp280_calib_t;
void bmp280_calib_parse(const uint8_t b[24], bmp280_calib_t *c);                 /* regs 0x88..0x9F, LE */
int32_t  bmp280_comp_temp(const bmp280_calib_t *c, int32_t adc_T, int32_t *t_fine); /* 0.01 degC */
uint32_t bmp280_comp_press(const bmp280_calib_t *c, int32_t adc_P, int32_t t_fine); /* Pa */
#define BMP280_REG_ID 0xD0
#define BMP280_REG_CTRL_MEAS 0xF4
#define BMP280_REG_CONFIG 0xF5
#define BMP280_REG_PRESS_MSB 0xF7
#define BMP280_REG_CALIB 0x88
#define BMP280_ID_BMP280 0x58   /* 0x56/0x57 = early samples; 0x60 = BME280 (has humidity) */
#define BMP280_CTRL_FORCED_T1_P4 0x2D /* osrs_t=001, osrs_p=011, mode=01 forced */

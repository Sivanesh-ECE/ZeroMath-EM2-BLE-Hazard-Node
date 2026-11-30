#pragma once
#include <stdint.h>
uint8_t sht31_crc8(const uint8_t *d, int n);                           /* poly 0x31 init 0xFF */
int16_t sht31_conv_temp_cdeg(uint16_t raw);                            /* -45 + 175*raw/65535 */
uint16_t sht31_conv_rh_cpct(uint16_t raw);                             /* 100*raw/65535 */

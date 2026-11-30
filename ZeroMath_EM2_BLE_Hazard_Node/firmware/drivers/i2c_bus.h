#pragma once
#include <stdint.h>
#include "sl_status.h"
sl_status_t i2c_bus_write(uint8_t addr7, const uint8_t *data, uint16_t len);
sl_status_t i2c_bus_read(uint8_t addr7, uint8_t *data, uint16_t len);
sl_status_t i2c_bus_write_read(uint8_t addr7, const uint8_t *wr, uint16_t wlen, uint8_t *rd, uint16_t rlen);
uint16_t i2c_bus_error_count(void);
uint16_t i2c_bus_recovery_count(void);

/* Common environmental-sensor API. Exactly ONE backend is compiled (APP_ENV_SENSOR). */
#pragma once
#include <stdint.h>
#include "sl_status.h"
#include "app_config.h"
#if (APP_ENV_SENSOR != APP_ENV_BMP280) && (APP_ENV_SENSOR != APP_ENV_SHT31)
#error "APP_ENV_SENSOR must be APP_ENV_BMP280 or APP_ENV_SHT31"
#endif
#define ENV_KIND_PRESSURE_PA 1
#define ENV_KIND_RH_CPCT     2
typedef struct { int16_t temp_cdeg; uint32_t value; uint8_t kind; } env_sample_t; /* temp 0.01 C; value Pa or 0.01 %RH */
sl_status_t env_init(uint8_t *chip_id);   /* identify + calibration */
sl_status_t env_start(void);              /* start single conversion (non-blocking) */
sl_status_t env_read(env_sample_t *out);  /* call >= APP_ENV_CONVERSION_MS after env_start */

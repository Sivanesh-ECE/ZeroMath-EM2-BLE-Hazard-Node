#pragma once
#include <stdint.h>
#define TEL_LEN 20
#define EVT_LEN 10
#define DIAG_LEN 16
typedef struct { uint8_t state, severity, hazard_bits, status_bits, env_kind; int16_t temp_cdeg; uint32_t env_value; int16_t ax, ay, az; uint16_t event_count; } telemetry_t;
typedef struct { uint16_t seq; uint8_t type, state, hazard_bits, severity; uint32_t uptime_s; } hz_event_t;
typedef struct { uint32_t uptime_s; uint16_t irq, wake, i2c_err, i2c_rec, samples; uint8_t mpu_id, env_id; } diag_t;
/* status_bits */
#define ST_ENV_VALID 0x01
#define ST_MPU_FAULT 0x02
#define ST_ENV_FAULT 0x04
#define ST_CONNECTED 0x08
/* event types */
#define EVT_BOOT 5
#define EVT_MOTION 1
#define EVT_SAMPLE 2
#define EVT_RECOVERY 3
#define EVT_FAULT 4
void codec_telemetry(uint8_t o[TEL_LEN], const telemetry_t *t);
void codec_event(uint8_t o[EVT_LEN], const hz_event_t *e);
void codec_diag(uint8_t o[DIAG_LEN], const diag_t *d);

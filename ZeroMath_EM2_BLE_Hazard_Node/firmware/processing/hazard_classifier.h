#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "env_sensor.h"
typedef enum { HZ_NORMAL = 0, HZ_WARNING = 1, HZ_HAZARD = 2, HZ_CRITICAL = 3 } hz_state_t;
#define HZ_BIT_MOTION   0x01
#define HZ_BIT_TILT     0x02
#define HZ_BIT_SHOCK    0x04
#define HZ_BIT_TEMP_HI  0x08
#define HZ_BIT_TEMP_LO  0x10
#define HZ_BIT_PRESSURE 0x20
#define HZ_BIT_HUMIDITY 0x40
#define HZ_BIT_FAULT    0x80
typedef struct {
  bool accel_valid; int16_t ax, ay, az; bool motion_irq;
  bool env_valid; env_sample_t env;
  bool mpu_fault, env_fault;
} hz_input_t;
typedef struct { hz_state_t state; uint8_t latched, clean; bool tilt, thi, tlo, prs, rh; } hz_ctx_t;
typedef struct { hz_state_t state, prev; uint8_t bits; bool changed, escalated; } hz_result_t;
void hz_init(hz_ctx_t *c);
hz_result_t hz_evaluate(hz_ctx_t *c, const hz_input_t *in);
/* True if tilt from vertical (z axis) >= angle whose tan^2*1024 is given. Pure integer, no trig. */
bool hz_tilt_ge(int16_t ax, int16_t ay, int16_t az, uint32_t tan2_q10);
uint32_t hz_mag2(int16_t ax, int16_t ay, int16_t az);

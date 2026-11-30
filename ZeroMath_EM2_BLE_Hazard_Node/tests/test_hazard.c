#define _GNU_SOURCE
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "hazard_classifier.h"
#include "ble_codec.h"
static int fails, total;
#define CHECK(c) do { total++; if (!(c)) { fails++; printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); } } while (0)
static hz_input_t mk(double deg, int16_t t, uint32_t p)
{
  hz_input_t i; memset(&i, 0, sizeof i);
  i.accel_valid = true; i.ax = (int16_t)lround(16384 * sin(deg * M_PI / 180)); i.az = (int16_t)lround(16384 * cos(deg * M_PI / 180));
  i.env_valid = true; i.env.temp_cdeg = t; i.env.value = p; i.env.kind = ENV_KIND_PRESSURE_PA; return i;
}
int main(void)
{
  CHECK(hz_tilt_ge(11585, 0, 11585, 1024));            /* exactly 45 deg */
  CHECK(!hz_tilt_ge(11380, 0, 11785, 1024));           /* ~44 deg */
  CHECK(hz_tilt_ge(0, 12000, 11000, 1024));            /* tilt on Y axis also detected (single-axis 11585 test would miss) */
  CHECK(hz_tilt_ge(8192, 8192, 8192, 1024));           /* diagonal tilt 54.7 deg */
  CHECK(!hz_tilt_ge(0, 0, 16384, 1024));
  CHECK(hz_tilt_ge(-16384, 0, 0, 1024));               /* 90 deg, az=0 */
  CHECK(hz_mag2(-32768, -32768, -32768) == 3221225472UL);   /* no overflow */
  hz_ctx_t c; hz_init(&c);
  hz_result_t r = hz_evaluate(&c, &(hz_input_t){ .accel_valid = true, .az = 16384, .env_valid = true, .env = { 500, 101325, 1 } });
  CHECK(r.state == HZ_NORMAL);
  hz_input_t t46 = mk(46, 500, 101325); r = hz_evaluate(&c, &t46);
  CHECK(r.state == HZ_HAZARD && (r.bits & HZ_BIT_TILT) && r.escalated);
  hz_input_t t43 = mk(43, 500, 101325);                /* inside hysteresis band (40..45): stays tilted */
  r = hz_evaluate(&c, &t43); CHECK(r.state == HZ_HAZARD);
  hz_input_t t10 = mk(10, 500, 101325);
  r = hz_evaluate(&c, &t10); CHECK(r.state == HZ_HAZARD);   /* recovery sample 1 */
  r = hz_evaluate(&c, &t10); CHECK(r.state == HZ_HAZARD);   /* 2 */
  r = hz_evaluate(&c, &t10); CHECK(r.state == HZ_NORMAL && r.changed);   /* 3 */
  hz_init(&c);
  hz_input_t th = mk(0, 801, 101325); r = hz_evaluate(&c, &th); CHECK(r.state == HZ_HAZARD && (r.bits & HZ_BIT_TEMP_HI));
  th = mk(0, 760, 101325); r = hz_evaluate(&c, &th); CHECK(r.bits & HZ_BIT_TEMP_HI);   /* hysteresis holds above 7.5 C */
  th = mk(0, 1000, 101325); r = hz_evaluate(&c, &th); CHECK(r.state == HZ_CRITICAL);
  hz_init(&c); th = mk(0, 150, 101325); r = hz_evaluate(&c, &th); CHECK(r.bits & HZ_BIT_TEMP_LO);
  hz_init(&c); th = mk(0, 500, 65000); r = hz_evaluate(&c, &th); CHECK(r.state == HZ_WARNING && (r.bits & HZ_BIT_PRESSURE));
  hz_init(&c); th = mk(0, 500, 101325); th.motion_irq = true; r = hz_evaluate(&c, &th); CHECK(r.state == HZ_WARNING);
  th.ax = 30000; th.az = 10000; r = hz_evaluate(&c, &th); CHECK(r.bits & HZ_BIT_SHOCK);   /* dynamic + motion IRQ */
  hz_init(&c); th = mk(0, 500, 101325); th.mpu_fault = true; r = hz_evaluate(&c, &th); CHECK(r.state == HZ_WARNING && (r.bits & HZ_BIT_FAULT));
  hz_init(&c); th = mk(0, 500, 0); th.env.kind = ENV_KIND_RH_CPCT; th.env.value = 8100; r = hz_evaluate(&c, &th); CHECK(r.bits & HZ_BIT_HUMIDITY);
  /* codec layout */
  uint8_t b[TEL_LEN]; telemetry_t t = { 2, 2, 0x0A, 0x01, 1, -250, 100653, -1, 2, 16384, 7 };
  codec_telemetry(b, &t);
  CHECK(b[0] == 1 && b[1] == 2 && b[3] == 0x0A && b[6] == 0x06 && b[7] == 0xFF && b[8] == (100653 & 0xFF) && b[12] == 0xFF && b[13] == 0xFF && b[16] == 0x00 && b[17] == 0x40 && b[18] == 7);
  uint8_t e[EVT_LEN]; hz_event_t ev = { 258, 1, 2, 3, 2, 0x01020304 }; codec_event(e, &ev);
  CHECK(e[0] == 2 && e[1] == 1 && e[2] == 1 && e[6] == 4 && e[9] == 1);
  printf("hazard/codec tests: %d checks, %d failed\n", total, fails); return fails != 0;
}

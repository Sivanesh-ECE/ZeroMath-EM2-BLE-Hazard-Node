/* Wire format v1, little-endian. Mirrored in dashboard/app.js and docs/FIRMWARE.md */
#include "ble_codec.h"
static void p16(uint8_t *o, uint16_t v){ o[0] = (uint8_t)v; o[1] = (uint8_t)(v >> 8); }
static void p32(uint8_t *o, uint32_t v){ p16(o, (uint16_t)v); p16(o + 2, (uint16_t)(v >> 16)); }
void codec_telemetry(uint8_t o[TEL_LEN], const telemetry_t *t)
{
  o[0] = 1; o[1] = t->state; o[2] = t->severity; o[3] = t->hazard_bits; o[4] = t->status_bits; o[5] = t->env_kind;
  p16(o + 6, (uint16_t)t->temp_cdeg); p32(o + 8, t->env_value);
  p16(o + 12, (uint16_t)t->ax); p16(o + 14, (uint16_t)t->ay); p16(o + 16, (uint16_t)t->az); p16(o + 18, t->event_count);
}
void codec_event(uint8_t o[EVT_LEN], const hz_event_t *e)
{
  p16(o, e->seq); o[2] = e->type; o[3] = e->state; o[4] = e->hazard_bits; o[5] = e->severity; p32(o + 6, e->uptime_s);
}
void codec_diag(uint8_t o[DIAG_LEN], const diag_t *d)
{
  p32(o, d->uptime_s); p16(o + 4, d->irq); p16(o + 6, d->wake); p16(o + 8, d->i2c_err); p16(o + 10, d->i2c_rec);
  p16(o + 12, d->samples); o[14] = d->mpu_id; o[15] = d->env_id;
}

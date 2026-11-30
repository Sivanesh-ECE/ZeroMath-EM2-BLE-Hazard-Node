#include "hazard_classifier.h"
#include "app_config.h"
uint32_t hz_mag2(int16_t x, int16_t y, int16_t z){ return (uint32_t)((int32_t)x * x) + (uint32_t)((int32_t)y * y) + (uint32_t)((int32_t)z * z); }
bool hz_tilt_ge(int16_t x, int16_t y, int16_t z, uint32_t t2)
{
  uint32_t h2 = (uint32_t)((int32_t)x * x) + (uint32_t)((int32_t)y * y), z2 = (uint32_t)((int32_t)z * z);
  return ((uint64_t)h2 * 1024u) >= ((uint64_t)z2 * t2);       /* tan^2(theta) >= tan^2(limit) */
}
void hz_init(hz_ctx_t *c){ *c = (hz_ctx_t){ .state = HZ_NORMAL }; }

hz_result_t hz_evaluate(hz_ctx_t *c, const hz_input_t *in)
{
  uint8_t bits = 0; bool crit = false;
  if (in->motion_irq) { bits |= HZ_BIT_MOTION; }
  if (in->accel_valid) {
    uint32_t m2 = hz_mag2(in->ax, in->ay, in->az);
    bool stat = (m2 >= APP_STATIC_MAG2_MIN) && (m2 <= APP_STATIC_MAG2_MAX);
    if (stat) { c->tilt = hz_tilt_ge(in->ax, in->ay, in->az, c->tilt ? APP_TILT_EXIT_TAN2_Q10 : APP_TILT_ENTER_TAN2_Q10); }
    else if (in->motion_irq) { bits |= HZ_BIT_SHOCK; }        /* tilt unknown while dynamic: keep previous */
  }
  if (c->tilt) { bits |= HZ_BIT_TILT; }
  if (in->env_valid) {
    int16_t t = in->env.temp_cdeg;
    c->thi = c->thi ? (t >= APP_TEMP_HI_CLR_CDEG) : (t >= APP_TEMP_HI_SET_CDEG);
    c->tlo = c->tlo ? (t <= APP_TEMP_LO_CLR_CDEG) : (t <= APP_TEMP_LO_SET_CDEG);
    if (t >= APP_TEMP_CRIT_HI_CDEG || t <= APP_TEMP_CRIT_LO_CDEG) { crit = true; }
    if (in->env.kind == ENV_KIND_PRESSURE_PA) {
      uint32_t p = in->env.value;
      c->prs = c->prs ? (p < APP_PRESS_LO_SET_PA + APP_PRESS_HYST_PA || p > APP_PRESS_HI_SET_PA - APP_PRESS_HYST_PA)
                      : (p < APP_PRESS_LO_SET_PA || p > APP_PRESS_HI_SET_PA);
    } else {
      c->rh = c->rh ? (in->env.value >= APP_RH_HI_CLR_CPCT) : (in->env.value >= APP_RH_HI_SET_CPCT);
    }
  }
  if (c->thi) { bits |= HZ_BIT_TEMP_HI; }
  if (c->tlo) { bits |= HZ_BIT_TEMP_LO; }
  if (c->prs) { bits |= HZ_BIT_PRESSURE; }
  if (c->rh)  { bits |= HZ_BIT_HUMIDITY; }
  if (in->mpu_fault || in->env_fault) { bits |= HZ_BIT_FAULT; }

  hz_state_t raw = HZ_NORMAL;
  if (bits & (HZ_BIT_MOTION | HZ_BIT_PRESSURE | HZ_BIT_FAULT)) { raw = HZ_WARNING; }
  if (bits & (HZ_BIT_TILT | HZ_BIT_SHOCK | HZ_BIT_TEMP_HI | HZ_BIT_TEMP_LO | HZ_BIT_HUMIDITY)) { raw = HZ_HAZARD; }
  if (crit || ((bits & HZ_BIT_TILT) && (bits & HZ_BIT_SHOCK))) { raw = HZ_CRITICAL; }

  hz_result_t r = { .prev = c->state };
  if (raw >= c->state) { if (raw > c->state) { r.escalated = true; } c->state = raw; c->clean = 0; c->latched |= bits; }
  else if (++c->clean >= APP_RECOVERY_SAMPLES) { c->state = raw; c->clean = 0; c->latched = bits; }  /* recovery */
  r.state = c->state; r.bits = (uint8_t)(bits | c->latched); r.changed = (r.state != r.prev);
  return r;
}

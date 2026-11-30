/* Zero-Math EM2 hardware-interrupt hazard node: deferred event processing in main context only. */
#include "app.h"
#include "app_config.h"
#include "app_events.h"
#include "app_trace.h"
#include "sl_bt_api.h"
#include "sl_sleeptimer.h"
#include "mpu6050.h"
#include "env_sensor.h"
#include "i2c_bus.h"
#include "gpio_irq.h"
#include "power_mgr.h"
#include "hazard_classifier.h"
#include "ble_telemetry.h"

static sl_sleeptimer_timer_handle_t t_env, t_conv, t_rec;
static bool rec_running, conv_pending;
static hz_ctx_t hz;
static telemetry_t tel;
static diag_t dg;
static hz_input_t in;                         /* cached last inputs */
static uint16_t ev_seq;

static void cb_env(sl_sleeptimer_timer_handle_t *h, void *d){ (void)h; (void)d; events_post(EV_ENV_TIMER); }
static void cb_conv(sl_sleeptimer_timer_handle_t *h, void *d){ (void)h; (void)d; events_post(EV_ENV_READY); }
static void cb_rec(sl_sleeptimer_timer_handle_t *h, void *d){ (void)h; (void)d; events_post(EV_REC_TIMER); }

void sl_bt_on_event(sl_bt_msg_t *evt){ ble_on_event(evt); }

static void refresh_diag(void)
{
  dg.uptime_s = power_mgr_uptime_s(); dg.irq = gpio_irq_count();
  dg.i2c_err = i2c_bus_error_count(); dg.i2c_rec = i2c_bus_recovery_count();
}
static void publish(uint8_t type, const hz_result_t *r, bool emit_event)
{
  tel.state = (uint8_t)r->state; tel.severity = (uint8_t)r->state; tel.hazard_bits = r->bits;
  tel.status_bits = (uint8_t)((in.env_valid ? ST_ENV_VALID : 0) | (in.mpu_fault ? ST_MPU_FAULT : 0) | (in.env_fault ? ST_ENV_FAULT : 0));
  tel.env_kind = in.env.kind; tel.temp_cdeg = in.env.temp_cdeg; tel.env_value = in.env.value;
  tel.ax = in.ax; tel.ay = in.ay; tel.az = in.az;
  refresh_diag();
  if (emit_event) {
    tel.event_count++;
    hz_event_t e = { ++ev_seq, type, tel.state, r->bits, tel.severity, dg.uptime_s };
    ble_publish_event(&e);
    TRACE_I("EVT %u type=%u state=%u bits=0x%02x T=%d.%02dC\n", e.seq, type, tel.state, r->bits, in.env.temp_cdeg / 100, (in.env.temp_cdeg < 0 ? -in.env.temp_cdeg : in.env.temp_cdeg) % 100);
  }
  ble_publish(&tel, &dg);
  if (r->escalated && r->state >= HZ_HAZARD) { ble_hazard_adv_window(); }
  /* fast re-sample only while not NORMAL (recovery needs APP_RECOVERY_SAMPLES clean samples) */
  if (r->state != HZ_NORMAL && !rec_running) {
    rec_running = (sl_sleeptimer_start_periodic_timer_ms(&t_rec, APP_RECOVERY_PERIOD_S * 1000u, cb_rec, 0, 0, 0) == SL_STATUS_OK);
  } else if (r->state == HZ_NORMAL && rec_running) {
    (void)sl_sleeptimer_stop_timer(&t_rec); rec_running = false;
  }
}
static void evaluate_and_publish(uint8_t type, bool motion)
{
  in.motion_irq = motion;
  hz_result_t r = hz_evaluate(&hz, &in);
  uint8_t t = type;
  if (type == EVT_SAMPLE && r.changed) { t = (r.state < r.prev) ? EVT_RECOVERY : EVT_SAMPLE; }
  if (in.mpu_fault || in.env_fault) { if (r.changed) { t = EVT_FAULT; } }
  publish(t, &r, motion || r.changed);
}
static void read_accel(void)
{
  sl_status_t s = mpu6050_read_accel(&in.ax, &in.ay, &in.az);
  in.accel_valid = (s == SL_STATUS_OK); in.mpu_fault = !in.accel_valid;
}
static void handle_mpu_irq(void)
{
  uint8_t st = 0;
  sl_status_t s = mpu6050_read_int_status(&st);                 /* clears the latched INT line */
  if (s != SL_STATUS_OK) { in.mpu_fault = true; evaluate_and_publish(EVT_FAULT, false); return; }
  if (st & MPU_INT_MOT_BIT) { read_accel(); evaluate_and_publish(EVT_MOTION, true); }
}
static void start_conversion(void)
{
  if (conv_pending) { return; }
  if (env_start() == SL_STATUS_OK &&
      sl_sleeptimer_start_timer_ms(&t_conv, APP_ENV_CONVERSION_MS, cb_conv, 0, 0, 0) == SL_STATUS_OK) { conv_pending = true; return; }
  in.env_fault = true; in.env_valid = false; evaluate_and_publish(EVT_FAULT, false);
}
static void finish_conversion(void)
{
  conv_pending = false;
  env_sample_t s; sl_status_t st = env_read(&s);
  if (st == SL_STATUS_OK) { in.env = s; in.env_valid = true; in.env_fault = false; dg.samples++; }
  else { in.env_valid = false; in.env_fault = true; }
  read_accel();
  evaluate_and_publish(EVT_SAMPLE, false);
  if (gpio_irq_mpu_pin_high()) { events_post(EV_MPU_IRQ); }      /* lost-edge recovery: INT still asserted */
}

void app_init(void)
{
  power_mgr_init(); hz_init(&hz);
  sl_status_t s = mpu6050_init(&dg.mpu_id);
  in.mpu_fault = (s != SL_STATUS_OK);
  TRACE_I("MPU6050 id=0x%02x init=0x%lx\n", dg.mpu_id, (unsigned long)s);
  s = env_init(&dg.env_id);
  in.env_fault = (s != SL_STATUS_OK);
  TRACE_I("ENV id=0x%02x init=0x%lx\n", dg.env_id, (unsigned long)s);
  gpio_irq_init();
#if APP_ENV_PERIOD_S > 0
  (void)sl_sleeptimer_start_periodic_timer_ms(&t_env, APP_ENV_PERIOD_S * 1000u, cb_env, 0, 0, 0);
#endif
  events_post(EV_ENV_TIMER);                                   /* first sample */
  if (gpio_irq_mpu_pin_high()) { events_post(EV_MPU_IRQ); }
  TRACE_I("Armed: waiting for MPU6050 INT (EM2)\n");
}

void app_process_action(void)
{
  uint32_t ev = events_take();
  if (!ev) { return; }
  dg.wake++;
  uint8_t cmd = ble_take_command();
  if (cmd == BLE_CMD_CLEAR) { hz_init(&hz); uint8_t d; (void)mpu6050_read_int_status(&d); }
  if (ev & EV_MPU_IRQ) { handle_mpu_irq(); }
  if (ev & (EV_ENV_TIMER | EV_REC_TIMER | EV_FORCE)) { start_conversion(); }
  if (ev & EV_ENV_READY) { finish_conversion(); }
}

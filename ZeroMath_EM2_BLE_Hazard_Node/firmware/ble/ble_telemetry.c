#include "ble_telemetry.h"
#include "app_config.h"
#include "app_events.h"
#include "app_trace.h"
#include "gatt_db.h"
#include <string.h>
#define ADV_UNIT(ms) ((uint32_t)((ms) * 1000u / 625u))
static uint8_t s_adv = 0xFF, s_conn = 0xFF, s_cmd;
static bool s_boot, s_connected, s_hazard_mode;
static uint8_t s_state, s_bits; static int16_t s_temp;

bool ble_connected(void){ return s_connected; }
uint8_t ble_take_command(void){ uint8_t c = s_cmd; s_cmd = 0; return c; }

static void adv_set_payload(void)
{
  const uint8_t uuid[16] = APP_SVC_UUID_LE; uint8_t ad[31]; uint8_t n = 0;
  ad[n++] = 2; ad[n++] = 0x01; ad[n++] = 0x06;                          /* Flags: LE General Discoverable, no BR/EDR */
  ad[n++] = 17; ad[n++] = 0x07; memcpy(&ad[n], uuid, 16); n += 16;      /* Complete 128-bit service UUID */
  ad[n++] = 7; ad[n++] = 0xFF; ad[n++] = 0xFF; ad[n++] = 0xFF;         /* Mfr data, company 0xFFFF (test/internal use) */
  ad[n++] = s_state; ad[n++] = s_bits; ad[n++] = (uint8_t)s_temp; ad[n++] = (uint8_t)((uint16_t)s_temp >> 8);
  uint8_t sr[2 + sizeof(APP_DEVICE_NAME)]; uint8_t m = 0; const uint8_t nl = sizeof(APP_DEVICE_NAME) - 1;
  sr[m++] = (uint8_t)(nl + 1); sr[m++] = 0x09; memcpy(&sr[m], APP_DEVICE_NAME, nl); m += nl;
  (void)sl_bt_legacy_advertiser_set_data(s_adv, 0, n, ad);
  (void)sl_bt_legacy_advertiser_set_data(s_adv, 1, m, sr);
}
static void adv_start(bool hazard)
{
  if (s_adv == 0xFF || s_connected || !s_boot) { return; }
  (void)sl_bt_advertiser_stop(s_adv);
  s_hazard_mode = hazard;
  uint32_t iv = ADV_UNIT(hazard ? APP_ADV_HAZARD_INTERVAL_MS : APP_ADV_IDLE_INTERVAL_MS);
  uint16_t dur = hazard ? (APP_ADV_HAZARD_WINDOW_S * 100u) : (APP_ADV_IDLE_ENABLE ? 0u : APP_BOOT_ADV_WINDOW_S * 100u);
  (void)sl_bt_advertiser_set_timing(s_adv, iv, iv, dur, 0);
  adv_set_payload();
  sl_status_t s = sl_bt_legacy_advertiser_start(s_adv, sl_bt_legacy_advertiser_connectable);
  if (s != SL_STATUS_OK) { TRACE_W("adv start fail 0x%lx\n", (unsigned long)s); }
}
void ble_hazard_adv_window(void){ adv_start(true); }

void ble_publish(const telemetry_t *t, const diag_t *d)
{
  uint8_t b[TEL_LEN], g[DIAG_LEN];
  telemetry_t x = *t; if (s_connected) { x.status_bits |= ST_CONNECTED; }
  s_state = t->state; s_bits = t->hazard_bits; s_temp = t->temp_cdeg;
  codec_telemetry(b, &x); codec_diag(g, d);
  (void)sl_bt_gatt_server_write_attribute_value(gattdb_diagnostics, 0, DIAG_LEN, g);
  (void)sl_bt_gatt_server_write_attribute_value(gattdb_telemetry, 0, TEL_LEN, b);
  if (s_connected) { (void)sl_bt_gatt_server_notify_all(gattdb_telemetry, TEL_LEN, b); }
}
void ble_publish_event(const hz_event_t *e)
{
  uint8_t b[EVT_LEN]; codec_event(b, e);
  (void)sl_bt_gatt_server_write_attribute_value(gattdb_event, 0, EVT_LEN, b);
  if (s_connected) { (void)sl_bt_gatt_server_notify_all(gattdb_event, EVT_LEN, b); }
}
void ble_on_event(sl_bt_msg_t *evt)
{
  switch (SL_BT_MSG_ID(evt->header)) {
    case sl_bt_evt_system_boot_id:
      if (sl_bt_advertiser_create_set(&s_adv) != SL_STATUS_OK) { TRACE_W("adv create fail\n"); return; }
      s_boot = true; adv_start(false); TRACE_I("BLE ready, advertising\n"); break;
    case sl_bt_evt_connection_opened_id:
      s_connected = true; s_conn = evt->data.evt_connection_opened.connection;
      /* 100-200 ms interval, slave latency 4, 6 s timeout: lower radio duty while connected */
      (void)sl_bt_connection_set_parameters(s_conn, 80, 160, 4, 600, 0, 0xFFFF);
      events_post(EV_FORCE); break;
    case sl_bt_evt_connection_closed_id:
      s_connected = false; s_conn = 0xFF; adv_start(s_state != 0); break;
    case sl_bt_evt_advertiser_timeout_id:                              /* window ended */
      if (!s_connected && APP_ADV_IDLE_ENABLE) { adv_start(false); }
      break;
    case sl_bt_evt_gatt_server_characteristic_status_id: {
      const sl_bt_evt_gatt_server_characteristic_status_t *c = &evt->data.evt_gatt_server_characteristic_status;
      if (c->characteristic == gattdb_telemetry && c->status_flags == sl_bt_gatt_server_client_config
          && c->client_config_flags != 0) { events_post(EV_FORCE); }   /* push fresh sample on subscribe */
      break; }
    case sl_bt_evt_gatt_server_attribute_value_id: {
      const sl_bt_evt_gatt_server_attribute_value_t *a = &evt->data.evt_gatt_server_attribute_value;
      if (a->attribute == gattdb_control && a->value.len >= 1) {
        s_cmd = a->value.data[0]; events_post(EV_FORCE);
      }
      break; }
    default: break;
  }
}

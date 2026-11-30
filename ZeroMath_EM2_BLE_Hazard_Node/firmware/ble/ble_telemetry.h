#pragma once
#include <stdbool.h>
#include "sl_bt_api.h"
#include "ble_codec.h"
#define BLE_CMD_CLEAR  0x01   /* re-arm: clear latched flags, re-read MPU INT status */
#define BLE_CMD_SAMPLE 0x02   /* sample now */
void ble_on_event(sl_bt_msg_t *evt);          /* call from sl_bt_on_event() */
void ble_publish(const telemetry_t *t, const diag_t *d);   /* update GATT values + notify */
void ble_publish_event(const hz_event_t *e);
void ble_hazard_adv_window(void);             /* fast connectable advertising for APP_ADV_HAZARD_WINDOW_S */
bool ble_connected(void);
uint8_t ble_take_command(void);               /* 0 = none */

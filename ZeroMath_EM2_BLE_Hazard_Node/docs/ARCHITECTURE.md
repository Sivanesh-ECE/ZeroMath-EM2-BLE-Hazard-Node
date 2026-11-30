# Architecture

```
MPU6050 --INT(PC00, rising, latched)--> GPIO EXTI0 (GPIO_EVEN_IRQ) --ISR: clear, count, atomic flag--> wake EM2
   main loop (EM0): events_take() -> I2C: INT_STATUS (clears latch) -> accel -> integer classify -> BLE publish -> sleep (EM2)
sleeptimer 60 s / 5 s(recovery) -> flag -> env_start() -> 20 ms one-shot timer -> env_read() -> classify -> publish
```
Modules: `drivers/` (i2c_bus, mpu6050, bmp280|sht31), `irq/gpio_irq`, `power/power_mgr`, `processing/hazard_classifier`, `ble/ble_telemetry+codec`, `app/app`.

## Interrupt flow & race safety
1. ISR does only `GPIO_IntClear`, counter++, `__atomic_fetch_or(events)`.
2. `app_sleep_on_isr_exit()` returns WAKEUP when flags set, so the SDK main loop runs `app_process_action()`.
3. `app_is_ok_to_sleep()` returns false while flags are pending; the SDK re-checks it with interrupts masked just before WFI ⇒ no lost wake-up.
4. Latched INT (INT_PIN_CFG=0x20) stays high until INT_STATUS read. If an I²C error prevented the clear, no new edge occurs; every sample checks the pin level and re-posts the event (lost-edge recovery).
5. All I²C/BLE calls run in main context only.

## Hazard classifier (integer only)
States NORMAL/WARNING/HAZARD/CRITICAL. Tilt ≥45° (enter) / <40° (exit), static gate 0.5–1.5 g, temp 2–8 °C window with 0.5 °C hysteresis (CRIT ≥10 °C or ≤0 °C), pressure 70–106 kPa (WARNING), RH ≥80 % (Path B), motion IRQ (WARNING), tilt+shock (CRITICAL), sensor fault (WARNING). Step-down requires 3 consecutive clean samples (5 s apart); escalation is immediate. Flags stay latched until state falls.

## GATT (service `12345678-1234-5678-1234-56789abcdef0`, little-endian)
| Char (…def?) | Props | Layout |
|---|---|---|
| 1 Telemetry (20 B) | R,N | `ver=1,state,severity,hazBits,statusBits,envKind(1=Pa,2=0.01%RH),i16 temp(0.01°C),u32 env,i16 ax,ay,az,u16 eventCount` |
| 2 Event (10 B) | R,N | `u16 seq,type(1 motion,2 sample,3 recovery,4 fault,5 boot),state,hazBits,severity,u32 uptime_s` |
| 3 Diagnostics (16 B) | R | `u32 uptime_s,u16 irq,wake,i2cErr,i2cRecovered,samples,u8 mpuId,envId` |
| 4 Control (1–2 B) | W | `0x01` clear/re-arm, `0x02` sample now |

hazBits: 1 MOTION, 2 TILT, 4 SHOCK, 8 TEMP_HI, 0x10 TEMP_LO, 0x20 PRESSURE, 0x40 HUMIDITY, 0x80 FAULT. statusBits: 1 env valid, 2 MPU fault, 4 env fault, 8 connected. Telemetry fills the default 20-byte ATT payload exactly (MTU 23).

Advertising: Flags + 128-bit service UUID + manufacturer data (company 0xFFFF test ID: state, flags, temp i16); name `HardHatSafety` in scan response. Idle 1 s (configurable off); 100 ms for 30 s on escalation to HAZARD+. Connection parameters 100–200 ms, latency 4.

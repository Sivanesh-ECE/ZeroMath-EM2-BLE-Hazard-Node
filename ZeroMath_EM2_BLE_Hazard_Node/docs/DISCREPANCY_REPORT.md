# Document Audit & Architecture Decision

Sources: Technical Report (R), Complete Build Guide (G), Architecture Diagram (D).

## A. Discrepancies

| # | Topic | R | G | D | Finding / resolution |
|---|---|---|---|---|---|
| 1 | Environmental sensor | "BMP280" in text | SHT31 | BMP280 @0x76 | **R is internally inconsistent**: text says BMP280, but its code uses SHT31 commands (0x2130, 0x611D…, CRC-8 0x31), I²C address 0x44 and humidity. G is self-consistent for SHT31. **Decision: BMP280 (user instruction + D).** SHT31 kept as selectable Path B. |
| 2 | Vendor | "Sensirion BMP280" | Sensirion SHT31 | – | BMP280 is Bosch. SHT31 is Sensirion. |
| 3 | Measurands | Temp + **RH** from BMP280 | Temp + RH | Temp + **pressure** | BMP280 = temperature + pressure only. **No humidity** (BME280 has it; ID 0x60 is rejected by the driver). Dashboard shows pressure (Path A) or RH (Path B). |
| 4 | Accuracy claims | ±0.2 °C, ±2 %RH | – | – | These are SHT31 figures. BMP280: ≈±1 °C, ≈±1 hPa absolute (datasheet; verify revision). |
| 5 | Sensor HW alert | "BMP280 hardware alert limits", ALERT→PC01 | SHT31 ALERT→PC01 | none | **BMP280 has no alert registers and no interrupt pin.** SHT31 has ALERT, many breakouts don't expose it. Not invented here: BMP280 hazards are found by a slow timer sample (60 s). PC01 is unused. |
| 6 | I²C address | 0x44 | 0x44 | 0x76 | BMP280 = 0x76/0x77 (SDO). 0x44 is SHT31. Config macros per path. |
| 7 | "11,585 LSB comparison in sensor HW" | claimed | – | – | **Not possible.** MPU6050 motion detect: 8-bit MOT_THR (32 mg/LSB, max ≈8.1 g) applied to the *high-pass-filtered* acceleration change. It detects *motion*, not static 45° tilt. R's `MOT_THR=20` (=640 mg) is a jerk threshold, not a 45° angle. |
| 8 | 45° tilt | "raw_ax ≥ 11585" | – | – | Single-axis test only valid when gravity otherwise on Z; misses Y tilt/diagonal. **Firmware uses exact integer test `az² ≤ ax²+ay²`** (tan²θ ≥ 1, no trig, no libm) evaluated after wake, with 40°/45° hysteresis. Valid only when static (0.5–1.5 g gate). |
| 9 | "0.00 ms / zero CPU math" | claimed | "0 cycles" | – | CPU still runs I²C, integer compare, BMP280 integer compensation (64-bit) and BLE. Claim removed; "no floating-point / no trig" retained and true. |
| 10 | Report code vs Studio | `gpioModeInputPullDown`, `│` in source, uninitialised `I2C_TransferSeq`, no I²C init/pin routing, raw `EMU_EnterEM2()` | same | – | `gpioModeInputPullDown` does not exist in Series-2 emlib (use `gpioModeInputPull`, DOUT=0). Stray non-ASCII `│` breaks compilation. `EMU_EnterEM2` bypasses Power Manager and BLE stack timing. **Rewritten.** |
| 11 | BLE call in ISR | `sl_bt_legacy_advertiser_start(0x01,…)` in IRQ | same | – | BT API is not ISR-safe; advertiser set 1 never created. **ISR only posts an atomic flag.** |
| 12 | BLE mode | non-connectable beacon | non-connectable | GATT + dashboard | D requires GATT. **Decision:** connectable advertising (adv payload carries state/flags/temp) + GATT notifications. |
| 13 | "BLE 5.2" | – | – | BLE 5.2 | BG22 stack supports later 5.x; nothing here depends on 5.2 specifically. |
| 14 | Pins | PC00 INT, PC01 ALERT | same | INT→PC00, SCL PD02, SDA PD03 | Consistent for INT. Pin map is **unverified against the EK4314A user guide** — all in `config/app_config.h`. |
| 15 | I²C speed | – | Qwiic default | 400 kHz | Set 400 kHz in I2CSPM instance. Two breakouts' pull-ups + Qwiic pull-ups in parallel may be too strong: check. |
| 16 | Standby current | 3.4 µA total (MCU+MPU+BMP) | 3.4 µA; old design 10.29 µA | EM2 1.4 µA | **Not credible as stated.** EM2 ≈1.4 µA is a datasheet-class MCU figure (verify). MPU6050 in accel-only cycle mode is datasheet-order ≈10 µA at 1.25 Hz (verify). Expect ≥ ~12 µA plus BLE. Treated as *unmeasured claim*. |
| 17 | Battery life | >2.4 y @3.4 µA | 2.4 y both designs | – | Internally inconsistent: 3.4 µA on ~225 mAh ⇒ ≈7.5 y; 2.4 y corresponds to ≈10 µA (the *old* design). Also CR2032 pulse-current/derating not considered. |
| 18 | Latency | MPU INT→MCU <3 µs; <3.5 ms to packet on air | <3.5 ms | – | EM2 wake ≈ tens of µs (datasheet); first adv packet depends on stack/advDelay (0–10 ms). MPU cycle mode adds up to **800 ms** (1.25 Hz) detection latency. Unmeasured. |
| 19 | "12 KB flash saved by no libm" | claimed | – | – | Unverified; check .map file. |
| 20 | Timer wake-ups | "no timers" | "no timers" (fallback LETIMER) | – | With BMP280 (no alert) a timer is **required** for environmental hazards. Tilt/shock stay interrupt-driven. |

## B. Architecture decision

* **Path A (implemented, default):** MPU6050 wake-on-motion INT → PC00 → EM2 wake → deferred I²C → integer classifier → BLE. BMP280 (T+P) sampled every `APP_ENV_PERIOD_S`=60 s, forced mode, 20 ms conversion via one-shot sleeptimer (no busy-wait). Fast 5 s re-sample only while state ≠ NORMAL (recovery).
* **Path B (selectable, `-DAPP_ENV_SENSOR=2`):** SHT31 @0x44, single-shot sampling, CRC-checked, RH hazard. Same classifier/BLE. Exactly one driver is compiled (`#error` otherwise).
* If hardware is unknown: read BMP280 ID reg 0xD0 (0x58 ⇒ A) / SHT31 status (0xF3 2D CRC ⇒ B); the driver reports `SL_STATUS_NOT_FOUND` and the node raises FAULT, never silently mixing drivers.

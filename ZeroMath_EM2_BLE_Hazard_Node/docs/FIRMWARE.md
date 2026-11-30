# Firmware notes

* Boot: `app_init()` → MPU6050 WHO_AM_I=0x68 → config (ACCEL ±2 g/HPF 5 Hz, MOT_THR, MOT_DUR, MOT_DETECT_CTRL 0x15, INT_PIN_CFG 0x20, INT_ENABLE 0x40, PWR_MGMT_2 0x07, PWR_MGMT_1 0x28 cycle) → read-back verify → clear latch → BMP280 ID/calibration → GPIO EXTI → timers.
* MPU6050 registers used (RM-MPU-6000A): 0x1C, 0x1F, 0x20, 0x37, 0x38, 0x3A, 0x3B–0x40, 0x69, 0x6B, 0x6C, 0x75.
* **Known limitation:** in cycle mode accel data refresh at 1.25 Hz (`APP_MPU_LP_WAKE`), so a motion IRQ can lag by ≤0.8 s and the accel sample read after it may be stale; peak shock magnitude is not captured. Raise LP_WAKE (more µA) for faster response.
* BMP280: forced mode, T×1 P×4 (ctrl_meas 0x2D), conversion ≤13.3 ms, 20 ms one-shot timer, 32/64-bit integer compensation per Bosch DS (host-verified with the datasheet example: 25.08 °C, 100653 Pa).
* I²C: SDK `I2CSPM_Transfer` (polled, internal timeout), 3 retries, `I2C_CMD_ABORT` between tries; counters in diagnostics. A permanently stuck SDA (slave holding low) is **not** recovered by 9-clock bit-banging in this version → FAULT flag.
* Logging via `app_log` on VCOM; set `APP_LOG_ENABLE 0` for power measurement.
* Do not add `gpioint`/`sl_simple_button`: they define the same `GPIO_EVEN/ODD_IRQHandler`.

# Test plan & results

## Host tests (executed, `make -C tests`, gcc -Wall -Wextra -Werror, ASan+UBSan) — PASS
`test_hazard`: 24 checks — tilt boundary 44°/45°, Y-axis & diagonal tilt, az=0, overflow bound, hysteresis, recovery after 3 samples, temp/pressure/RH/shock/fault paths, wire-format codec.
`test_registers`: 13 checks — MPU6050 init register values & order (cycle mode last), WHO_AM_I rejection, I²C failure propagation, accel decode; BMP280 Bosch datasheet vector (T=2508, t_fine=128422, P=100653 Pa), calibration parse; SHT31 CRC (0xBEEF→0x92) and conversions.

## Hardware validation matrix (NOT YET RUN)
| ID | Test | Pass criterion | Status |
|---|---|---|---|
| H1 | Flash, VCOM log shows IDs 0x68 / 0x58 | both init OK | pending |
| H2 | Idle silence (LOG on) | no log between 60 s samples | pending |
| H3 | Tap board | `EVT type=1`, state ≥ WARNING, INT edge on scope | pending |
| H4 | Tilt >45° static | TILT flag, HAZARD, 30 s fast adv | pending |
| H5 | Return <40° | NORMAL after 3×5 s | pending |
| H6 | Warm BMP280 >8 °C / cool <2 °C | TEMP_HI/LO, hysteresis | pending |
| H7 | Dashboard connect/notify/sample/clear | values match VCOM | pending |
| H8 | Disconnect → re-advertise | visible in nRF Connect | pending |
| H9 | Unplug MPU/BMP | FAULT flag, no hang, recovers on re-plug+reset | pending |
| H10 | EM2 current / latency | record µA, ms (no claim until measured) | pending |
| H11 | Hold INT high during boot | lost-edge recovery processes it | pending |

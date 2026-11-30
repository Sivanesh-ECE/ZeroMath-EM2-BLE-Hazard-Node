# Power analysis (ESTIMATES — nothing here was measured)

| Contributor | Source | Expectation |
|---|---|---|
| BGM220 EM2 + LFXO/RTC | EFR32BG22 datasheet | ~1–2 µA class (verify) |
| MPU6050 accel-only cycle 1.25 Hz | MPU-6000/6050 datasheet | ~10 µA class (verify rev.) |
| BMP280 sleep | Bosch DS | ~0.1 µA |
| Idle advertising 1 s (default demo) | stack | several µA average — set `APP_ADV_IDLE_ENABLE 0` for deployment |
| 60 s env sample | – | 1440 wake-ups/day, tens of µs-ms each |
| Qwiic/GY-521 regulator & LEDs | boards | **often ≫ chip currents** (mA for LED); measure bare chips/remove LED |

Realistic floor ≈ 12–20 µA ⇒ the report's 3.4 µA / 2.4-year figures are **not supported**. Measurement procedure (also in BUILD_GUIDE §7): Energy Profiler/AEM (kit) or Keysight N6705B at 3.0 V, USB debugger disconnected (use AEM header/battery pin), LOG off, BLE adv off, record EM2 baseline, then INT→first-adv-packet latency with a logic analyser (PC00 vs. RF/GPIO marker or sniffer).

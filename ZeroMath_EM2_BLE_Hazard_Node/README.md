# Zero-Math EM2 Hardware Interrupt & BLE Hazard Telemetry Node
BGM220-EK4314A · Simplicity SDK 2025.6.3 · MPU6050 (INT→PC00) + BMP280 (default) / SHT31 (Path B) · Embedded C · Web Bluetooth dashboard.

Flow: MPU6050 wake-on-motion INT → GPIO IRQ → EM2 wake → deferred I²C → integer hazard classifier → BLE GATT notifications → EM2.
No floating point, no trig. (Not "zero CPU": the CPU runs I²C, integer maths and BLE.)

Start with `docs/DISCREPANCY_REPORT.md` (source-document conflicts and decisions), then `docs/BUILD_GUIDE.md`.

## Verification status
| Feature | Implemented | Host-tested | SDK-build-verified | Hardware-verified |
|---|---|---|---|---|
| MPU6050 driver / register sequence | ✔ | ✔ (mock I²C) | ✘ | ✘ |
| BMP280 driver + compensation | ✔ | ✔ (Bosch datasheet vector) | ✘ | ✘ |
| SHT31 helpers (Path B) / driver | ✔ | helpers ✔ | ✘ | ✘ |
| Integer hazard classifier | ✔ | ✔ | ✘ | ✘ |
| GPIO ISR / EM2 gating | ✔ | ✘ | ✘ | ✘ |
| BLE GATT / advertising / codec | ✔ | codec ✔ | ✘ | ✘ |
| Dashboard | ✔ | JS syntax only | n/a | ✘ |
| Power / latency claims | – | – | – | **unmeasured** |

## Layout
`config/` tunables & pins · `firmware/{app,drivers,irq,power,processing,ble}` · `gatt/` btconf · `dashboard/` · `docs/` · `tests/` (`make -C tests`) · `zero_math_node.slcp` (hand-written, not generator-verified).

## Key limitations
BMP280 has no hardware alert → 60 s timer sampling; MPU6050 motion-detect ≠ static tilt (tilt is evaluated in firmware after wake); cycle-mode latency ≤0.8 s; pin map unverified against kit guide; current/latency figures from the source report are unsupported (see docs/POWER_ANALYSIS.md).

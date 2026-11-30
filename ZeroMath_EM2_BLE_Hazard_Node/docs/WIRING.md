# Wiring (verify against BGM220-EK4314A user guide before powering)

| Signal | Explorer Kit | MPU6050 (GY-521) | BMP280 | Note |
|---|---|---|---|---|
| 3V3 / GND | Qwiic 3V3/GND | VCC/GND | VCC/GND | 3.3 V only |
| SCL | PD02 (Qwiic) | SCL | SCL | 400 kHz |
| SDA | PD03 (Qwiic) | SDA | SDA | |
| INT | **PC00** (header, EXTI0 even) | INT | – | active-high, push-pull, latched |
| Address | – | AD0=GND → 0x68 | SDO=GND → 0x76 (VCC → 0x77) | no conflict |
| CSB | – | – | tie to VCC (I²C mode) | |

Path B: SHT31 on 0x44 replaces BMP280 (never fit both drivers). Check the board for I²C pull-up resistors (GY-521, BMP280, Qwiic each have some); if bus > ~2 kΩ equivalent problems appear, remove extras. Confirm the breakout really carries a BMP280 (chip ID 0x58), many "BMP280" modules are BME280 (0x60) and will be rejected on purpose.

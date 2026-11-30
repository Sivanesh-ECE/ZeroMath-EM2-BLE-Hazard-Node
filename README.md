# ZeroMath EM2 Hardware Interrupt & BLE Hazard Telemetry Node

**Low-Power Embedded Hazard Monitoring Using Hardware Interrupts, EM2 Sleep Management and Bluetooth Low Energy**

<p align="center">
  **Target Platform:** Silicon Labs BGM220-EK4314A Explorer Kit  
  **Microcontroller:** EFR32BG22 (BGM220P)  
  **Development Environment:** Simplicity Studio 5  
  **SDK:** Simplicity SDK 2025.6.3  
  **Programming Language:** Embedded C  
  **Communication:** Bluetooth Low Energy (BLE)
</p>

---

## 1. Project Overview

ZeroMath EM2 is a low-power embedded hazard telemetry node designed around hardware-assisted motion detection, interrupt-driven processing, energy-efficient sleep management and Bluetooth Low Energy communication.

The system uses an MPU6050 accelerometer to detect motion events through its hardware interrupt output. The interrupt wakes the EFR32BG22 microcontroller from Energy Mode 2 (EM2), allowing the firmware to process sensor data, classify potential hazards using integer-based algorithms and publish telemetry through a custom BLE GATT service.

An environmental sensor provides temperature and pressure measurements using the default BMP280 configuration. An alternative SHT31 configuration is also included for temperature and relative-humidity monitoring.

The design minimizes unnecessary processor activity by keeping interrupt service routines short, deferring I²C and BLE operations to the main application context, and allowing the Silicon Labs Power Manager to control low-power entry.

The project also includes a Web Bluetooth dashboard for monitoring telemetry, hazard states, diagnostic information and event history.

## 2. Engineering Objectives

- Implement hardware-based motion detection using the MPU6050 interrupt mechanism.
- Wake the EFR32BG22 from EM2 in response to GPIO interrupt events.
- Minimize processor activity during normal monitoring conditions.
- Perform hazard classification using integer-based calculations without floating-point mathematics or trigonometric functions.
- Implement BLE advertising, GATT telemetry and notification-based communication.
- Monitor environmental conditions through a configurable sensor interface.
- Provide diagnostic counters and event reporting for system observability.
- Develop a browser-based dashboard for live monitoring and device interaction.

## 3. System Architecture

```text
             SENSOR INPUTS
                   |
          +--------+---------+
          |                  |
       MPU6050          Environmental
     Accelerometer        Sensor
          |             BMP280 / SHT31
          |                  |
    Motion Detection      Periodic I2C
          |
      INT Output
          |
     GPIO EXTI
          |
    EM2 Wake-up
          |
   Application Main Loop
          |
     I2C Data Acquisition
          |
   Integer Hazard Classifier
          |
   +------+------+---------+
   |             |         |
  NORMAL       WARNING   HAZARD/
                         CRITICAL
   |
   +---------------------+
                         |
                 BLE Telemetry
                         |
                Custom GATT Service
                         |
                 Web Bluetooth
                    Dashboard
```

**Power-management path:** The application returns to an eligible low-power state when no pending events or scheduled application work require processing. The Silicon Labs Power Manager controls sleep entry, with EM2 configured as the intended lowest permitted energy mode.

## 4. Hardware Platform

| Component | Function |
|---|---|
| Silicon Labs BGM220-EK4314A | Main embedded processing and BLE platform |
| EFR32BG22 | ARM Cortex-M33-based wireless SoC |
| MPU6050 | Motion detection and acceleration measurement |
| BMP280 | Temperature and atmospheric pressure measurement |
| SHT31 (optional) | Temperature and relative-humidity measurement |
| I²C interface | Sensor communication |
| GPIO interrupt | MPU6050 event notification |
| BLE radio | Wireless telemetry and device communication |

### Default sensor configuration

- MPU6050 I²C address: `0x68` (AD0 low)
- BMP280 I²C address: `0x76` (SDO low)
- SHT31 I²C address: `0x44`
- I²C clock configuration: 400 kHz
- MPU6050 interrupt input: PC00 (verify against the board documentation before wiring)
- I²C SCL/SDA: PD02/PD03 (verify against the board documentation before wiring)

The BMP280 is the default environmental sensor. The SHT31 driver is retained as an alternative compile-time configuration; the two sensor configurations are not intended to operate simultaneously.

## 5. Firmware Architecture

The firmware is divided into independent modules to support maintainability, testing and future extension.

| Module | Responsibility |
|---|---|
| `app/` | Application initialization, event processing and scheduling |
| `drivers/` | MPU6050, BMP280, SHT31 and I²C interfaces |
| `irq/` | GPIO interrupt configuration and event signalling |
| `power/` | EM2 sleep policy and event-aware sleep gating |
| `processing/` | Integer-based hazard classification |
| `ble/` | BLE telemetry, advertising and binary data encoding |
| `config/` | Sensor selection, pin definitions and operating thresholds |
| `gatt/` | Custom Bluetooth GATT database |

### Interrupt-driven processing

The MPU6050 is configured for motion detection and its interrupt output is connected to a GPIO interrupt input.

The interrupt service routine performs only essential operations:

1. Clears the GPIO interrupt.
2. Updates the interrupt counter.
3. Posts an application event.
4. Allows the application main loop to resume.

I²C transactions, sensor processing and BLE operations are deferred to the main application context. This avoids performing Bluetooth stack operations or lengthy sensor transactions inside the interrupt service routine.

### Energy Mode 2 management

The project uses the Silicon Labs Power Manager rather than directly entering EM2 through an uncoordinated low-level sleep call.

The application implements sleep eligibility and interrupt-exit hooks to ensure pending application events are processed before the processor returns to sleep.

## 6. Integer-Based Hazard Classification

A key design objective is to avoid floating-point calculations and trigonometric functions in the hazard-classification path.

The firmware evaluates acceleration data using integer arithmetic.

### Static tilt classification

For a sufficiently static acceleration measurement, the firmware evaluates:

\[
a_z^2 \leq a_x^2+a_y^2
\]

This corresponds to a tilt threshold of 45° relative to the reference axis.

The implementation uses:

- 45° threshold for entering the tilt condition.
- 40° threshold for clearing the tilt condition.
- Acceleration magnitude gating between 0.5 g and 1.5 g.
- Integer arithmetic and squared comparisons.
- Hysteresis to reduce unstable state transitions.

Tilt classification is performed in firmware after sensor data acquisition. The MPU6050 motion interrupt itself is not a direct static-angle detector.

### Hazard states

| State | Description |
|---|---|
| NORMAL | No currently classified hazard |
| WARNING | Motion, pressure or sensor fault condition |
| HAZARD | Tilt, shock or configured environmental threshold violation |
| CRITICAL | Critical temperature condition or combined tilt and shock |

The classifier also implements state escalation, recovery sampling and hazard-bit latching.

**Note:** These are engineering classification states, not certified safety determinations.

## 7. Environmental Monitoring

### Default configuration — BMP280

The BMP280 driver supports:

- Temperature acquisition.
- Atmospheric pressure acquisition.
- Forced-mode measurements.
- Sensor calibration data parsing.
- Integer-based temperature and pressure compensation.
- Periodic sampling.

Because the BMP280 does not provide the hardware alert functionality described in some source design material, environmental monitoring is implemented through scheduled sampling.

Default environmental sampling interval: 60 seconds.

### Alternative configuration — SHT31

An alternative SHT31 driver is included for applications requiring:

- Temperature measurements.
- Relative-humidity measurements.
- CRC-8 validation of sensor responses.

The sensor selection is controlled through `config/app_config.h`.

## 8. Bluetooth Low Energy Communication

The project implements a custom BLE GATT service for device monitoring and control.

**Custom service UUID:**

`12345678-1234-5678-1234-56789abcdef0`

| Characteristic | UUID suffix | Properties | Purpose |
|---|---|---|---|
| Telemetry | `...def1` | Read / Notify | Sensor data and hazard state |
| Hazard Event | `...def2` | Read / Notify | Event history information |
| Diagnostics | `...def3` | Read | Device and sensor diagnostics |
| Control | `...def4` | Write | Sampling and clear/re-arm commands |

### BLE functionality

- Connectable BLE advertising.
- Custom service identification.
- Telemetry notifications.
- Hazard-event notifications.
- Device diagnostic information.
- Remote sample request.
- Clear/re-arm command.
- Configurable advertising intervals.
- Advertising behaviour after disconnection.

The advertising payload includes the service UUID and a compact manufacturer-data field. The company identifier `0xFFFF` is used as a test/internal identifier and must be replaced with an appropriately assigned identifier before commercial deployment.

## 9. Web Bluetooth Dashboard

A browser-based dashboard is included in the `dashboard/` directory.

The dashboard provides:

- BLE device connection and disconnection.
- Current hazard state.
- Temperature monitoring.
- Pressure or humidity display depending on sensor configuration.
- Raw acceleration values.
- Tilt status.
- Event history.
- Diagnostic counters.
- Manual sampling.
- Clear/re-arm control.
- CSV event export.

The dashboard is implemented using HTML, CSS and JavaScript with the Web Bluetooth API.

A compatible browser and HTTPS or localhost context are required for Web Bluetooth access.

## 10. Development Environment

| Tool / Technology | Configuration |
|---|---|
| IDE | Simplicity Studio 5 |
| SDK | Simplicity SDK 2025.6.3 |
| Target | BGM220-EK4314A |
| MCU | EFR32BG22 |
| Language | Embedded C |
| Build system | Silicon Labs project tooling |
| Sensor interface | I²C |
| Wireless protocol | Bluetooth Low Energy |
| Dashboard | HTML, CSS, JavaScript |
| Host testing | GCC, AddressSanitizer, UndefinedBehaviorSanitizer |

## 11. Repository Structure

```text
ZeroMath_EM2_BLE_Hazard_Node/
│
├── config/
│   └── app_config.h
│
├── firmware/
│   ├── app/
│   ├── drivers/
│   ├── irq/
│   ├── power/
│   ├── processing/
│   └── ble/
│
├── gatt/
│   └── gatt_configuration.btconf
│
├── dashboard/
│   ├── index.html
│   ├── app.js
│   └── style.css
│
├── docs/
│   ├── ARCHITECTURE.md
│   ├── BUILD_GUIDE.md
│   ├── DISCREPANCY_REPORT.md
│   ├── FIRMWARE.md
│   ├── POWER_ANALYSIS.md
│   ├── TEST_PLAN.md
│   └── WIRING.md
│
├── tests/
│   ├── test_hazard.c
│   ├── test_registers.c
│   ├── mock_i2c_bus.c
│   └── Makefile
│
├── zero_math_node.slcp
├── THIRD_PARTY_NOTICES.md
├── LICENSE
└── README.md
```

## 12. Verification and Test Status

Host-side tests were executed using GCC with strict compiler warnings and AddressSanitizer/UndefinedBehaviorSanitizer enabled.

**Latest host test execution: PASS**

| Test suite | Checks | Result |
|---|---:|---|
| Hazard classification and BLE codec | 24 | PASS |
| Sensor register and driver tests | 13 | PASS |
| **Total** | **37** | **PASS** |

The tests cover:

- Tilt threshold boundaries and hysteresis.
- Acceleration-axis and diagonal tilt cases.
- Hazard-state escalation and recovery.
- Temperature, pressure and humidity classification paths.
- Sensor fault handling.
- BLE telemetry encoding.
- MPU6050 register initialization and data decoding.
- BMP280 compensation using a datasheet reference vector.
- SHT31 CRC and conversion helpers.

### Hardware validation status

The following activities remain pending physical-board verification:

- Silicon Labs SDK project generation and complete target compilation.
- Firmware flashing and serial-console verification.
- MPU6050 interrupt and EM2 wake-up behaviour.
- Physical sensor wiring and identification.
- BLE advertising, connection and notification testing.
- Dashboard interaction with the actual device.
- Measured current consumption and interrupt-to-radio latency.

The project has not been represented as hardware-validated or SDK-build-verified.

## 13. Power and Performance Considerations

The design targets low-power operation through:

- MPU6050 hardware motion detection.
- Interrupt-driven application wake-up.
- Deferred processing outside the ISR.
- EM2 sleep eligibility management.
- Periodic environmental sampling.
- Configurable BLE advertising behaviour.
- Integer-based sensor processing.

Power consumption and event-response latency have not yet been measured on the target hardware.

The estimates in `docs/POWER_ANALYSIS.md` are design expectations, not measured performance results. Actual consumption will depend on the development board, sensor breakout circuitry, LEDs, BLE advertising and connected-device configuration.

## 14. Known Limitations

- The project descriptor is hand-written and has not been verified through Simplicity Studio project generation.
- The board pin mapping must be confirmed against the official BGM220-EK4314A documentation.
- MPU6050 low-power cycle mode operates at the configured 1.25 Hz rate by default; motion detection and subsequent acceleration sampling may therefore have latency.
- Peak impact acceleration is not guaranteed to be captured by the current low-power sampling approach.
- BMP280 environmental conditions are detected through periodic sampling, not a hardware alert output.
- A permanently stuck I²C bus is not recovered through GPIO clock-pulse bus clearing in the current implementation.
- Power consumption and BLE response latency require physical measurement.
- The current hazard thresholds are configurable engineering values and require application-specific calibration.

## 15. Future Development

Potential future improvements include:

- Hardware measurement and optimization of EM2 current consumption.
- Improved impact-event capture and motion sampling strategy.
- More robust I²C bus recovery.
- Configurable sensor thresholds through BLE.
- Secure BLE communication and device authentication.
- Persistent event logging.
- Production-grade device identity and provisioning.
- Expanded automated hardware-in-the-loop testing.

## 16. Build and Execution

Refer to the following documentation before attempting target deployment:

- `docs/DISCREPANCY_REPORT.md` — source-document discrepancies and engineering decisions.
- `docs/BUILD_GUIDE.md` — Simplicity Studio project setup, components, build and flashing procedure.
- `docs/WIRING.md` — sensor wiring and I²C configuration.
- `docs/TEST_PLAN.md` — host tests and hardware validation matrix.
- `docs/POWER_ANALYSIS.md` — power assumptions and measurement procedure.

Host tests can be executed from the repository root using:

```bash
make -C tests
```

For target firmware deployment, use the Silicon Labs Simplicity Studio 5 workflow described in `docs/BUILD_GUIDE.md`.

---

## 17. Project Summary

ZeroMath EM2 demonstrates an embedded architecture combining hardware-assisted motion detection, event-driven processing, low-power energy management, integer-based hazard classification and BLE telemetry.

The project emphasizes separation of interrupt handling from application processing, modular sensor drivers, custom GATT communication, diagnostic visibility and host-side verification.

It provides a foundation for further development of low-power wireless sensing nodes for industrial monitoring, wearable safety systems and battery-operated embedded applications.

**Project:** ZeroMath EM2 Hardware Interrupt & BLE Hazard Telemetry Node  
**Platform:** Silicon Labs BGM220-EK4314A / EFR32BG22  
**Focus Areas:** Embedded Firmware · Low-Power Systems · Hardware Interrupts · BLE · Sensor Integration · Integer-Based Processing

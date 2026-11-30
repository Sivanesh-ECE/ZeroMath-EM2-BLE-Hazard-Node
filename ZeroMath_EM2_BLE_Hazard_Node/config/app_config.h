/* Central configuration: board, sensor, timing, thresholds, BLE. No SDK includes (host-testable). */
#pragma once
#define APP_ENV_BMP280 1
#define APP_ENV_SHT31  2
#ifndef APP_ENV_SENSOR
#define APP_ENV_SENSOR APP_ENV_BMP280      /* Path A (default, matches diagram). Path B: APP_ENV_SHT31 */
#endif

/* ---- Board (BGM220-EK4314A) -- VERIFY pins against the kit user guide before wiring ---- */
#define APP_I2C_INSTANCE     sl_i2cspm_qwiic   /* I2CSPM instance named "qwiic": SCL=PD02 SDA=PD03, 400 kHz */
#define APP_I2C_RETRIES      3
#define APP_MPU_INT_PORT     gpioPortC
#define APP_MPU_INT_PIN      0                 /* even EXTI -> GPIO_EVEN_IRQn */
#define APP_MPU6050_ADDR     0x68              /* AD0 low */
#define APP_BMP280_ADDR      0x76              /* SDO low (0x77 if SDO high) */
#define APP_SHT31_ADDR       0x44

/* ---- MPU6050 motion-detect (wake-on-motion) ---- */
#define APP_MPU_MOT_THR      20                /* 32 mg/LSB -> 640 mg (report value; tune on hardware) */
#define APP_MPU_MOT_DUR      1                 /* 1 ms/LSB */
#define APP_MPU_LP_WAKE      0                 /* cycle rate: 0=1.25Hz 1=5Hz 2=20Hz 3=40Hz */

/* ---- Timing ---- */
#define APP_ENV_PERIOD_S       60              /* env sampling (BMP280 has no HW alert). 0 = off */
#define APP_RECOVERY_PERIOD_S  5               /* fast re-sample only while state != NORMAL */
#define APP_RECOVERY_SAMPLES   3               /* consecutive clean samples to step state down */
#define APP_ENV_CONVERSION_MS  20              /* >= BMP280 13.3 ms (T x1, P x4), SHT31 15 ms */

/* ---- Hazard thresholds (integers) ---- */
#define APP_TILT_ENTER_TAN2_Q10  1024          /* tan^2(45 deg)=1.000 * 1024 */
#define APP_TILT_EXIT_TAN2_Q10   721           /* tan^2(40 deg)=0.704 * 1024 (5 deg hysteresis) */
#define APP_STATIC_MAG2_MIN      67108864UL    /* (0.5 g)^2 in LSB^2 @16384 LSB/g */
#define APP_STATIC_MAG2_MAX      603979776UL   /* (1.5 g)^2 */
#define APP_TEMP_HI_SET_CDEG     800
#define APP_TEMP_HI_CLR_CDEG     750
#define APP_TEMP_LO_SET_CDEG     200
#define APP_TEMP_LO_CLR_CDEG     250
#define APP_TEMP_CRIT_HI_CDEG    1000
#define APP_TEMP_CRIT_LO_CDEG    0
#define APP_PRESS_LO_SET_PA      70000UL
#define APP_PRESS_HI_SET_PA      106000UL
#define APP_PRESS_HYST_PA        500UL
#define APP_RH_HI_SET_CPCT       8000          /* SHT31 path only */
#define APP_RH_HI_CLR_CPCT       7500

/* ---- BLE ---- */
#define APP_ADV_IDLE_ENABLE      1             /* 1 s connectable adv when idle (demo). 0 for min power */
#define APP_ADV_IDLE_INTERVAL_MS 1000
#define APP_ADV_HAZARD_INTERVAL_MS 100
#define APP_ADV_HAZARD_WINDOW_S  30
#define APP_BOOT_ADV_WINDOW_S    60            /* used when idle adv disabled */
#define APP_DEVICE_NAME          "HardHatSafety"
#define APP_LOG_ENABLE           1
/* Service 12345678-1234-5678-1234-56789abcdef0 (little-endian bytes for advertising data) */
#define APP_SVC_UUID_LE { 0xf0,0xde,0xbc,0x9a,0x78,0x56,0x34,0x12,0x78,0x56,0x34,0x12,0x78,0x56,0x34,0x12 }

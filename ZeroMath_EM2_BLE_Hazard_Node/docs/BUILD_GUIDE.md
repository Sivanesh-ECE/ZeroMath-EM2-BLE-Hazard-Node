# Build, flash, debug (Simplicity Studio 5, Simplicity SDK 2025.6.3)

**Not build-verified here (no SDK/toolchain in the authoring environment).** Follow the reliable path:

1. Studio → connect BGM220-EK4314A → File ▸ New ▸ Silicon Labs Project Wizard ▸ SDK **Simplicity SDK 2025.6.3** ▸ *Bluetooth – SoC Empty* ▸ Finish.
2. Delete the template's `app.c`/`app.h` (keep `main.c`, `app_init/app_process_action` are provided by our `app.c`). Copy `config/`, `firmware/`, `gatt/` into the project; right-click each folder ▸ *Add to project / link*; add the 7 `firmware/*` dirs + `config` to *Properties ▸ C/C++ Build ▸ Settings ▸ GNU ARM C Compiler ▸ Includes*. (Alternatively open `zero_math_node.slcp`; if a component id is rejected, use step 3.)
3. Open `.slcp` ▸ **Software Components**, ensure installed: Bluetooth Core + Feature (Connection, GATT, GATT Server, Legacy Advertiser, System), **Power Manager** (Lowest EM allowed = EM2), **Sleep Timer**, **I2CSPM** (instance name `qwiic`, SCL=PD02, SDA=PD03, speed 400 kHz), **IO Stream: USART** (`vcom`), **Log**, **Assert**, emlib GPIO. **Remove/not install GPIOINT and Simple Button.**
4. Under *Configurators ▸ GATT Configurator* load `gatt/gatt_configuration.btconf` (generates `gatt_db.h` with `gattdb_telemetry/event/diagnostics/control`). Copy/overwrite the template's btconf by this file or set it via `config_file`.
5. Save → generate → Build. Expected compile-sensitive points to check first if errors: `sl_i2cspm_qwiic` name/type in `sl_i2cspm_instances.h`; hook names `app_is_ok_to_sleep`/`app_sleep_on_isr_exit` (if redefined, delete the template's); `sl_bt_legacy_advertiser_set_data` signature; `sl_sleeptimer_*64` helpers.
6. Flash: Debug As ▸ Silicon Labs ARM Program (or Simplicity Commander). Serial: Debug Adapters ▸ Launch Console ▸ Serial 1 (115200 8N1).
7. BLE check: nRF Connect → `HardHatSafety`, service `…def0`, enable notifications on `…def1`.
8. Dashboard: `cd dashboard && python3 -m http.server 8000` → Chrome/Edge `http://localhost:8000` → Connect.
9. EM2 current: disconnect USB debug (power via AEM/battery), set `APP_LOG_ENABLE 0`, `APP_ADV_IDLE_ENABLE 0`, use Energy Profiler/N6705B; confirm EM2 plateaus between events.
10. Path B: add `-DAPP_ENV_SENSOR=2` (or edit `config/app_config.h`), wire SHT31 @0x44.
Host tests: `make -C tests`.

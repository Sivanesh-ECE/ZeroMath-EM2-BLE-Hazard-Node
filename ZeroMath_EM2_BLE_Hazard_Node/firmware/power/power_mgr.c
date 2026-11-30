/* EM2 policy is owned by the SDK Power Manager (lowest allowed EM = EM2, set in component config).
   Sleep is entered by the SDK main loop; this module only gates it so no event is ever slept through.
   Race-free: the SDK re-evaluates app_is_ok_to_sleep() with interrupts masked right before WFI. */
#include "power_mgr.h"
#include "app_events.h"
#include "sl_component_catalog.h"
#include "sl_sleeptimer.h"
#include "sl_power_manager.h"
volatile uint32_t g_app_events;
void power_mgr_init(void){ /* EM2 floor + LFXO are configured in power_manager / device_init components */ }
uint32_t power_mgr_uptime_s(void)
{
  uint64_t t = sl_sleeptimer_get_tick_count64(), ms = 0;
  (void)sl_sleeptimer_tick64_to_ms(t, &ms);
  return (uint32_t)(ms / 1000u);
}
#ifdef SL_CATALOG_POWER_MANAGER_PRESENT
bool app_is_ok_to_sleep(void){ return !events_pending(); }
sl_power_manager_on_isr_exit_t app_sleep_on_isr_exit(void)
{
  return events_pending() ? SL_POWER_MANAGER_WAKEUP : SL_POWER_MANAGER_IGNORE;  /* run main loop after our ISRs */
}
#endif

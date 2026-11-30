/* Minimal ISR: clear flag, count, post event. No I2C / BLE calls in ISR context.
   Own GPIO_EVEN/ODD handlers => do NOT add the GPIOINT/sl_simple_button components (they define the same symbols). */
#include "gpio_irq.h"
#include "app_config.h"
#include "app_events.h"
#include "em_cmu.h"
#include "em_gpio.h"
static volatile uint16_t s_irq;
void gpio_irq_init(void)
{
  CMU_ClockEnable(cmuClock_GPIO, true);
  GPIO_PinModeSet(APP_MPU_INT_PORT, APP_MPU_INT_PIN, gpioModeInputPull, 0);          /* pull-down (DOUT=0); MPU drives active-high */
  GPIO_ExtIntConfig(APP_MPU_INT_PORT, APP_MPU_INT_PIN, APP_MPU_INT_PIN, true, false, true); /* rising edge, enabled */
  IRQn_Type irq = (APP_MPU_INT_PIN & 1) ? GPIO_ODD_IRQn : GPIO_EVEN_IRQn;
  NVIC_ClearPendingIRQ(irq); NVIC_EnableIRQ(irq);
}
bool gpio_irq_mpu_pin_high(void){ return GPIO_PinInGet(APP_MPU_INT_PORT, APP_MPU_INT_PIN) != 0; }
uint16_t gpio_irq_count(void){ return s_irq; }
static void handle(void)
{
  uint32_t f = GPIO_IntGetEnabled();
  GPIO_IntClear(f);
  if (f & (1u << APP_MPU_INT_PIN)) { s_irq++; events_post(EV_MPU_IRQ); }
}
void GPIO_EVEN_IRQHandler(void){ handle(); }
void GPIO_ODD_IRQHandler(void){ handle(); }

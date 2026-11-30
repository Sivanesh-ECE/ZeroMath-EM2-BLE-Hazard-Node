#pragma once
#include <stdbool.h>
#include <stdint.h>
void gpio_irq_init(void);
bool gpio_irq_mpu_pin_high(void);
uint16_t gpio_irq_count(void);

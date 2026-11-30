#pragma once
#include <stdint.h>
#include <stdbool.h>
#define EV_MPU_IRQ     (1u<<0)
#define EV_ENV_TIMER   (1u<<1)
#define EV_ENV_READY   (1u<<2)
#define EV_REC_TIMER   (1u<<3)
#define EV_FORCE       (1u<<4)
#define EV_ADV_WINDOW  (1u<<5)
extern volatile uint32_t g_app_events;
static inline void events_post(uint32_t m){ __atomic_fetch_or(&g_app_events, m, __ATOMIC_RELEASE); }   /* ISR-safe */
static inline uint32_t events_take(void){ return __atomic_exchange_n(&g_app_events, 0u, __ATOMIC_ACQ_REL); }
static inline bool events_pending(void){ return __atomic_load_n(&g_app_events, __ATOMIC_ACQUIRE) != 0u; }

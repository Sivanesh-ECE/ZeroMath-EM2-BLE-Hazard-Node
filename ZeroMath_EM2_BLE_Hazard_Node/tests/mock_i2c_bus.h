#pragma once
#include "i2c_bus.h"
typedef struct { uint8_t reg, val; } mock_wr_t;
extern uint8_t mock_regs[256]; extern mock_wr_t mock_log[64]; extern int mock_nlog; extern uint8_t mock_addr_seen; extern int mock_fail;

#include "mock_i2c_bus.h"
#include <string.h>
uint8_t mock_regs[256]; mock_wr_t mock_log[64]; int mock_nlog; uint8_t mock_addr_seen; int mock_fail;
sl_status_t i2c_bus_write(uint8_t a, const uint8_t *d, uint16_t n)
{
  mock_addr_seen = a; if (mock_fail) { return SL_STATUS_IO; }
  if (n == 2) { mock_regs[d[0]] = d[1]; mock_log[mock_nlog].reg = d[0]; mock_log[mock_nlog++].val = d[1]; }
  return SL_STATUS_OK;
}
sl_status_t i2c_bus_read(uint8_t a, uint8_t *d, uint16_t n){ (void)a; memset(d, 0, n); return mock_fail ? SL_STATUS_IO : SL_STATUS_OK; }
sl_status_t i2c_bus_write_read(uint8_t a, const uint8_t *w, uint16_t wn, uint8_t *r, uint16_t rn)
{
  (void)a; (void)wn; if (mock_fail) { return SL_STATUS_IO; }
  memcpy(r, &mock_regs[w[0]], rn); if (w[0] == 0x3A) { mock_regs[0x3A] = 0; } return SL_STATUS_OK;
}
uint16_t i2c_bus_error_count(void){ return 0; }
uint16_t i2c_bus_recovery_count(void){ return 0; }

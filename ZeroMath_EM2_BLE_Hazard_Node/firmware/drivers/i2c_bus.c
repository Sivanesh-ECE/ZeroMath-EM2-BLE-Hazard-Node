/* Thin wrapper over SDK I2CSPM (polled, has built-in transfer timeout). Retries + abort on error. */
#include "i2c_bus.h"
#include "app_config.h"
#include "sl_i2cspm.h"
#include "sl_i2cspm_instances.h"
static uint16_t s_err, s_recov;

static sl_status_t xfer(I2C_TransferSeq_TypeDef *seq)
{
  for (uint8_t a = 0; a < APP_I2C_RETRIES; a++) {
    if (I2CSPM_Transfer(APP_I2C_INSTANCE, seq) == i2cTransferDone) {
      if (a) { s_recov++; }
      return SL_STATUS_OK;
    }
    s_err++;
    APP_I2C_INSTANCE->CMD = I2C_CMD_ABORT;      /* release a hung transfer before retry */
  }
  return SL_STATUS_IO;
}
sl_status_t i2c_bus_write(uint8_t a, const uint8_t *d, uint16_t n)
{
  I2C_TransferSeq_TypeDef s;
  s.addr = (uint16_t)(a << 1); s.flags = I2C_FLAG_WRITE;
  s.buf[0].data = (uint8_t *)d; s.buf[0].len = n; s.buf[1].data = 0; s.buf[1].len = 0;
  return xfer(&s);
}
sl_status_t i2c_bus_read(uint8_t a, uint8_t *d, uint16_t n)
{
  I2C_TransferSeq_TypeDef s;
  s.addr = (uint16_t)(a << 1); s.flags = I2C_FLAG_READ;
  s.buf[0].data = d; s.buf[0].len = n; s.buf[1].data = 0; s.buf[1].len = 0;
  return xfer(&s);
}
sl_status_t i2c_bus_write_read(uint8_t a, const uint8_t *w, uint16_t wn, uint8_t *r, uint16_t rn)
{
  I2C_TransferSeq_TypeDef s;
  s.addr = (uint16_t)(a << 1); s.flags = I2C_FLAG_WRITE_READ;
  s.buf[0].data = (uint8_t *)w; s.buf[0].len = wn; s.buf[1].data = r; s.buf[1].len = rn;
  return xfer(&s);
}
uint16_t i2c_bus_error_count(void){ return s_err; }
uint16_t i2c_bus_recovery_count(void){ return s_recov; }

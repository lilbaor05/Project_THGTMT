#include "sensors.h"
#include "board_config.h"
#include "sensor_math.h"
#include "rc522.h"
#include "sl_i2cspm_instances.h"
#include "sl_power_manager.h"
#include <string.h>

static int16_t sht_t;
static uint16_t sht_h;
static uint8_t sht_status = DA_SENSOR_DISABLED;
static uint8_t rfid_status = DA_SENSOR_DISABLED;
static uint8_t rfid_uid_len = 0;
static uint8_t rfid_uid[DA_RFID_MAX_UID];
static uint8_t rfid_sak = 0;

#if DA_WIRING_VERIFIED
/* Hold-master command executes through asynchronous I2C_Transfer: clock stretch
 * does NOT busy-wait the Bluetooth superloop. Avoid SHT21/HTU21 no-hold STOP erratum. */
static I2C_TransferSeq_TypeDef transaction;
static uint8_t command, readback[3], sht_stage;
static uint32_t sht_deadline;
static bool sht_inflight;

static bool expired(uint32_t now, uint32_t end) { return (int32_t)(now - end) >= 0; }

static void sht_start(uint32_t now, bool humidity) {
  command = humidity ? 0xe5u : 0xe3u;
  memset(&transaction, 0, sizeof(transaction));
  transaction.addr = 0x40u << 1;
  transaction.flags = I2C_FLAG_WRITE_READ;
  transaction.buf[0].data = &command;
  transaction.buf[0].len = 1;
  transaction.buf[1].data = readback;
  transaction.buf[1].len = 3;
  sht_deadline = now + 120u;
  I2C_TransferReturn_TypeDef r = I2C_TransferInit(sl_i2cspm_inst, &transaction);
  sht_inflight = (r == i2cTransferInProgress || r == i2cTransferDone);
  if (sht_inflight) { sl_power_manager_add_em_requirement(SL_POWER_MANAGER_EM1); }
  else { sht_status = DA_SENSOR_BUS_ERROR; sht_stage = 0; }
}
#endif

void sensors_init(void) {
#if DA_WIRING_VERIFIED
  sht_status = DA_SENSOR_PENDING;
  rfid_status = rc522_init();
#else
  sht_status = DA_SENSOR_DISABLED;
  rfid_status = DA_SENSOR_DISABLED;
#endif
}

void sensors_begin(uint32_t now) {
  (void)now;
#if DA_WIRING_VERIFIED
  if (sensors_busy()) return;
  sht_status = DA_SENSOR_PENDING;
  sht_stage = 1;
  sht_start(now, false);
  /* Poll RC522 over SPI (~1-2 ms max); non-blocking wrt I2C measurement. */
  rfid_status = rc522_poll_card(rfid_uid, &rfid_uid_len, &rfid_sak);
#endif
}

void sensors_process(uint32_t now) {
  (void)now;
#if DA_WIRING_VERIFIED
  if (sht_inflight) {
    I2C_TransferReturn_TypeDef r = I2C_Transfer(sl_i2cspm_inst);
    if (r == i2cTransferDone) {
      bool ok = da_sht_decode(readback, sht_stage == 2, &sht_t, &sht_h);
      sht_inflight = false;
      sl_power_manager_remove_em_requirement(SL_POWER_MANAGER_EM1);
      if (!ok) { sht_status = DA_SENSOR_CHECKSUM; sht_stage = 0; }
      else if (sht_stage == 1) { sht_stage = 2; sht_start(now, true); }
      else { sht_status = DA_SENSOR_OK; sht_stage = 0; }
    } else if (r != i2cTransferInProgress || expired(now, sht_deadline)) {
      sht_status = (r == i2cTransferInProgress) ? DA_SENSOR_TIMEOUT : DA_SENSOR_BUS_ERROR;
      I2C_Enable(sl_i2cspm_inst, false);
      I2C_Enable(sl_i2cspm_inst, true);
      sht_stage = 0;
      sht_inflight = false;
      sl_power_manager_remove_em_requirement(SL_POWER_MANAGER_EM1);
    }
  }
#endif
}

bool sensors_busy(void) {
#if DA_WIRING_VERIFIED
  return sht_inflight;
#else
  return false;
#endif
}

void sensors_result(da_sample *s) {
  s->sht_temp = sht_t;
  s->sht_rh = sht_h;
  s->sht_status = sht_status;
  s->rfid_status = rfid_status;
  s->rfid_uid_len = rfid_uid_len;
  memcpy(s->rfid_uid, rfid_uid, DA_RFID_MAX_UID);
  s->rfid_sak = rfid_sak;
}

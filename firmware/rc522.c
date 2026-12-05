#include "rc522.h"
#include "board_config.h"
#include "sensor_math.h"
#include <string.h>

#if DA_WIRING_VERIFIED
#include "em_gpio.h"
#include "em_usart.h"
#include "sl_clock_manager.h"
#include "sl_udelay.h"

/* MFRC522 Registers (Page 0..3) */
#define REG_COMMAND       0x01u
#define REG_COM_IEN       0x02u
#define REG_COM_IRQ       0x04u
#define REG_DIV_IRQ       0x05u
#define REG_ERROR         0x06u
#define REG_STATUS2       0x08u
#define REG_FIFO_DATA     0x09u
#define REG_FIFO_LEVEL    0x0Au
#define REG_CONTROL       0x0Cu
#define REG_BIT_FRAMING   0x0Du
#define REG_COLL          0x0Eu
#define REG_MODE          0x11u
#define REG_TX_CONTROL    0x14u
#define REG_TX_ASK        0x15u
#define REG_CRC_RES_H     0x21u
#define REG_CRC_RES_L     0x22u
#define REG_T_MODE        0x2Au
#define REG_T_PRESCALER   0x2Bu
#define REG_T_RELOAD_H    0x2Cu
#define REG_T_RELOAD_L    0x2Du
#define REG_VERSION       0x37u

/* MFRC522 PCD Commands */
#define PCD_IDLE          0x00u
#define PCD_CALC_CRC      0x03u
#define PCD_TRANSCEIVE    0x0Cu
#define PCD_SOFT_RESET    0x0Fu

/* ISO14443-A PICC Commands */
#define PICC_REQA         0x26u
#define PICC_HLTA         0x50u
#define PICC_SEL_CL1      0x93u
#define PICC_SEL_CL2      0x95u
#define PICC_ANTICOLL     0x20u
#define PICC_SELECT       0x70u

static bool rc522_ready = false;

static inline void cs_low(void) {
  while (USART2->STATUS & USART_STATUS_RXDATAV) (void)USART2->RXDATA;
  GPIO_PinOutClear(DA_RC522_CS_PORT, DA_RC522_CS_PIN);
}
static inline void cs_high(void) { GPIO_PinOutSet(DA_RC522_CS_PORT, DA_RC522_CS_PIN); }

static uint8_t spi_xfer(uint8_t tx) {
  return USART_SpiTransfer(USART2, tx);
}

static void write_reg(uint8_t reg, uint8_t val) {
  cs_low();
  spi_xfer((uint8_t)((reg << 1) & 0x7Eu));
  spi_xfer(val);
  cs_high();
}

static void write_reg_buf(uint8_t reg, const uint8_t *buf, uint8_t len) {
  cs_low();
  spi_xfer((uint8_t)((reg << 1) & 0x7Eu));
  for (uint8_t i = 0; i < len; i++) spi_xfer(buf[i]);
  cs_high();
}

static uint8_t read_reg(uint8_t reg) {
  uint8_t val;
  cs_low();
  spi_xfer((uint8_t)(((reg << 1) & 0x7Eu) | 0x80u));
  val = spi_xfer(0x00u);
  cs_high();
  return val;
}

static void set_bit_mask(uint8_t reg, uint8_t mask) {
  write_reg(reg, (uint8_t)(read_reg(reg) | mask));
}

static void clear_bit_mask(uint8_t reg, uint8_t mask) {
  write_reg(reg, (uint8_t)(read_reg(reg) & (uint8_t)(~mask)));
}

static bool calc_crc_a(const uint8_t *data, uint8_t len, uint8_t crc_out[2]) {
  write_reg(REG_COMMAND, PCD_IDLE);
  write_reg(REG_DIV_IRQ, 0x04u);        /* Clear CRCIRq */
  write_reg(REG_FIFO_LEVEL, 0x80u);     /* Flush FIFO */
  write_reg_buf(REG_FIFO_DATA, data, len);
  write_reg(REG_COMMAND, PCD_CALC_CRC);
  for (uint16_t i = 0; i < 5000u; i++) {
    if (read_reg(REG_DIV_IRQ) & 0x04u) {
      write_reg(REG_COMMAND, PCD_IDLE);
      crc_out[0] = read_reg(REG_CRC_RES_L);
      crc_out[1] = read_reg(REG_CRC_RES_H);
      return true;
    }
  }
  write_reg(REG_COMMAND, PCD_IDLE);
  return false;
}

static uint8_t transceive(const uint8_t *tx, uint8_t tx_len,
                          uint8_t *rx, uint8_t *rx_len,
                          uint8_t tx_last_bits) {
  uint8_t irq, err, n;
  write_reg(REG_COMMAND, PCD_IDLE);
  write_reg(REG_COM_IRQ, 0x7Fu);
  write_reg(REG_FIFO_LEVEL, 0x80u);
  write_reg_buf(REG_FIFO_DATA, tx, tx_len);
  write_reg(REG_BIT_FRAMING, (uint8_t)(tx_last_bits & 0x07u));
  write_reg(REG_COMMAND, PCD_TRANSCEIVE);
  set_bit_mask(REG_BIT_FRAMING, 0x80u); /* StartSend = 1 */

  uint16_t wait = 2000u;
  do {
    irq = read_reg(REG_COM_IRQ);
    if (irq & 0x30u) break;             /* RxIRq or IdleIRq */
    if (irq & 0x01u) return DA_RFID_NO_CARD; /* TimerIRq */
  } while (--wait);

  clear_bit_mask(REG_BIT_FRAMING, 0x80u);
  if (!wait) return DA_SENSOR_TIMEOUT;

  err = read_reg(REG_ERROR);
  if (err & 0x13u) return DA_SENSOR_BUS_ERROR; /* BufferOvfl | ParityErr | ProtocolErr */
  if (err & 0x08u) return DA_SENSOR_CHECKSUM;  /* CollErr */

  n = read_reg(REG_FIFO_LEVEL);
  if (n > *rx_len) n = *rx_len;
  for (uint8_t i = 0; i < n; i++) rx[i] = read_reg(REG_FIFO_DATA);
  *rx_len = n;
  return DA_SENSOR_OK;
}

static uint8_t select_cascade(uint8_t cmd_sel, uint8_t uid4[4], uint8_t *sak) {
  uint8_t tx[9], rx[5], rx_len, st;

  /* 1. Anticollision */
  tx[0] = cmd_sel;
  tx[1] = PICC_ANTICOLL;
  rx_len = sizeof(rx);
  st = transceive(tx, 2, rx, &rx_len, 0);
  if (st != DA_SENSOR_OK) return st;
  if (rx_len != 5 || !da_rc522_bcc_valid(rx, rx[4])) return DA_SENSOR_CHECKSUM;
  memcpy(uid4, rx, 4);

  /* 2. Select */
  tx[0] = cmd_sel;
  tx[1] = PICC_SELECT;
  memcpy(tx + 2, rx, 5); /* uid[0..3] + BCC */
  if (!calc_crc_a(tx, 7, tx + 7)) return DA_SENSOR_TIMEOUT;
  rx_len = 3;
  st = transceive(tx, 9, rx, &rx_len, 0);
  if (st != DA_SENSOR_OK) return st;
  if (rx_len < 1) return DA_SENSOR_BUS_ERROR;
  *sak = rx[0];
  return DA_SENSOR_OK;
}

uint8_t rc522_init(void) {
  USART_InitSync_TypeDef init = USART_INITSYNC_DEFAULT;
  sl_clock_manager_enable_bus_clock(SL_BUS_CLOCK_GPIO);
  sl_clock_manager_enable_bus_clock(SL_BUS_CLOCK_USART2);

  GPIO_PinModeSet(DA_RC522_MOSI_PORT, DA_RC522_MOSI_PIN, gpioModePushPull, 0);
  GPIO_PinModeSet(DA_RC522_MISO_PORT, DA_RC522_MISO_PIN, gpioModeInput, 0);
  GPIO_PinModeSet(DA_RC522_SCK_PORT,  DA_RC522_SCK_PIN,  gpioModePushPull, 0);
  GPIO_PinModeSet(DA_RC522_CS_PORT,   DA_RC522_CS_PIN,   gpioModePushPull, 1);
  GPIO_PinModeSet(DA_RC522_RST_PORT,  DA_RC522_RST_PIN,  gpioModePushPull, 0);

  init.baudrate  = 1100000u;
  init.clockMode = usartClockMode0;
  init.msbf      = true;
  USART_InitSync(USART2, &init);

  GPIO->USARTROUTE[2].TXROUTE  = (DA_RC522_MOSI_PORT << _GPIO_USART_TXROUTE_PORT_SHIFT) | (DA_RC522_MOSI_PIN << _GPIO_USART_TXROUTE_PIN_SHIFT);
  GPIO->USARTROUTE[2].RXROUTE  = (DA_RC522_MISO_PORT << _GPIO_USART_RXROUTE_PORT_SHIFT) | (DA_RC522_MISO_PIN << _GPIO_USART_RXROUTE_PIN_SHIFT);
  GPIO->USARTROUTE[2].CLKROUTE = (DA_RC522_SCK_PORT  << _GPIO_USART_CLKROUTE_PORT_SHIFT) | (DA_RC522_SCK_PIN  << _GPIO_USART_CLKROUTE_PIN_SHIFT);
  GPIO->USARTROUTE[2].ROUTEEN  = GPIO_USART_ROUTEEN_TXPEN | GPIO_USART_ROUTEEN_RXPEN | GPIO_USART_ROUTEEN_CLKPEN;

  sl_udelay_wait(1000u);
  GPIO_PinOutSet(DA_RC522_RST_PORT, DA_RC522_RST_PIN);
  sl_udelay_wait(5000u);

  write_reg(REG_COMMAND, PCD_SOFT_RESET);
  sl_udelay_wait(5000u);

  uint8_t ver = read_reg(REG_VERSION);
  if (ver == 0x00u || ver == 0xFFu) {
    rc522_ready = false;
    return DA_SENSOR_BUS_ERROR;
  }

  /* Timer: 25 ms timeout (f_timer = 13.56 MHz / (2*169 + 1) ~ 40 kHz, reload 1000) */
  write_reg(REG_T_MODE, 0x80u);
  write_reg(REG_T_PRESCALER, 0xA9u);
  write_reg(REG_T_RELOAD_H, 0x03u);
  write_reg(REG_T_RELOAD_L, 0xE8u);
  write_reg(REG_TX_ASK, 0x40u);   /* 100% ASK */
  write_reg(REG_MODE, 0x3Du);     /* CRC preset 0x6363 */
  set_bit_mask(REG_TX_CONTROL, 0x03u); /* Antenna ON */
  rc522_ready = true;
  return DA_SENSOR_OK;
}

uint8_t rc522_poll_card(uint8_t uid[DA_RFID_MAX_UID], uint8_t *uid_len, uint8_t *sak) {
  uint8_t reqa = PICC_REQA, atqa[2], rx_len = sizeof(atqa), st;
  uint8_t uid4[4], hlta[4] = {PICC_HLTA, 0x00u, 0, 0};

  *uid_len = 0;
  *sak = 0;
  memset(uid, 0, DA_RFID_MAX_UID);

  if (!rc522_ready) {
    if (rc522_init() != DA_SENSOR_OK) return DA_SENSOR_BUS_ERROR;
  }

  write_reg(REG_COLL, 0x80u); /* ValuesAfterColl = 1 */
  st = transceive(&reqa, 1, atqa, &rx_len, 7); /* 7-bit short frame */
  if (st != DA_SENSOR_OK) return st;
  if (rx_len != 2) return DA_RFID_NO_CARD;

  st = select_cascade(PICC_SEL_CL1, uid4, sak);
  if (st != DA_SENSOR_OK) return st;

  if (uid4[0] == 0x88u || (*sak & 0x04u)) {
    /* 7-byte UID (Cascade Level 2, e.g., NTAG/Ultralight) */
    memcpy(uid, uid4 + 1, 3);
    st = select_cascade(PICC_SEL_CL2, uid4, sak);
    if (st != DA_SENSOR_OK) return st;
    memcpy(uid + 3, uid4, 4);
    *uid_len = 7;
  } else {
    memcpy(uid, uid4, 4);
    *uid_len = 4;
  }

  if (calc_crc_a(hlta, 2, hlta + 2)) {
    uint8_t dummy[2], dlen = sizeof(dummy);
    (void)transceive(hlta, 4, dummy, &dlen, 0);
  }
  return DA_SENSOR_OK;
}
#else
uint8_t rc522_init(void) { return DA_SENSOR_DISABLED; }
uint8_t rc522_poll_card(uint8_t uid[DA_RFID_MAX_UID], uint8_t *uid_len, uint8_t *sak) {
  *uid_len = 0; *sak = 0; memset(uid, 0, DA_RFID_MAX_UID);
  return DA_SENSOR_DISABLED;
}
#endif

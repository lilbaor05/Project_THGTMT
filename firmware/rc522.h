#ifndef DA_RC522_H
#define DA_RC522_H

#include <stdbool.h>
#include <stdint.h>
#include "protocol.h"

/* Initialize USART1 in SPI Mode 0 (MSB first, 2 MHz) and reset MFRC522.
 * Returns DA_SENSOR_OK if VersionReg (0x37) responds with valid silicon ID,
 * or DA_SENSOR_BUS_ERROR if MFRC522 is absent/unwired (0x00 or 0xFF). */
uint8_t rc522_init(void);

/* Poll for an ISO14443-A RFID card (REQA -> Anticollision CL1/CL2 -> Select -> HLTA).
 * Returns DA_SENSOR_OK (card read, uid_len 4 or 7), DA_RFID_NO_CARD,
 * DA_SENSOR_CHECKSUM (BCC/CRC error), DA_SENSOR_TIMEOUT, or DA_SENSOR_BUS_ERROR. */
uint8_t rc522_poll_card(uint8_t uid[DA_RFID_MAX_UID], uint8_t *uid_len, uint8_t *sak);

#endif /* DA_RC522_H */

#ifndef DA_SENSOR_MATH_H
#define DA_SENSOR_MATH_H
#include "protocol.h"
/* Pure decoding routines; inputs are received wire bytes, not simulated data. */
bool da_sht_decode(const uint8_t raw[3], bool humidity, int16_t *temp, uint16_t *rh);
/* ISO14443-A anticollision BCC check: uid[0]^uid[1]^uid[2]^uid[3] == bcc. */
bool da_rc522_bcc_valid(const uint8_t uid4[4], uint8_t bcc);
const char *da_rc522_card_type(uint8_t sak);
#endif

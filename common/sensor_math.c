#include "sensor_math.h"
bool da_sht_decode(const uint8_t b[3],bool humidity,int16_t *temp,uint16_t *rh) {
  uint32_t raw; int32_t v;
  if(da_crc8_sht(b,2)!=b[2] || (((b[1]&2)!=0)!=humidity)) return false;
  raw=((uint32_t)b[0]<<8 | b[1]) & 0xfffc;
  if(humidity) { v=-600+(int32_t)((12500ul*raw+32768)/65536); if(v<0)v=0; if(v>10000)v=10000; *rh=(uint16_t)v; }
  else { v=-4685+(int32_t)((17572ul*raw+32768)/65536); *temp=(int16_t)v; }
  return true;
}
bool da_rc522_bcc_valid(const uint8_t uid4[4], uint8_t bcc) {
  return (uint8_t)(uid4[0]^uid4[1]^uid4[2]^uid4[3]) == bcc;
}
const char *da_rc522_card_type(uint8_t sak) {
  switch (sak & 0x7fu) {
    case 0x00u: return "MIFARE Ultralight/NTAG";
    case 0x08u: return "MIFARE Classic 1K";
    case 0x09u: return "MIFARE Mini";
    case 0x18u: return "MIFARE Classic 4K";
    case 0x20u: return "ISO14443-4 / DESFire";
    default:    return "ISO14443-A";
  }
}

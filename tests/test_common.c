/* Deterministic synthetic vectors, NOT evidence of real sensor measurements. */
#include "protocol.h"
#include "sensor_math.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static unsigned checks;
#define CHECK(x) do { checks++; assert(x); } while(0)
static unsigned rng=0x164752;
static unsigned next_random(void) { rng=rng*1664525u+1013904223u; return rng; }
static void frames(void) {
  uint8_t data[DA_MAX_PAYLOAD],frame[DA_MAX_FRAME]; size_t n,k,len; da_parser p={0}; da_message m;
  CHECK(da_crc16((const uint8_t*)"123456789",9)==0x29b1);
  for(n=0;n<=DA_MAX_PAYLOAD;n++) {
    for(k=0;k<n;k++) data[k]=(uint8_t)next_random();
    len=da_encode(2,65535,data,n,frame,sizeof(frame)); CHECK(len>0 && len<=DA_MAX_FRAME);
    for(k=0;k<len;k++) CHECK(da_parser_push(&p,frame[k],&m)==(k==len-1));
    CHECK(m.type==2 && m.sequence==65535 && m.length==n && !memcmp(m.payload,data,n));
  }
  memset(data,0,sizeof(data)); len=da_encode(1,0,data,sizeof(data),frame,sizeof(frame));
  for(k=0;k<len;k++) da_parser_push(&p,frame[k],&m);
  CHECK(m.length==DA_MAX_PAYLOAD && !memcmp(m.payload,data,sizeof(data)));
  frame[2]^=32;
  for(k=0;k<len;k++) CHECK(!da_parser_push(&p,frame[k],&m));
  for(k=0;k<DA_MAX_FRAME+10;k++) CHECK(!da_parser_push(&p,1,&m));
  CHECK(!da_parser_push(&p,0,&m));
  len=da_encode(DA_PING,5,NULL,0,frame,sizeof(frame));
  for(k=0;k<len;k++) CHECK(da_parser_push(&p,frame[k],&m)==(k==len-1));
  CHECK(m.type==DA_PING && m.sequence==5);
  CHECK(!da_encode(1,0,data,DA_MAX_PAYLOAD+1,frame,sizeof(frame)));
  CHECK(!da_encode(1,0,data,1,frame,1));
  for(k=0;k<100000;k++) (void)da_parser_push(&p,(uint8_t)next_random(),&m);
}
static void payloads(void) {
  da_config a={2500,500,0,1},b; uint8_t raw[DA_MAX_PAYLOAD];
  da_sample x={0},y={0};
  CHECK(da_config_valid(&a)); da_config_pack(&a,raw); CHECK(da_config_unpack(&b,raw,DA_CONFIG_SIZE));
  CHECK(b.sample_ms==2500 && b.adv_ms==500 && b.display==1);
  a.sample_ms=2000; CHECK(!da_config_valid(&a)); a.sample_ms=60001; CHECK(!da_config_valid(&a));
  a.sample_ms=2500; a.adv_ms=99; CHECK(!da_config_valid(&a)); a.adv_ms=10001; CHECK(!da_config_valid(&a));
  a.adv_ms=500; a.filter=2; CHECK(!da_config_valid(&a));
  x.device_id=UINT64_C(0xfedcba9876543210); x.session=0xffffffff; x.sequence=65536;
  x.uptime_ms=0x89abcdef; x.sht_temp=-1245; x.dht_temp=-10; x.sht_rh=10000; x.dht_rh=1;
  x.sht_status=DA_SENSOR_OK; x.dht_status=DA_SENSOR_TIMEOUT; x.flags=1;
  da_sample_pack(&x,raw); CHECK(da_sample_unpack(&y,raw,DA_SAMPLE_SIZE));
  CHECK(y.device_id==x.device_id && y.session==x.session && y.sequence==x.sequence && y.uptime_ms==x.uptime_ms);
  CHECK(y.sht_temp==x.sht_temp && y.dht_temp==x.dht_temp && y.sht_rh==10000 && y.dht_status==DA_SENSOR_TIMEOUT);
  CHECK(!da_sample_unpack(&y,raw,DA_SAMPLE_SIZE-1));
}
static void sensors(void) {
  int16_t t=0; uint16_t h=0; uint8_t d[5]={2,0x8c,1,0x5f,0xee},b[3]={0x68,0x3a,0};
  uint16_t pulses[82]; uint8_t decoded[5]; unsigned i;
  CHECK(da_dht_decode(d,&t,&h) && t==3510 && h==6520);
  d[2]=0x80; d[3]=101; d[4]=(uint8_t)(d[0]+d[1]+d[2]+d[3]);
  CHECK(da_dht_decode(d,&t,&h) && t==-1010);
  d[4]++; CHECK(!da_dht_decode(d,&t,&h)); d[4]--;
  pulses[0]=pulses[1]=80;
  for(i=0;i<40;i++) { pulses[2+2*i]=50; pulses[3+2*i]=(d[i/8]&(128>>(i%8)))?70:27; }
  CHECK(da_dht_pulses(pulses,decoded) && !memcmp(d,decoded,5));
  pulses[3]=47; CHECK(!da_dht_pulses(pulses,decoded));
  b[2]=da_crc8_sht(b,2); CHECK(da_sht_decode(b,true,&t,&h));
  CHECK(!da_sht_decode(b,false,&t,&h)); b[1]&=0xfc; b[2]=da_crc8_sht(b,2);
  CHECK(da_sht_decode(b,false,&t,&h) && t>2400 && t<2600);
  b[2]^=1; CHECK(!da_sht_decode(b,false,&t,&h));
}
int main(void) { frames(); payloads(); sensors(); printf("PASS: %u checks (synthetic protocol/sensor vectors only)\n",checks); return 0; }

#include "protocol.h"
#include <string.h>
uint16_t da_get_u16(const uint8_t *p) { return (uint16_t)(p[0] | (uint16_t)p[1]<<8); }
uint32_t da_get_u32(const uint8_t *p) { return (uint32_t)da_get_u16(p) | (uint32_t)da_get_u16(p+2)<<16; }
void da_put_u16(uint8_t *p,uint16_t n) { p[0]=(uint8_t)n; p[1]=(uint8_t)(n>>8); }
void da_put_u32(uint8_t *p,uint32_t n) { da_put_u16(p,(uint16_t)n); da_put_u16(p+2,(uint16_t)(n>>16)); }
uint16_t da_crc16(const uint8_t *p,size_t n) {
  uint16_t c=0xffff; size_t i; unsigned k;
  for(i=0;i<n;i++) { c^=(uint16_t)p[i]<<8; for(k=0;k<8;k++) c=(uint16_t)((c<<1)^((c&0x8000)?0x1021:0)); }
  return c;
}
uint8_t da_crc8_sht(const uint8_t *p,size_t n) {
  uint8_t c=0; size_t i; unsigned k;
  for(i=0;i<n;i++) { c^=p[i]; for(k=0;k<8;k++) c=(uint8_t)((c<<1)^((c&0x80)?0x31:0)); }
  return c;
}
size_t da_encode(uint8_t type,uint16_t seq,const uint8_t *p,size_t n,uint8_t *out,size_t cap) {
  uint8_t raw[DA_MAX_PAYLOAD+8]; size_t r=0,w=1,codepos=0; uint8_t code=1;
  if(n>DA_MAX_PAYLOAD || (n && !p) || !out || cap<n+10) return 0;
  raw[0]=DA_VERSION; raw[1]=type; da_put_u16(raw+2,seq); da_put_u16(raw+4,(uint16_t)n);
  if(n) memcpy(raw+6,p,n);
  da_put_u16(raw+6+n,da_crc16(raw,6+n));
  while(r<n+8) {
    if(raw[r]==0) { out[codepos]=code; codepos=w++; code=1; }
    else { out[w++]=raw[r]; code++; }
    r++;
  }
  out[codepos]=code; out[w++]=0; return w;
}
bool da_parser_push(da_parser *p,uint8_t b,da_message *m) {
  uint8_t raw[DA_MAX_PAYLOAD+8]; size_t r=0,w=0,end; uint8_t code; uint16_t n;
  if(b) {
    if(!p->discard) { if(p->length<sizeof(p->bytes)) p->bytes[p->length++]=b; else p->discard=true; }
    return false;
  }
  end=p->length; p->length=0;
  if(p->discard) { p->discard=false; return false; }
  if(!end) return false;
  while(r<end) {
    code=p->bytes[r++];
    if(!code || (size_t)(code-1)>end-r || (size_t)(code-1)>sizeof(raw)-w) return false;
    memcpy(raw+w,p->bytes+r,code-1); w+=code-1; r+=code-1;
    if(code!=255 && r<end) { if(w==sizeof(raw)) return false; raw[w++]=0; }
  }
  if(w<8 || raw[0]!=DA_VERSION) return false;
  n=da_get_u16(raw+4);
  if(n>DA_MAX_PAYLOAD || w!=(size_t)n+8 || da_get_u16(raw+w-2)!=da_crc16(raw,w-2)) return false;
  m->type=raw[1]; m->sequence=da_get_u16(raw+2); m->length=n; memcpy(m->payload,raw+6,n); return true;
}
bool da_config_valid(const da_config *c) {
  return c->sample_ms>=DA_MIN_SAMPLE_MS && c->sample_ms<=DA_MAX_SAMPLE_MS &&
    c->adv_ms>=DA_MIN_ADV_MS && c->adv_ms<=DA_MAX_ADV_MS && c->filter<=1 && c->display<=1;
}
void da_config_pack(const da_config *c,uint8_t p[DA_CONFIG_SIZE]) {
  da_put_u32(p,c->sample_ms); da_put_u32(p+4,c->adv_ms); p[8]=c->filter; p[9]=c->display;
}
bool da_config_unpack(da_config *c,const uint8_t *p,size_t n) {
  da_config t; if(n!=DA_CONFIG_SIZE) return false;
  t.sample_ms=da_get_u32(p); t.adv_ms=da_get_u32(p+4); t.filter=p[8]; t.display=p[9];
  if(!da_config_valid(&t)) return false;
  *c=t; return true;
}
void da_sample_pack(const da_sample *s,uint8_t p[DA_SAMPLE_SIZE]) {
  da_put_u32(p,(uint32_t)s->device_id); da_put_u32(p+4,(uint32_t)(s->device_id>>32));
  da_put_u32(p+8,s->session); da_put_u32(p+12,s->sequence); da_put_u32(p+16,s->uptime_ms);
  da_put_u16(p+20,(uint16_t)s->sht_temp); da_put_u16(p+22,s->sht_rh);
  p[24]=s->sht_status; p[25]=s->rfid_status; p[26]=s->rfid_uid_len;
  memcpy(p+27,s->rfid_uid,DA_RFID_MAX_UID);
  p[37]=s->rfid_sak; p[38]=s->flags;
}
bool da_sample_unpack(da_sample *s,const uint8_t *p,size_t n) {
  if(n!=DA_SAMPLE_SIZE) return false;
  s->device_id=(uint64_t)da_get_u32(p) | (uint64_t)da_get_u32(p+4)<<32;
  s->session=da_get_u32(p+8); s->sequence=da_get_u32(p+12); s->uptime_ms=da_get_u32(p+16);
  s->sht_temp=(int16_t)da_get_u16(p+20); s->sht_rh=da_get_u16(p+22);
  s->sht_status=p[24]; s->rfid_status=p[25]; s->rfid_uid_len=p[26];
  if(s->rfid_uid_len>DA_RFID_MAX_UID) return false;
  memcpy(s->rfid_uid,p+27,DA_RFID_MAX_UID);
  s->rfid_sak=p[37]; s->flags=p[38]; return true;
}

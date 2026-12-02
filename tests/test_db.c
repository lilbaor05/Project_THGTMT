/* Local synthetic DB tests. Never authenticates, connects COM, or uploads. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "db_worker.h"
int main(void) {
  wchar_t path[MAX_PATH],base[MAX_PATH]; char out[8192]; da_sample s={0}; da_db *d; unsigned i;
  assert(GetTempPathW(MAX_PATH,base)); assert(GetTempFileNameW(base,L"dat",0,path));
  d=da_db_open(path); assert(d);
  s.device_id=0x123456789abcdef0ULL; s.session=123; s.sequence=1; s.sht_temp=-101;
  s.sht_rh=5000; s.dht_temp=2500; s.dht_rh=6500; s.sht_status=s.dht_status=DA_SENSOR_OK;
  assert(da_db_enqueue(d,&s)); assert(da_db_enqueue(d,&s)); /* idempotent duplicate */
  for(i=0;i<100;i++) {
    Sleep(20);
    if(da_db_query(d,"2020-01-01T00:00:00.000Z","2099-01-01T00:00:00.000Z",out,sizeof(out)) && strstr(out,"123/1")) break;
  }
  assert(i<100); assert(!strstr(strstr(out,"123/1")+5,"123/1"));
  assert(!da_db_query(d,"2026-02-30T00:00:00.000Z","2099-01-01T00:00:00.000Z",out,sizeof(out)));
  assert(!da_db_refresh_remote(d,"2020-01-01T00:00:00.000Z","2099-01-01T00:00:00.000Z"));
  assert(!da_db_online(d,L"http://example.invalid","bad","test","test")); /* rejected before HTTP */
  s.sequence=2;
  assert(da_db_enqueue_at(d,&s,"2025-01-02T03:04:05.006Z"));
  for(i=0;i<100;i++) {
    Sleep(20);
    if(da_db_query(d,"2025-01-02T03:04:05.006Z","2025-01-02T03:04:05.007Z",out,sizeof(out)) && strstr(out,"123/2"))break;
  }
  assert(i<100 && strstr(out,"2025-01-02T03:04:05.006Z"));
  for(i=3;i<25;i++) {s.sequence=i;assert(da_db_store_at(d,&s,"2025-01-02T03:04:05.006Z"));}
  da_db_close(d);
  d=da_db_open(path); assert(d);
  assert(da_db_query(d,"2020-01-01T00:00:00.000Z","2099-01-01T00:00:00.000Z",out,sizeof(out)) && strstr(out,"123/1"));
  da_db_close(d); assert(DeleteFileW(path));
  puts("PASS: local synthetic DB persistence, duplicate handling, UTC validation, offline gating. No online requests.");
  return 0;
}

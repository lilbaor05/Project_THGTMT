#ifndef DA_SENSORS_H
#define DA_SENSORS_H
#include "protocol.h"
void sensors_init(void);
void sensors_begin(uint32_t now_ms);
void sensors_process(uint32_t now_ms);
bool sensors_busy(void);
void sensors_result(da_sample *s);
#endif

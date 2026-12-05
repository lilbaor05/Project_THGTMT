#ifndef DA_SERIAL_LINUX_H
#define DA_SERIAL_LINUX_H
#include <stdbool.h>
#include <stddef.h>
#include "../common/protocol.h"
#include "db_worker_linux.h"

typedef struct da_serial da_serial;

typedef enum {
    DA_SERIAL_NOTE,
    DA_SERIAL_SAMPLE,
    DA_SERIAL_CONFIG
} da_serial_event_kind;

typedef struct {
    da_serial_event_kind kind;
    char text[192];
    da_sample sample;
    da_config config;
} da_serial_event;

typedef struct {
    bool connected, pending;
    char status[192];
    da_config config;
    unsigned config_revision, db_backlog;
    unsigned long db_dropped;
} da_serial_state;

/* Callback invoked from the serial worker thread with a heap-allocated event.
 * The receiver takes ownership and must call da_serial_event_free(s, ev). */
typedef void (*da_serial_event_cb)(da_serial_event *event, void *user_data);

da_serial *da_serial_create(da_serial_event_cb callback, void *user_data, da_db *db);
bool da_serial_connect(da_serial *s, const char *port);
bool da_serial_disconnect(da_serial *s);
bool da_serial_configure(da_serial *s, const da_config *config);
bool da_serial_state_get(da_serial *s, da_serial_state *state);
void da_serial_event_free(da_serial *s, da_serial_event *event);

/* Detach before draining UI events. No new callbacks are fired after return. */
void da_serial_detach(da_serial *s);
void da_serial_destroy(da_serial *s);

/* Scan /dev for ttyACM* and ttyUSB* devices (sorted). Returns count found. */
size_t da_serial_list_ports(char ports[][64], size_t max_ports);

#endif

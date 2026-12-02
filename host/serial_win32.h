#ifndef DA_SERIAL_WIN32_H
#define DA_SERIAL_WIN32_H
#include <windows.h>
#include "../common/protocol.h"
#include "db_worker.h"
#ifndef _countof
#define _countof(x) (sizeof(x) / sizeof((x)[0]))
#endif
#if defined(__GNUC__) && !defined(__MINGW64_VERSION_MAJOR)
/* Old MinGW uses the pre-C99 swprintf signature; use its bounded variant. */
#define swprintf _snwprintf
/* Older MinGW headers omit these Windows Vista APIs. */
WINBASEAPI ULONGLONG WINAPI GetTickCount64(void);
WINBASEAPI BOOL WINAPI CancelSynchronousIo(HANDLE thread);
#endif

#define DA_WM_SERIAL (WM_APP + 1)
typedef struct da_serial da_serial;
typedef enum { DA_SERIAL_NOTE, DA_SERIAL_SAMPLE, DA_SERIAL_CONFIG } da_serial_event_kind;
typedef struct {
    da_serial_event_kind kind;
    wchar_t text[192];
    da_sample sample;
    da_config config;
} da_serial_event;
typedef struct {
    BOOL connected, pending;
    wchar_t status[192];
    da_config config;
    unsigned config_revision, db_backlog;
    unsigned long db_dropped;
} da_serial_state;

da_serial *da_serial_create(HWND window, da_db *db);
BOOL da_serial_connect(da_serial *s, const wchar_t *port);
BOOL da_serial_disconnect(da_serial *s);
BOOL da_serial_configure(da_serial *s, const da_config *config);
BOOL da_serial_state_get(da_serial *s, da_serial_state *state);
void da_serial_event_free(da_serial *s, da_serial_event *event);
/* Detach on the UI thread before draining DA_WM_SERIAL. No new posts after return. */
void da_serial_detach(da_serial *s);
/* Stop/join and destroy only after detach and draining posted events. */
void da_serial_destroy(da_serial *s);
#endif

#define WIN32_LEAN_AND_MEAN
#include "serial_win32.h"
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <stdio.h>

#define QUEUE_SIZE 16
#define UI_LIMIT 32
#define DB_RETRY_SIZE 128
#define ACK_MS 1500ULL
#define PING_MS 5000ULL
#define WATCHDOG_MS 16000ULL

typedef struct { int kind; wchar_t port[32]; da_config config; } command;
typedef struct { da_sample sample; char utc[25]; } received_sample;
struct da_serial {
    HANDLE thread, wake, stop, com;
    CRITICAL_SECTION lock;
    HWND window;
    da_db *db;
    command queue[QUEUE_SIZE];
    unsigned first, count;
    LONG outstanding, config_busy;
    da_serial_state state;
    da_parser parser;
    uint16_t sequence, request_seq, ping_seq;
    uint8_t request_type, request_payload[DA_CONFIG_SIZE];
    size_t request_length;
    unsigned retries;
    BOOL request_active;
    ULONGLONG request_at, ping_at, pong_at;
    received_sample db_retry[DB_RETRY_SIZE];
    unsigned db_first, db_count;
};

static void post_event(da_serial *s, const da_serial_event *value) {
    da_serial_event *copy;
    /* Posting and HWND detachment share this lock: destruction cannot race a post. */
    EnterCriticalSection(&s->lock);
    if (!s->window || s->outstanding >= UI_LIMIT) { LeaveCriticalSection(&s->lock); return; }
    copy = (da_serial_event *)malloc(sizeof(*copy));
    if (copy) {
        *copy = *value;
        InterlockedIncrement(&s->outstanding);
        if (!PostMessageW(s->window, DA_WM_SERIAL, 0, (LPARAM)copy)) {
            InterlockedDecrement(&s->outstanding); free(copy);
        }
    }
    LeaveCriticalSection(&s->lock);
}
static void note(da_serial *s, const wchar_t *text) {
    da_serial_event e = {0};
    e.kind = DA_SERIAL_NOTE;
    wcsncpy(e.text, text, _countof(e.text) - 1);
    EnterCriticalSection(&s->lock);
    wcsncpy(s->state.status, text, _countof(s->state.status) - 1);
    s->state.status[_countof(s->state.status) - 1] = 0;
    LeaveCriticalSection(&s->lock);
    post_event(s, &e);
}
static void close_port(da_serial *s, const wchar_t *why) {
    if (s->com != INVALID_HANDLE_VALUE) { CloseHandle(s->com); s->com = INVALID_HANDLE_VALUE; }
    memset(&s->parser, 0, sizeof(s->parser));
    s->request_active = FALSE;
    InterlockedExchange(&s->config_busy, 0);
    EnterCriticalSection(&s->lock);
    s->state.connected = FALSE;
    s->first = s->count = 0;
    LeaveCriticalSection(&s->lock);
    note(s, why);
}
static BOOL send_frame(da_serial *s, uint8_t type, uint16_t seq, const uint8_t *data, size_t n) {
    uint8_t bytes[DA_MAX_FRAME]; DWORD written = 0;
    size_t length = da_encode(type, seq, data, n, bytes, sizeof(bytes));
    if (!length || !WriteFile(s->com, bytes, (DWORD)length, &written, NULL) || written != length) {
        close_port(s, L"Serial write failed. Check the cable, then reconnect."); return FALSE;
    }
    return TRUE;
}
static void begin_request(da_serial *s, uint8_t type, const da_config *config) {
    s->request_type = type;
    s->request_seq = ++s->sequence;
    s->request_length = config ? DA_CONFIG_SIZE : 0;
    if (config) da_config_pack(config, s->request_payload);
    s->retries = 0;
    s->request_at = GetTickCount64();
    s->request_active = TRUE;
    InterlockedExchange(&s->config_busy, 1);
    if (send_frame(s, type, s->request_seq, s->request_payload, s->request_length))
        note(s, type == DA_GET_CONFIG ? L"Connected; reading device configuration..." : L"Waiting for configuration acknowledgement...");
}
static void open_port(da_serial *s, const wchar_t *port) {
    wchar_t path[48]; DCB dcb = {0}; COMMTIMEOUTS timeouts = {0};
    if (s->com != INVALID_HANDLE_VALUE) { note(s, L"Already connected. Disconnect before changing ports."); return; }
    swprintf(path, _countof(path), L"\\\\.\\%ls", port);
    s->com = CreateFileW(path, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
    if (s->com == INVALID_HANDLE_VALUE) { close_port(s, L"Cannot open COM port. Check its name and whether another app is using it."); return; }
    dcb.DCBlength = sizeof(dcb);
    if (!GetCommState(s->com, &dcb)) { close_port(s, L"Cannot read COM settings."); return; }
    dcb.BaudRate = CBR_115200; dcb.ByteSize = 8; dcb.Parity = NOPARITY; dcb.StopBits = ONESTOPBIT;
    dcb.fBinary = TRUE; dcb.fParity = FALSE; dcb.fOutxCtsFlow = FALSE; dcb.fOutxDsrFlow = FALSE;
    dcb.fDtrControl = DTR_CONTROL_DISABLE; dcb.fDsrSensitivity = FALSE;
    dcb.fOutX = FALSE; dcb.fInX = FALSE; dcb.fRtsControl = RTS_CONTROL_DISABLE;
    dcb.fErrorChar = FALSE; dcb.fNull = FALSE; dcb.fAbortOnError = FALSE;
    timeouts.ReadIntervalTimeout = MAXDWORD;
    timeouts.ReadTotalTimeoutConstant = 30;
    timeouts.WriteTotalTimeoutConstant = 100;
    if (!SetCommState(s->com, &dcb) || !SetCommTimeouts(s->com, &timeouts) ||
        !PurgeComm(s->com, PURGE_RXCLEAR | PURGE_TXCLEAR)) {
        close_port(s, L"Cannot configure COM port."); return;
    }
    memset(&s->parser, 0, sizeof(s->parser));
    EnterCriticalSection(&s->lock); s->state.connected = TRUE; LeaveCriticalSection(&s->lock);
    s->ping_at = s->pong_at = GetTickCount64();
    begin_request(s, DA_GET_CONFIG, NULL);
}
static void retry_db(da_serial *s) {
    unsigned budget = 8;
    while (s->db_count && budget-- && s->db && da_db_enqueue_at(s->db, &s->db_retry[s->db_first].sample, s->db_retry[s->db_first].utc)) {
        s->db_first = (s->db_first + 1) % DB_RETRY_SIZE; --s->db_count;
    }
    EnterCriticalSection(&s->lock); s->state.db_backlog = s->db_count; LeaveCriticalSection(&s->lock);
}
static void retain_sample(da_serial *s, const da_sample *sample) {
    SYSTEMTIME time;received_sample received;
    GetSystemTime(&time);received.sample=*sample;
    snprintf(received.utc,sizeof received.utc,"%04u-%02u-%02uT%02u:%02u:%02u.%03uZ",
        time.wYear,time.wMonth,time.wDay,time.wHour,time.wMinute,time.wSecond,time.wMilliseconds);
    retry_db(s);
    if (!s->db_count && s->db && da_db_enqueue_at(s->db, sample, received.utc)) return;
    if (s->db && s->db_count < DB_RETRY_SIZE) {
        s->db_retry[(s->db_first + s->db_count) % DB_RETRY_SIZE] = received; ++s->db_count;
        EnterCriticalSection(&s->lock); s->state.db_backlog = s->db_count; LeaveCriticalSection(&s->lock);
    } else {
        EnterCriticalSection(&s->lock); ++s->state.db_dropped; LeaveCriticalSection(&s->lock);
    }
}
static void receive_message(da_serial *s, const da_message *m) {
    da_serial_event e = {0};
    if (m->type == DA_SAMPLE && da_sample_unpack(&e.sample, m->payload, m->length)) {
        e.kind = DA_SERIAL_SAMPLE;
        retain_sample(s, &e.sample);
        post_event(s, &e);
    } else if (m->type == DA_PONG && m->length == 0 && m->sequence == s->ping_seq) {
        s->pong_at = GetTickCount64();
    } else if (s->request_active && m->sequence == s->request_seq) {
        if (m->type == DA_CONFIG && da_config_unpack(&e.config, m->payload, m->length)) {
            s->request_active = FALSE; InterlockedExchange(&s->config_busy, 0);
            e.kind = DA_SERIAL_CONFIG;
            EnterCriticalSection(&s->lock);
            s->state.config = e.config; ++s->state.config_revision;
            LeaveCriticalSection(&s->lock);
            post_event(s, &e); note(s, L"Connected; device configuration confirmed.");
        } else if (m->type == DA_NACK && m->length == 1) {
            wchar_t text[128];
            s->request_active = FALSE; InterlockedExchange(&s->config_busy, 0);
            swprintf(text, _countof(text), L"Device rejected configuration request (code %u).", (unsigned)m->payload[0]);
            note(s, text);
        }
    }
}
static DWORD WINAPI serial_thread(void *arg) {
    da_serial *s = (da_serial *)arg; HANDLE waits[2] = {s->stop, s->wake};
    while (WaitForSingleObject(s->stop, 0) != WAIT_OBJECT_0) {
        command c; BOOL have = FALSE;
        EnterCriticalSection(&s->lock);
        if (s->count) { c = s->queue[s->first]; s->first = (s->first + 1) % QUEUE_SIZE; --s->count; have = TRUE; }
        LeaveCriticalSection(&s->lock);
        if (have) {
            if (c.kind == 1) open_port(s, c.port);
            else if (c.kind == 2) close_port(s, L"Disconnected.");
            else if (s->com != INVALID_HANDLE_VALUE && !s->request_active) begin_request(s, DA_SET_CONFIG, &c.config);
            else { InterlockedExchange(&s->config_busy, s->request_active ? 1 : 0); note(s, L"Configuration not sent: connect and wait for the current request."); }
        }
        if (s->com != INVALID_HANDLE_VALUE) {
            uint8_t bytes[256]; DWORD count = 0, i; ULONGLONG now;
            if (!ReadFile(s->com, bytes, sizeof(bytes), &count, NULL)) { close_port(s, L"Serial device removed or read failed. Reconnect manually."); continue; }
            for (i = 0; i < count; ++i) { da_message m; if (da_parser_push(&s->parser, bytes[i], &m)) receive_message(s, &m); }
            now = GetTickCount64();
            if (s->request_active && now - s->request_at >= ACK_MS) {
                if (s->retries == 3) {
                    s->request_active = FALSE; InterlockedExchange(&s->config_busy, 0);
                    note(s, L"Configuration acknowledgement timed out after three retries; device state is unknown.");
                } else {
                    ++s->retries; s->request_at = now;
                    if (!send_frame(s, s->request_type, s->request_seq, s->request_payload, s->request_length)) continue;
                }
            }
            if (now - s->pong_at >= WATCHDOG_MS) { close_port(s, L"Device watchdog expired. Check the device and reconnect manually."); continue; }
            if (now - s->ping_at >= PING_MS) {
                s->ping_at = now; s->ping_seq = ++s->sequence;
                if (!send_frame(s, DA_PING, s->ping_seq, NULL, 0)) continue;
            }
        } else if (!have) WaitForMultipleObjects(2, waits, FALSE, s->db_count ? 100 : INFINITE);
        retry_db(s);
    }
    /* Drain the ENTIRE retry buffer durably on the background shutdown thread,
       rather than silently freeing all but the first eight queued samples. */
    while(s->db_count && s->db) {
        received_sample *v=&s->db_retry[s->db_first];
        if(!da_db_store_at(s->db,&v->sample,v->utc)) {
            MessageBoxW(NULL,L"Some received samples could not be saved during shutdown. Check local disk space and database access.",L"Unsaved sensor data",MB_OK|MB_ICONERROR);
            break;
        }
        s->db_first=(s->db_first+1)%DB_RETRY_SIZE;--s->db_count;
    }
    close_port(s, L"Stopped."); return 0;
}
static BOOL enqueue(da_serial *s, const command *c) {
    BOOL accepted = FALSE;
    if (!s || !TryEnterCriticalSection(&s->lock)) return FALSE;
    if (s->count < QUEUE_SIZE) { s->queue[(s->first + s->count) % QUEUE_SIZE] = *c; ++s->count; accepted = TRUE; }
    LeaveCriticalSection(&s->lock);
    if (accepted) SetEvent(s->wake);
    return accepted;
}
da_serial *da_serial_create(HWND window, da_db *db) {
    da_serial *s = (da_serial *)calloc(1, sizeof(*s));
    if (!s) return NULL;
    InitializeCriticalSection(&s->lock); s->window = window; s->db = db; s->com = INVALID_HANDLE_VALUE;
    wcscpy(s->state.status, L"Disconnected.");
    s->wake = CreateEventW(NULL, FALSE, FALSE, NULL); s->stop = CreateEventW(NULL, TRUE, FALSE, NULL);
    if (s->wake && s->stop) s->thread = CreateThread(NULL, 0, serial_thread, s, 0, NULL);
    if (!s->thread) { da_serial_destroy(s); return NULL; }
    return s;
}
BOOL da_serial_connect(da_serial *s, const wchar_t *port) {
    command c = {0}; size_t i, n;
    if (!port) return FALSE;
    n = wcslen(port);
    if (n < 4 || n >= _countof(c.port) ||
        (port[0] != L'C' && port[0] != L'c') || (port[1] != L'O' && port[1] != L'o') ||
        (port[2] != L'M' && port[2] != L'm') || port[3] == L'0') return FALSE;
    for (i = 3; i < n; ++i) if (port[i] < L'0' || port[i] > L'9') return FALSE;
    c.kind = 1; wcscpy(c.port, port); return enqueue(s, &c);
}
BOOL da_serial_disconnect(da_serial *s) { command c = {0}; c.kind = 2; return enqueue(s, &c); }
BOOL da_serial_configure(da_serial *s, const da_config *config) {
    command c = {0};
    da_serial_state state;
    if (!s || !da_config_valid(config) || !da_serial_state_get(s, &state) || !state.connected ||
        InterlockedCompareExchange(&s->config_busy, 1, 0)) return FALSE;
    c.kind = 3; c.config = *config;
    if (enqueue(s, &c)) return TRUE;
    InterlockedExchange(&s->config_busy, 0); return FALSE;
}
BOOL da_serial_state_get(da_serial *s, da_serial_state *state) {
    if (!s || !TryEnterCriticalSection(&s->lock)) return FALSE;
    *state = s->state; state->pending = InterlockedCompareExchange(&s->config_busy, 0, 0) != 0;
    LeaveCriticalSection(&s->lock); return TRUE;
}
void da_serial_event_free(da_serial *s, da_serial_event *event) { free(event); InterlockedDecrement(&s->outstanding); }
void da_serial_detach(da_serial *s) {
    if (!s) return;
    EnterCriticalSection(&s->lock); s->window = NULL; LeaveCriticalSection(&s->lock);
    SetEvent(s->stop); SetEvent(s->wake);
    /* Cancel a synchronous operation if a USB driver ignores its configured timeout. */
    if (s->thread) CancelSynchronousIo(s->thread);
}
void da_serial_destroy(da_serial *s) {
    if (!s) return;
    da_serial_detach(s);
    if (s->thread) { WaitForSingleObject(s->thread, INFINITE); CloseHandle(s->thread); }
    if (s->stop) CloseHandle(s->stop);
    if (s->wake) CloseHandle(s->wake);
    DeleteCriticalSection(&s->lock); free(s);
}

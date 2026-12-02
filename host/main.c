#define WIN32_LEAN_AND_MEAN
#define UNICODE
#define _UNICODE
#ifndef _WIN32_IE
#define _WIN32_IE 0x0600
#endif
#include <windows.h>
#include <commctrl.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include "serial_win32.h"
#include "sensor_math.h"
#ifndef WC_ERR_INVALID_CHARS
#define WC_ERR_INVALID_CHARS 0x00000080
#endif
#if defined(__GNUC__) && !defined(__MINGW64_VERSION_MAJOR)
#define swprintf _snwprintf
#endif
static void clear_secret(void *p, size_t n) {
    volatile unsigned char *bytes = (volatile unsigned char *)p;
    while (n--) *bytes++ = 0;
}

#define ID_CONNECT 100
#define ID_DISCONNECT 101
#define ID_SEND 102
#define ID_QUERY 103
#define ID_ONLINE 104
#define ID_OFFLINE 105
#define ID_DOWNLOAD 106
#define POLL_TIMER 1
#define CLOSE_TIMER 2

typedef struct {
    HWND window, port, connect, disconnect, sample, adv, filter, display, send;
    HWND serial_status, sht, dht, identity, from, to, query, download, results;
    HWND url, key, email, password, online, offline, db_status, ingest_status;
    HFONT font, heading;
    da_db *db;
    da_serial *serial;
    HANDLE cleanup;
    BOOL closing, online_requested, was_connected;
    unsigned config_revision;
} app;
static app a;

static HWND control(const wchar_t *type, const wchar_t *text, DWORD style, int x, int y, int w, int h, int id) {
    HWND c = CreateWindowExW(!wcscmp(type, L"EDIT") ? WS_EX_CLIENTEDGE : 0, type, text,
        WS_CHILD | WS_VISIBLE | style, x, y, w, h, a.window, (HMENU)(INT_PTR)id, GetModuleHandleW(NULL), NULL);
    SendMessageW(c, WM_SETFONT, (WPARAM)a.font, TRUE);
    return c;
}
static void label(const wchar_t *text, int x, int y, int w) { (void)control(L"STATIC", text, 0, x, y, w, 24, 0); }
static void section(const wchar_t *text, int y) {
    HWND c = control(L"STATIC", text, 0, 20, y, 930, 26, 0);
    SendMessageW(c, WM_SETFONT, (WPARAM)a.heading, TRUE);
}
static HWND edit(const wchar_t *text, int x, int y, int w, unsigned limit, DWORD extra) {
    HWND c = control(L"EDIT", text, WS_TABSTOP | ES_AUTOHSCROLL | extra, x, y, w, 26, 0);
    SendMessageW(c, EM_SETLIMITTEXT, limit, 0); return c;
}
static HWND button(const wchar_t *text, int x, int y, int w, int id) {
    return control(L"BUTTON", text, WS_TABSTOP | BS_PUSHBUTTON, x, y, w, 28, id);
}
static void error(const wchar_t *text) { MessageBoxW(a.window, text, L"Check input", MB_OK | MB_ICONWARNING); }
static BOOL number(HWND input, uint32_t min, uint32_t max, uint32_t *out) {
    wchar_t text[24]; size_t i; uint32_t n = 0;
    int length = GetWindowTextLengthW(input);
    if (length < 1 || length >= (int)_countof(text)) return FALSE;
    GetWindowTextW(input, text, _countof(text));
    for (i = 0; text[i]; ++i) {
        unsigned digit;
        if (text[i] < L'0' || text[i] > L'9') return FALSE;
        digit = (unsigned)(text[i] - L'0');
        if (n > max / 10 || (n == max / 10 && digit > max % 10)) return FALSE;
        n = n * 10 + digit;
    }
    if (n < min) return FALSE;
    *out = n; return TRUE;
}
static void set_number(HWND input, uint32_t n) { wchar_t text[24]; swprintf(text, _countof(text), L"%u", (unsigned)n); SetWindowTextW(input, text); }
static void apply_config(const da_config *c) {
    set_number(a.sample, c->sample_ms); set_number(a.adv, c->adv_ms);
    set_number(a.filter, c->filter); set_number(a.display, c->display);
}
static const wchar_t *sensor_status(uint8_t s) {
    switch (s) {
    case DA_SENSOR_OK: return L"OK";
    case DA_SENSOR_TIMEOUT: return L"Timeout";
    case DA_SENSOR_CHECKSUM: return L"Checksum error";
    case DA_SENSOR_BUS_ERROR: return L"Bus error";
    case DA_SENSOR_PENDING: return L"Pending";
    case DA_SENSOR_DISABLED: return L"Disabled";
    case DA_RFID_NO_CARD: return L"No card";
    default: return L"Unknown status";
    }
}
static void sensor_text(HWND label_window, const wchar_t *name, int16_t temp, uint16_t rh, uint8_t status) {
    wchar_t text[192];
    if (status == DA_SENSOR_OK)
        swprintf(text, _countof(text), L"%ls    Temperature %.2f C    RH %.2f %%    Status: %ls", name, temp / 100.0, rh / 100.0, sensor_status(status));
    else swprintf(text, _countof(text), L"%ls    Temperature --    RH --    Status: %ls", name, sensor_status(status));
    SetWindowTextW(label_window, text);
}
static void rfid_text(HWND label_window, const da_sample *s) {
    wchar_t text[192], uid_w[32] = L"--";
    if (s->rfid_status == DA_SENSOR_OK && s->rfid_uid_len > 0 && s->rfid_uid_len <= DA_RFID_MAX_UID) {
        size_t pos = 0;
        for (uint8_t i = 0; i < s->rfid_uid_len && pos + 4 < _countof(uid_w); i++) {
            pos += (size_t)swprintf(uid_w + pos, _countof(uid_w) - pos, i ? L":%02X" : L"%02X", s->rfid_uid[i]);
        }
        swprintf(text, _countof(text), L"RC522    UID: %ls    SAK: 0x%02X (%hs)    Status: OK",
                 uid_w, s->rfid_sak, da_rc522_card_type(s->rfid_sak));
    } else {
        swprintf(text, _countof(text), L"RC522    UID: %ls    Status: %ls",
                 s->rfid_status == DA_RFID_NO_CARD ? L"(No card)" : L"--", sensor_status(s->rfid_status));
    }
    SetWindowTextW(label_window, text);
}
static void show_sample(const da_sample *s) {
    wchar_t text[192];
    sensor_text(a.sht, L"HTU21D", s->sht_temp, s->sht_rh, s->sht_status);
    rfid_text(a.dht, s);
    swprintf(text, _countof(text), L"Device %016llX    Session %u    Sample %u    Uptime %u ms    Flags 0x%02X",
        (unsigned long long)s->device_id, (unsigned)s->session, (unsigned)s->sequence, (unsigned)s->uptime_ms, (unsigned)s->flags);
    SetWindowTextW(a.identity, text);
}
static void utf8_display(HWND target, const char *text) {
    int n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text, -1, NULL, 0);
    wchar_t *wide;
    if (!n) { SetWindowTextW(target, L"Invalid UTF-8 returned by database."); return; }
    wide = (wchar_t *)malloc((size_t)n * sizeof(*wide));
    if (!wide) { SetWindowTextW(target, L"Not enough memory to show database results."); return; }
    MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text, -1, wide, n);
    SetWindowTextW(target, wide); free(wide);
}
static BOOL utc(HWND input, char out[25]) {
    wchar_t text[32]; SYSTEMTIME st = {0}, back = {0}; FILETIME ft; int i;
    if (GetWindowTextLengthW(input) != 24) return FALSE;
    GetWindowTextW(input, text, _countof(text));
    for (i = 0; i < 24; ++i) {
        wchar_t expected = i == 4 || i == 7 ? L'-' : i == 10 ? L'T' : i == 13 || i == 16 ? L':' : i == 19 ? L'.' : i == 23 ? L'Z' : 0;
        if (expected ? text[i] != expected : text[i] < L'0' || text[i] > L'9') return FALSE;
        out[i] = (char)text[i];
    }
    out[24] = 0;
#define TWO(p) ((text[p] - L'0') * 10 + text[(p)+1] - L'0')
    st.wYear = (WORD)(TWO(0) * 100 + TWO(2)); st.wMonth = (WORD)TWO(5); st.wDay = (WORD)TWO(8);
    st.wHour = (WORD)TWO(11); st.wMinute = (WORD)TWO(14); st.wSecond = (WORD)TWO(17);
#undef TWO
    if (st.wYear < 1601 || st.wMonth < 1 || st.wMonth > 12 || st.wDay < 1 || st.wDay > 31 || st.wHour > 23 || st.wMinute > 59 || st.wSecond > 59) return FALSE;
    if (!SystemTimeToFileTime(&st, &ft) || !FileTimeToSystemTime(&ft, &back)) return FALSE;
    return st.wYear == back.wYear && st.wMonth == back.wMonth && st.wDay == back.wDay;
}
static BOOL utf8_input(HWND input, char *out, int capacity) {
    wchar_t wide[2048]; int length = GetWindowTextLengthW(input), result;
    if (length < 1 || length >= (int)_countof(wide)) return FALSE;
    GetWindowTextW(input, wide, _countof(wide));
    result = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, wide, -1, out, capacity, NULL, NULL);
    clear_secret(wide, sizeof(wide)); return result > 0;
}
static void enable_online(void) {
    wchar_t url[1024]; char key[2048] = {0}, email[1024] = {0}, password[2048] = {0}; BOOL accepted = FALSE;
    GetWindowTextW(a.url, url, _countof(url));
    /* Never accept a service-role/secret key in the publishable-key field. */
    if (!a.db) { error(L"Local database is unavailable; online mode was not enabled."); goto done; }
    if (wcsncmp(url, L"https://", 8) || !url[8]) { error(L"Enter an HTTPS project URL."); goto done; }
    if (!utf8_input(a.key, key, sizeof(key)) || !utf8_input(a.email, email, sizeof(email)) || !utf8_input(a.password, password, sizeof(password))) {
        error(L"Enter a publishable key, email and password within the field limits."); goto done;
    }
    /* The DB boundary classifies legacy JWT roles and rejects service_role
       and sb_secret keys before any network activity. Never print a key. */
    accepted = da_db_online(a.db, url, key, email, password);
    if (!accepted) error(L"Online request was not queued. Use a publishable or legacy anon key, never a service-role/secret key, and check database status.");
    else { a.online_requested = TRUE; EnableWindow(a.download, TRUE); }
done:
    SetWindowTextW(a.password, L"");
    clear_secret(password, sizeof(password)); clear_secret(key, sizeof(key)); clear_secret(email, sizeof(email));
}
static DWORD WINAPI cleanup_thread(void *unused) {
    (void)unused;
    da_serial_destroy(a.serial); a.serial = NULL;
    da_db_close(a.db); a.db = NULL; return 0;
}
static void drain_serial(void) {
    MSG m;
    while (PeekMessageW(&m, a.window, DA_WM_SERIAL, DA_WM_SERIAL, PM_REMOVE))
        da_serial_event_free(a.serial, (da_serial_event *)m.lParam);
}
static void begin_close(void) {
    if (a.closing) return;
    a.closing = TRUE; KillTimer(a.window, POLL_TIMER);
    da_serial_detach(a.serial); drain_serial();
    SetWindowTextW(a.serial_status, L"Closing workers safely...");
    EnableWindow(a.window, FALSE);
    a.cleanup = CreateThread(NULL, 0, cleanup_thread, NULL, 0, NULL);
    if (a.cleanup) SetTimer(a.window, CLOSE_TIMER, 50, NULL);
    else {
        /* Keep the HWND and resources valid; the user can retry closing if
           Windows could not allocate a shutdown thread. */
        a.closing = FALSE; EnableWindow(a.window, TRUE);
        SetWindowTextW(a.serial_status, L"Cannot start shutdown worker. Retry closing the window.");
    }
}
static void refresh(void) {
    da_serial_state state; char status[2048] = {0};
    if (da_serial_state_get(a.serial, &state)) {
        wchar_t ingest[160];
        swprintf(ingest, _countof(ingest), L"Host DB retry backlog: %u; samples dropped: %lu%ls", state.db_backlog, state.db_dropped,
            state.db_dropped ? L". Some samples could not be retained." : L"");
        SetWindowTextW(a.ingest_status, ingest);
        SetWindowTextW(a.serial_status, state.status);
        if (a.was_connected && !state.connected) {
            SetWindowTextW(a.sht, L"HTU21D   Temperature --    RH --    Status: disconnected");
            SetWindowTextW(a.dht, L"RC522    UID: --    Status: disconnected");
            SetWindowTextW(a.identity, L"No live device connection. Reconnect manually.");
        }
        a.was_connected = state.connected;
        EnableWindow(a.connect, !state.connected); EnableWindow(a.disconnect, state.connected);
        EnableWindow(a.send, state.connected && !state.pending);
        if (state.config_revision != a.config_revision) { apply_config(&state.config); a.config_revision = state.config_revision; }
    }
    if (a.db) { da_db_status(a.db, status, sizeof(status)); status[sizeof(status)-1] = 0; utf8_display(a.db_status, status); }
}
static void make_ui(void) {
    SYSTEMTIME now; wchar_t time_text[32];
    a.font = CreateFontW(-16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    a.heading = CreateFontW(-19, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    section(L"Device connection", 14);
    label(L"COM port", 20, 50, 85); a.port = edit(L"", 108, 46, 130, 30, 0);
    a.connect = button(L"Connect", 252, 46, 112, ID_CONNECT); a.disconnect = button(L"Disconnect", 376, 46, 112, ID_DISCONNECT);
    label(L"115200 baud, 8N1. Enter the port shown in Device Manager.", 508, 50, 430);
    a.serial_status = control(L"STATIC", L"Disconnected. Enter a COM port to begin.", 0, 20, 82, 930, 26, 0);
    section(L"Device configuration", 116);
    label(L"Sample ms (500-60000)", 20, 151, 185); a.sample = edit(L"1000", 205, 147, 96, 23, 0);
    label(L"Advertising ms (100-10000)", 328, 151, 210); a.adv = edit(L"1000", 540, 147, 96, 23, 0);
    label(L"Filter (0/1)", 20, 187, 90); a.filter = edit(L"0", 110, 183, 58, 23, 0);
    label(L"Display (0/1)", 197, 187, 105); a.display = edit(L"1", 303, 183, 58, 23, 0);
    a.send = button(L"Send config", 394, 182, 132, ID_SEND);
    label(L"Configuration is read from the device on every connection.", 550, 187, 400);
    section(L"Sensor readings", 224);
    a.sht = control(L"STATIC", L"HTU21D   Temperature --    RH --    Status: no sample", 0, 20, 260, 930, 24, 0);
    a.dht = control(L"STATIC", L"RC522    UID: --    Status: no sample", 0, 20, 289, 930, 24, 0);
    a.identity = control(L"STATIC", L"No device samples received.", 0, 20, 318, 930, 24, 0);
    section(L"Local history", 353);
    GetSystemTime(&now);
    swprintf(time_text, _countof(time_text), L"%04u-%02u-%02uT00:00:00.000Z", now.wYear, now.wMonth, now.wDay);
    label(L"From UTC", 20, 391, 75); a.from = edit(time_text, 100, 387, 235, 24, 0);
    swprintf(time_text, _countof(time_text), L"%04u-%02u-%02uT%02u:%02u:%02u.000Z", now.wYear, now.wMonth, now.wDay, now.wHour, now.wMinute, now.wSecond);
    label(L"To (excl.)", 344, 391, 76); a.to = edit(time_text, 420, 387, 235, 24, 0);
    a.query = button(L"Query local DB", 670, 386, 125, ID_QUERY);
    a.download = button(L"Download online", 805, 386, 145, ID_DOWNLOAD);
    EnableWindow(a.download, FALSE);
    a.results = control(L"EDIT", L"Use YYYY-MM-DDTHH:MM:SS.mmmZ. Queries use only the local database.", WS_TABSTOP | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | ES_AUTOHSCROLL | WS_VSCROLL | WS_HSCROLL, 20, 424, 930, 120, 0);
    section(L"Optional online upload", 558);
    label(L"Off until you click Enable online. Your click permits uploading stored samples.", 20, 590, 930);
    label(L"Project HTTPS URL", 20, 626, 160); a.url = edit(L"", 186, 622, 400, 1023, 0);
    label(L"Email", 609, 626, 60); a.email = edit(L"", 675, 622, 275, 255, 0);
    label(L"Publishable key", 20, 662, 160); a.key = edit(L"", 186, 658, 400, 1023, 0);
    label(L"Password", 595, 662, 76); a.password = edit(L"", 675, 658, 275, 511, ES_PASSWORD);
    label(L"Publishable / anon key is public, not secret. No service-role keys. Password is cleared; tokens are never logged.", 20, 694, 930);
    a.online = button(L"Enable online", 20, 724, 150, ID_ONLINE); a.offline = button(L"Go offline", 185, 724, 125, ID_OFFLINE);
    a.db_status = control(L"STATIC", L"Opening local database...", 0, 330, 726, 620, 48, 0);
    a.ingest_status = control(L"STATIC", L"Host DB retry backlog: 0; samples dropped: 0", 0, 20, 779, 930, 24, 0);
    EnableWindow(a.send, FALSE); EnableWindow(a.disconnect, FALSE);
}
static LRESULT CALLBACK window_proc(HWND window, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE: {
        wchar_t path[32768]; DWORD n;
        a.window = window; make_ui();
        n = GetModuleFileNameW(NULL, path, _countof(path));
        if (n && n < _countof(path)) {
            wchar_t *slash = wcsrchr(path, L'\\');
            if (slash && (size_t)(slash - path) + 12 < _countof(path)) { wcscpy(slash + 1, L"samples.db"); a.db = da_db_open(path); }
        }
        if (!a.db) SetWindowTextW(a.db_status, L"Local DB could not open beside the executable. Samples will not be stored.");
        a.serial = da_serial_create(window, a.db);
        if (!a.serial) { SetWindowTextW(a.serial_status, L"Serial worker could not start."); EnableWindow(a.connect, FALSE); }
        SetTimer(window, POLL_TIMER, 500, NULL); return 0;
    }
    case DA_WM_SERIAL: {
        da_serial_event *e = (da_serial_event *)lp;
        if (!a.closing) {
            if (e->kind == DA_SERIAL_SAMPLE) show_sample(&e->sample);
            else if (e->kind == DA_SERIAL_NOTE) SetWindowTextW(a.serial_status, e->text);
            /* Confirmed configuration is consumed via revision polling, so
               a dropped bounded notification cannot lose acknowledgement. */
        }
        da_serial_event_free(a.serial, e); return 0;
    }
    case WM_TIMER:
        if (wp == POLL_TIMER && !a.closing) refresh();
        else if (wp == CLOSE_TIMER && a.cleanup && WaitForSingleObject(a.cleanup, 0) == WAIT_OBJECT_0) { KillTimer(window, CLOSE_TIMER); DestroyWindow(window); }
        return 0;
    case WM_COMMAND:
        if (a.closing || HIWORD(wp) != BN_CLICKED) break;
        switch (LOWORD(wp)) {
        case ID_CONNECT: {
            wchar_t port[32]; GetWindowTextW(a.port, port, _countof(port));
            if (!da_serial_connect(a.serial, port)) error(L"Enter COM followed by a positive port number, or retry if the command queue is full.");
            break;
        }
        case ID_DISCONNECT:
            if (!da_serial_disconnect(a.serial)) error(L"Serial command queue is busy. Retry disconnect.");
            else { SetWindowTextW(a.sht, L"HTU21D   No live sample (disconnect requested)."); SetWindowTextW(a.dht, L"RC522    No live sample (disconnect requested)."); }
            break;
        case ID_SEND: {
            da_config config; uint32_t filter, display;
            if (!number(a.sample, DA_MIN_SAMPLE_MS, DA_MAX_SAMPLE_MS, &config.sample_ms) ||
                !number(a.adv, DA_MIN_ADV_MS, DA_MAX_ADV_MS, &config.adv_ms) ||
                !number(a.filter, 0, 1, &filter) || !number(a.display, 0, 1, &display)) {
                error(L"Use digits only: sample 500-60000 ms, advertising 100-10000 ms, filter/display 0 or 1."); break;
            }
            config.filter = (uint8_t)filter; config.display = (uint8_t)display;
            if (!da_serial_configure(a.serial, &config)) error(L"Connect and wait for the current configuration request, then retry.");
            else EnableWindow(a.send, FALSE);
            break;
        }
        case ID_QUERY: {
            char from[25], to[25], *result;
            if (!utc(a.from, from) || !utc(a.to, to) || strcmp(from, to) >= 0) { error(L"Enter real UTC dates as YYYY-MM-DDTHH:MM:SS.mmmZ; From must be before exclusive To."); break; }
            if (!a.db) { error(L"Local database is unavailable."); break; }
            result = (char *)calloc(65536, 1);
            if (!result) { error(L"Not enough memory for query results."); break; }
            if (!da_db_query(a.db, from, to, result, 65536)) SetWindowTextW(a.results, L"Local query failed. Check database status.");
            else { result[65535] = 0; utf8_display(a.results, result); }
            free(result); break;
        }
        case ID_DOWNLOAD: {
            char from[25], to[25];
            if (!utc(a.from, from) || !utc(a.to, to) || strcmp(from, to) >= 0) { error(L"Enter a nonempty UTC range as YYYY-MM-DDTHH:MM:SS.mmmZ."); break; }
            if (!a.db || !a.online_requested) { error(L"Click Enable online first; download was not started."); break; }
            if (!da_db_refresh_remote(a.db, from, to)) error(L"Online download was not queued. Check database status and retry.");
            else SetWindowTextW(a.results, L"Online download queued. Watch database status, then click Query local DB to view the cached rows.");
            break;
        }
        case ID_ONLINE: enable_online(); break;
        case ID_OFFLINE:
            if (a.db) da_db_offline(a.db);
            a.online_requested = FALSE; EnableWindow(a.download, FALSE); SetWindowTextW(a.password, L""); break;
        } return 0;
    case WM_CLOSE: begin_close(); return 0;
    case WM_DESTROY:
        KillTimer(window, POLL_TIMER); KillTimer(window, CLOSE_TIMER);
        if (!a.closing) { da_serial_detach(a.serial); drain_serial(); a.cleanup = CreateThread(NULL, 0, cleanup_thread, NULL, 0, NULL); a.closing = TRUE; }
        PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(window, msg, wp, lp);
}
int WINAPI wWinMain(HINSTANCE instance, HINSTANCE previous, PWSTR command_line, int show) {
    WNDCLASSEXW wc = {0}; MSG msg; HWND window; INITCOMMONCONTROLSEX init = {sizeof(init), ICC_STANDARD_CLASSES};
    (void)previous; (void)command_line;
    InitCommonControlsEx(&init);
    wc.cbSize = sizeof(wc); wc.lpfnWndProc = window_proc; wc.hInstance = instance;
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW); wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1); wc.lpszClassName = L"DoAnSensorHost";
    if (!RegisterClassExW(&wc)) return 1;
    window = CreateWindowExW(WS_EX_CONTROLPARENT, wc.lpszClassName, L"Sensor host | Local acquisition", WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 990, 850, NULL, NULL, instance, NULL);
    if (!window) return 1;
    ShowWindow(window, show); UpdateWindow(window);
    while (GetMessageW(&msg, NULL, 0, 0) > 0) { if (!IsDialogMessageW(window, &msg)) { TranslateMessage(&msg); DispatchMessageW(&msg); } }
    if (a.cleanup) { WaitForSingleObject(a.cleanup, INFINITE); CloseHandle(a.cleanup); }
    else { da_serial_detach(a.serial); drain_serial(); da_serial_destroy(a.serial); da_db_close(a.db); }
    if (a.font) DeleteObject(a.font);
    if (a.heading) DeleteObject(a.heading);
    return (int)msg.wParam;
}
#if defined(__GNUC__) && !defined(__MINGW64_VERSION_MAJOR)
/* MinGW.org 6 uses WinMain startup and has no -municode option. All UI/COM
 * operations still use wide Win32 APIs; command-line text is unused. */
int WINAPI WinMain(HINSTANCE instance,HINSTANCE previous,LPSTR command_line,int show) {
    (void)command_line;
    return wWinMain(instance,previous,NULL,show);
}
#endif

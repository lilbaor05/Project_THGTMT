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

#define CLR_CANVAS      RGB(243, 245, 248)
#define CLR_CARD        RGB(255, 255, 255)
#define CLR_BORDER      RGB(220, 226, 234)
#define CLR_HEADER      RGB(30, 41, 59)
#define CLR_TEXT        RGB(15, 23, 42)
#define CLR_MUTED       RGB(100, 116, 139)
#define CLR_TEMP        RGB(15, 118, 110)
#define CLR_RH          RGB(3, 105, 161)
#define CLR_UID         RGB(30, 41, 59)
#define CLR_OK          RGB(21, 128, 61)

typedef struct {
    HWND window, port, connect, disconnect, sample, adv, filter, display, send;
    HWND serial_status, identity, from, to, query, download, results;
    HWND url, key, email, password, online, offline, db_status, ingest_status;
    HWND kpi_temp, kpi_temp_sub, kpi_rh, kpi_rh_sub, kpi_uid, kpi_uid_type, kpi_uid_sub;
    HFONT font, font_small, heading, kpi_font, mono_font, mono_kpi;
    HBRUSH canvas_brush, card_brush, header_brush;
    HPEN border_pen;
    da_db *db;
    da_serial *serial;
    HANDLE cleanup;
    BOOL closing, online_requested, was_connected;
    unsigned config_revision;
    uint8_t last_uid[DA_RFID_MAX_UID];
    uint8_t last_uid_len;
    uint8_t last_sak;
    BOOL has_card;
} app;
static app a;

static HWND control(const wchar_t *type, const wchar_t *text, DWORD style, int x, int y, int w, int h, int id) {
    HWND c = CreateWindowExW(!wcscmp(type, L"EDIT") ? WS_EX_CLIENTEDGE : 0, type, text,
        WS_CHILD | WS_VISIBLE | style, x, y, w, h, a.window, (HMENU)(INT_PTR)id, GetModuleHandleW(NULL), NULL);
    SendMessageW(c, WM_SETFONT, (WPARAM)a.font, TRUE);
    return c;
}
static HWND label_f(const wchar_t *text, int x, int y, int w, int h, HFONT f) {
    HWND c = control(L"STATIC", text, SS_NOPREFIX, x, y, w, h, 0);
    if (f) SendMessageW(c, WM_SETFONT, (WPARAM)f, TRUE);
    return c;
}
static void label(const wchar_t *text, int x, int y, int w) { (void)label_f(text, x, y, w, 22, a.font); }
static void card_heading(const wchar_t *text, int x, int y, int w) { (void)label_f(text, x, y, w, 24, a.heading); }
static HWND edit(const wchar_t *text, int x, int y, int w, unsigned limit, DWORD extra) {
    HWND c = control(L"EDIT", text, WS_TABSTOP | ES_AUTOHSCROLL | extra, x, y, w, 26, 0);
    SendMessageW(c, EM_SETLIMITTEXT, limit, 0);
    return c;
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
    *out = n;
    return TRUE;
}
static void set_number(HWND input, uint32_t n) {
    wchar_t text[24];
    swprintf(text, _countof(text), L"%u", (unsigned)n);
    SetWindowTextW(input, text);
}
static void apply_config(const da_config *c) {
    set_number(a.sample, c->sample_ms);
    set_number(a.adv, c->adv_ms);
    set_number(a.filter, c->filter);
    set_number(a.display, c->display);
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
    default: return L"Unknown";
    }
}
static void format_uid(const uint8_t *uid, uint8_t len, wchar_t *out, size_t cap) {
    size_t pos = 0;
    if (!len || len > DA_RFID_MAX_UID) { swprintf(out, cap, L"--"); return; }
    for (uint8_t i = 0; i < len && pos + 4 < cap; ++i) {
        pos += (size_t)swprintf(out + pos, cap - pos, i ? L":%02X" : L"%02X", uid[i]);
    }
}
static void update_rfid_ui(uint8_t status) {
    wchar_t uid_w[40], type_w[96], sub_w[96];
    if (a.has_card) {
        format_uid(a.last_uid, a.last_uid_len, uid_w, _countof(uid_w));
        swprintf(type_w, _countof(type_w), L"%hs  (SAK 0x%02X, %uB)",
                 da_rc522_card_type(a.last_sak), a.last_sak, (unsigned)a.last_uid_len);
        if (status == DA_SENSOR_OK) {
            swprintf(sub_w, _countof(sub_w), L"Status: Card present (OK)");
        } else if (status == DA_RFID_NO_CARD) {
            swprintf(sub_w, _countof(sub_w), L"Status: Holding last card");
        } else {
            swprintf(sub_w, _countof(sub_w), L"Status: Holding last card (%ls)", sensor_status(status));
        }
        SetWindowTextW(a.kpi_uid, uid_w);
        SetWindowTextW(a.kpi_uid_type, type_w);
        SetWindowTextW(a.kpi_uid_sub, sub_w);
    } else {
        SetWindowTextW(a.kpi_uid, status == DA_RFID_NO_CARD ? L"NO CARD" : L"--");
        SetWindowTextW(a.kpi_uid_type, L"Tap a 13.56 MHz RFID card");
        swprintf(sub_w, _countof(sub_w), L"Status: %ls", sensor_status(status));
        SetWindowTextW(a.kpi_uid_sub, sub_w);
    }
}
static void show_sample(const da_sample *s) {
    wchar_t text[192], sub[96];
    if (s->sht_status == DA_SENSOR_OK) {
        swprintf(text, _countof(text), L"%.2f \x00B0C", s->sht_temp / 100.0);
        SetWindowTextW(a.kpi_temp, text);
        swprintf(text, _countof(text), L"%.2f %%", s->sht_rh / 100.0);
        SetWindowTextW(a.kpi_rh, text);
    } else {
        SetWindowTextW(a.kpi_temp, L"--.-- \x00B0C");
        SetWindowTextW(a.kpi_rh, L"--.-- %");
    }
    swprintf(sub, _countof(sub), L"Status: %ls", sensor_status(s->sht_status));
    SetWindowTextW(a.kpi_temp_sub, sub);
    SetWindowTextW(a.kpi_rh_sub, sub);

    /* Latch the last scanned card UID until a new card is tapped. */
    if (s->rfid_status == DA_SENSOR_OK && s->rfid_uid_len > 0 && s->rfid_uid_len <= DA_RFID_MAX_UID) {
        memcpy(a.last_uid, s->rfid_uid, DA_RFID_MAX_UID);
        a.last_uid_len = s->rfid_uid_len;
        a.last_sak = s->rfid_sak;
        a.has_card = TRUE;
    }
    update_rfid_ui(s->rfid_status);

    swprintf(text, _countof(text),
             L"Device: %016llX   |   Session: %u   |   Sample: #%u   |   Uptime: %u ms   |   Flags: 0x%02X",
             (unsigned long long)s->device_id, (unsigned)s->session, (unsigned)s->sequence,
             (unsigned)s->uptime_ms, (unsigned)s->flags);
    SetWindowTextW(a.identity, text);
}
static void utf8_display(HWND target, const char *text) {
    int n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text, -1, NULL, 0);
    wchar_t *wide;
    if (!n) { SetWindowTextW(target, L"Invalid UTF-8 returned by database."); return; }
    wide = (wchar_t *)malloc((size_t)n * sizeof(*wide));
    if (!wide) { SetWindowTextW(target, L"Not enough memory to show database results."); return; }
    MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text, -1, wide, n);
    SetWindowTextW(target, wide);
    free(wide);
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
    clear_secret(wide, sizeof(wide));
    return result > 0;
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
    accepted = da_db_online(a.db, url, key, email, password);
    if (!accepted) error(L"Online request was not queued. Use a publishable or legacy anon key, never a service-role/secret key, and check database status.");
    else { a.online_requested = TRUE; EnableWindow(a.download, TRUE); }
done:
    SetWindowTextW(a.password, L"");
    clear_secret(password, sizeof(password));
    clear_secret(key, sizeof(key));
    clear_secret(email, sizeof(email));
}
static DWORD WINAPI cleanup_thread(void *unused) {
    (void)unused;
    da_serial_destroy(a.serial); a.serial = NULL;
    da_db_close(a.db); a.db = NULL;
    return 0;
}
static void drain_serial(void) {
    MSG m;
    while (PeekMessageW(&m, a.window, DA_WM_SERIAL, DA_WM_SERIAL, PM_REMOVE))
        da_serial_event_free(a.serial, (da_serial_event *)m.lParam);
}
static void begin_close(void) {
    if (a.closing) return;
    a.closing = TRUE;
    KillTimer(a.window, POLL_TIMER);
    da_serial_detach(a.serial);
    drain_serial();
    SetWindowTextW(a.serial_status, L"Closing workers safely...");
    EnableWindow(a.window, FALSE);
    a.cleanup = CreateThread(NULL, 0, cleanup_thread, NULL, 0, NULL);
    if (a.cleanup) SetTimer(a.window, CLOSE_TIMER, 50, NULL);
    else {
        a.closing = FALSE;
        EnableWindow(a.window, TRUE);
        SetWindowTextW(a.serial_status, L"Cannot start shutdown worker. Retry closing the window.");
    }
}
static void refresh(void) {
    da_serial_state state; char status[2048] = {0};
    if (da_serial_state_get(a.serial, &state)) {
        wchar_t ingest[160];
        swprintf(ingest, _countof(ingest), L"Host DB retry backlog: %u   |   Samples dropped: %lu%ls",
                 state.db_backlog, state.db_dropped,
                 state.db_dropped ? L" (some samples could not be retained)" : L"");
        SetWindowTextW(a.ingest_status, ingest);
        SetWindowTextW(a.serial_status, state.status);
        if (a.was_connected && !state.connected) {
            SetWindowTextW(a.kpi_temp, L"--.-- \x00B0C");
            SetWindowTextW(a.kpi_rh, L"--.-- %");
            SetWindowTextW(a.kpi_temp_sub, L"Status: Disconnected");
            SetWindowTextW(a.kpi_rh_sub, L"Status: Disconnected");
            if (a.has_card) SetWindowTextW(a.kpi_uid_sub, L"Status: Holding last card (disconnected)");
            else SetWindowTextW(a.kpi_uid_sub, L"Status: Disconnected");
            SetWindowTextW(a.identity, L"No live device connection. Reconnect manually.");
        }
        a.was_connected = state.connected;
        EnableWindow(a.connect, !state.connected);
        EnableWindow(a.disconnect, state.connected);
        EnableWindow(a.send, state.connected && !state.pending);
        if (state.config_revision != a.config_revision) {
            apply_config(&state.config);
            a.config_revision = state.config_revision;
        }
    }
    if (a.db) {
        da_db_status(a.db, status, sizeof(status));
        status[sizeof(status) - 1] = 0;
        utf8_display(a.db_status, status);
    }
}
static void draw_card(HDC hdc, int x, int y, int w, int h) {
    HGDIOBJ old_brush = SelectObject(hdc, a.card_brush);
    HGDIOBJ old_pen = SelectObject(hdc, a.border_pen);
    RoundRect(hdc, x, y, x + w, y + h, 10, 10);
    SelectObject(hdc, old_brush);
    SelectObject(hdc, old_pen);
}
static void paint_window(HWND window) {
    PAINTSTRUCT ps;
    HDC hdc = BeginPaint(window, &ps);
    RECT rc, hdr;
    GetClientRect(window, &rc);
    FillRect(hdc, &rc, a.canvas_brush);

    /* Top header banner */
    hdr.left = 0; hdr.top = 0; hdr.right = rc.right; hdr.bottom = 56;
    FillRect(hdc, &hdr, a.header_brush);
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(255, 255, 255));
    HGDIOBJ old_f = SelectObject(hdc, a.heading);
    TextOutW(hdc, 20, 16, L"Aim_Radiant_HCMUS  |  Telemetry & RFID Monitor", 46);
    SelectObject(hdc, a.font_small);
    SetTextColor(hdc, RGB(148, 163, 184));
    TextOutW(hdc, 678, 20, L"EFR32MG21  •  HTU21D  •  RC522  •  SQLite / Supabase", 52);
    SelectObject(hdc, old_f);

    /* Hero KPI cards */
    draw_card(hdc, 18, 68, 300, 108);
    draw_card(hdc, 332, 68, 300, 108);
    draw_card(hdc, 646, 68, 340, 108);

    /* Connection & Config cards */
    draw_card(hdc, 18, 212, 470, 130);
    draw_card(hdc, 502, 212, 484, 130);

    /* Local History card */
    draw_card(hdc, 18, 354, 968, 204);

    /* Cloud Sync card */
    draw_card(hdc, 18, 570, 968, 210);

    EndPaint(window, &ps);
}
static void make_ui(void) {
    SYSTEMTIME now; wchar_t time_text[32];
    a.font = CreateFontW(-15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    a.font_small = CreateFontW(-13, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    a.heading = CreateFontW(-18, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    a.kpi_font = CreateFontW(-34, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    a.mono_font = CreateFontW(-13, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, FIXED_PITCH, L"Consolas");
    a.mono_kpi = CreateFontW(-24, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, FIXED_PITCH, L"Consolas");

    a.canvas_brush = CreateSolidBrush(CLR_CANVAS);
    a.card_brush = CreateSolidBrush(CLR_CARD);
    a.header_brush = CreateSolidBrush(CLR_HEADER);
    a.border_pen = CreatePen(PS_SOLID, 1, CLR_BORDER);

    /* KPI Card 1: Temperature */
    label_f(L"TEMPERATURE  (HTU21D)", 34, 78, 268, 18, a.font_small);
    a.kpi_temp = label_f(L"--.-- \x00B0C", 34, 100, 268, 40, a.kpi_font);
    a.kpi_temp_sub = label_f(L"Status: Waiting for sample", 34, 146, 268, 20, a.font_small);

    /* KPI Card 2: Humidity */
    label_f(L"HUMIDITY  (HTU21D)", 348, 78, 268, 18, a.font_small);
    a.kpi_rh = label_f(L"--.-- %", 348, 100, 268, 40, a.kpi_font);
    a.kpi_rh_sub = label_f(L"Status: Waiting for sample", 348, 146, 268, 20, a.font_small);

    /* KPI Card 3: RFID Card (Latched) */
    label_f(L"RFID CARD  (RC522 - HOLD UNTIL NEW CARD)", 662, 78, 308, 18, a.font_small);
    a.kpi_uid = label_f(L"--", 662, 100, 308, 30, a.mono_kpi);
    a.kpi_uid_type = label_f(L"Tap a 13.56 MHz RFID card", 662, 132, 308, 18, a.font_small);
    a.kpi_uid_sub = label_f(L"Status: Waiting for card", 662, 150, 308, 18, a.font_small);

    /* Identity bar */
    a.identity = label_f(L"No device samples received yet.", 22, 184, 960, 20, a.font_small);

    /* Left Card: Device Connection */
    card_heading(L"Device Connection", 34, 222, 430);
    label(L"COM Port", 34, 258, 74);
    a.port = edit(L"COM23", 110, 254, 102, 30, 0);
    a.connect = button(L"Connect", 222, 253, 114, ID_CONNECT);
    a.disconnect = button(L"Disconnect", 344, 253, 126, ID_DISCONNECT);
    a.serial_status = label_f(L"Disconnected. Click Connect on COM23 (115200 8N1).", 34, 294, 438, 38, a.font_small);

    /* Right Card: Device Configuration */
    card_heading(L"Device Configuration", 518, 222, 440);
    label(L"Sample (ms)", 518, 258, 86);
    a.sample = edit(L"1000", 608, 254, 86, 23, 0);
    label(L"BLE Adv (ms)", 712, 258, 88);
    a.adv = edit(L"500", 804, 254, 86, 23, 0);
    label(L"Filter (0/1)", 518, 298, 86);
    a.filter = edit(L"0", 608, 294, 52, 23, 0);
    label(L"LCD (0/1)", 680, 298, 68);
    a.display = edit(L"1", 752, 294, 52, 23, 0);
    a.send = button(L"Send Config", 822, 293, 146, ID_SEND);

    /* Row 2 Card: Local History */
    card_heading(L"Local History (SQLite WAL)", 34, 364, 400);
    GetSystemTime(&now);
    swprintf(time_text, _countof(time_text), L"%04u-%02u-%02uT00:00:00.000Z", now.wYear, now.wMonth, now.wDay);
    label(L"From UTC", 34, 398, 70);
    a.from = edit(time_text, 108, 394, 218, 24, 0);
    swprintf(time_text, _countof(time_text), L"%04u-%02u-%02uT%02u:%02u:%02u.000Z", now.wYear, now.wMonth, now.wDay, now.wHour, now.wMinute, now.wSecond);
    label(L"To (excl.)", 338, 398, 68);
    a.to = edit(time_text, 408, 394, 218, 24, 0);
    a.query = button(L"Query Local DB", 644, 393, 156, ID_QUERY);
    a.download = button(L"Download Online", 810, 393, 158, ID_DOWNLOAD);
    EnableWindow(a.download, FALSE);
    a.results = control(L"EDIT", L"Use YYYY-MM-DDTHH:MM:SS.mmmZ. Queries read from local SQLite database.",
        WS_TABSTOP | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | ES_AUTOHSCROLL | WS_VSCROLL | WS_HSCROLL,
        34, 430, 934, 114, 0);
    SendMessageW(a.results, WM_SETFONT, (WPARAM)a.mono_font, TRUE);

    /* Row 3 Card: Cloud Sync (Supabase F4) */
    card_heading(L"Cloud Sync (Supabase F4 - Optional)", 34, 580, 440);
    label(L"Project URL", 34, 616, 104);
    a.url = edit(L"", 142, 612, 424, 1023, 0);
    label(L"Email", 584, 616, 68);
    a.email = edit(L"", 654, 612, 314, 255, 0);
    label(L"Publishable Key", 34, 652, 104);
    a.key = edit(L"", 142, 648, 424, 1023, 0);
    label(L"Password", 584, 652, 68);
    a.password = edit(L"", 654, 648, 314, 511, ES_PASSWORD);
    a.online = button(L"Enable Online", 34, 688, 142, ID_ONLINE);
    a.offline = button(L"Go Offline", 186, 688, 118, ID_OFFLINE);
    a.db_status = label_f(L"Opening local database...", 320, 688, 648, 44, a.font_small);
    a.ingest_status = label_f(L"Host DB retry backlog: 0   |   Samples dropped: 0", 34, 744, 934, 22, a.font_small);

    EnableWindow(a.send, FALSE);
    EnableWindow(a.disconnect, FALSE);
}
static LRESULT CALLBACK window_proc(HWND window, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE: {
        wchar_t path[32768]; DWORD n;
        a.window = window;
        make_ui();
        n = GetModuleFileNameW(NULL, path, _countof(path));
        if (n && n < _countof(path)) {
            wchar_t *slash = wcsrchr(path, L'\\');
            if (slash && (size_t)(slash - path) + 12 < _countof(path)) {
                wcscpy(slash + 1, L"samples.db");
                a.db = da_db_open(path);
            }
        }
        if (!a.db) SetWindowTextW(a.db_status, L"Local DB could not open beside the executable. Samples will not be stored.");
        a.serial = da_serial_create(window, a.db);
        if (!a.serial) {
            SetWindowTextW(a.serial_status, L"Serial worker could not start.");
            EnableWindow(a.connect, FALSE);
        }
        SetTimer(window, POLL_TIMER, 500, NULL);
        return 0;
    }
    case WM_PAINT:
        paint_window(window);
        return 0;
    case WM_CTLCOLORSTATIC: {
        HDC hdc = (HDC)wp;
        HWND ctrl = (HWND)lp;
        if (ctrl == a.identity) {
            SetBkColor(hdc, CLR_CANVAS);
            SetTextColor(hdc, CLR_MUTED);
            return (LRESULT)a.canvas_brush;
        }
        if (ctrl == a.results) {
            SetBkColor(hdc, CLR_CARD);
            SetTextColor(hdc, CLR_TEXT);
            return (LRESULT)a.card_brush;
        }
        SetBkColor(hdc, CLR_CARD);
        if (ctrl == a.kpi_temp) SetTextColor(hdc, CLR_TEMP);
        else if (ctrl == a.kpi_rh) SetTextColor(hdc, CLR_RH);
        else if (ctrl == a.kpi_uid) SetTextColor(hdc, CLR_UID);
        else if (ctrl == a.kpi_temp_sub || ctrl == a.kpi_rh_sub || ctrl == a.kpi_uid_sub ||
                 ctrl == a.serial_status || ctrl == a.db_status || ctrl == a.ingest_status)
            SetTextColor(hdc, CLR_MUTED);
        else SetTextColor(hdc, CLR_TEXT);
        return (LRESULT)a.card_brush;
    }
    case DA_WM_SERIAL: {
        da_serial_event *e = (da_serial_event *)lp;
        if (!a.closing) {
            if (e->kind == DA_SERIAL_SAMPLE) show_sample(&e->sample);
            else if (e->kind == DA_SERIAL_NOTE) SetWindowTextW(a.serial_status, e->text);
        }
        da_serial_event_free(a.serial, e);
        return 0;
    }
    case WM_TIMER:
        if (wp == POLL_TIMER && !a.closing) refresh();
        else if (wp == CLOSE_TIMER && a.cleanup && WaitForSingleObject(a.cleanup, 0) == WAIT_OBJECT_0) {
            KillTimer(window, CLOSE_TIMER);
            DestroyWindow(window);
        }
        return 0;
    case WM_COMMAND:
        if (a.closing || HIWORD(wp) != BN_CLICKED) break;
        switch (LOWORD(wp)) {
        case ID_CONNECT: {
            wchar_t port[32];
            GetWindowTextW(a.port, port, _countof(port));
            if (!da_serial_connect(a.serial, port)) error(L"Enter COM followed by a positive port number, or retry if the command queue is full.");
            break;
        }
        case ID_DISCONNECT:
            if (!da_serial_disconnect(a.serial)) error(L"Serial command queue is busy. Retry disconnect.");
            else {
                SetWindowTextW(a.kpi_temp_sub, L"Status: Disconnecting...");
                SetWindowTextW(a.kpi_rh_sub, L"Status: Disconnecting...");
            }
            break;
        case ID_SEND: {
            da_config config; uint32_t filter, display;
            if (!number(a.sample, DA_MIN_SAMPLE_MS, DA_MAX_SAMPLE_MS, &config.sample_ms) ||
                !number(a.adv, DA_MIN_ADV_MS, DA_MAX_ADV_MS, &config.adv_ms) ||
                !number(a.filter, 0, 1, &filter) || !number(a.display, 0, 1, &display)) {
                error(L"Use digits only: sample 500-60000 ms, advertising 100-10000 ms, filter/display 0 or 1.");
                break;
            }
            config.filter = (uint8_t)filter;
            config.display = (uint8_t)display;
            if (!da_serial_configure(a.serial, &config)) error(L"Connect and wait for the current configuration request, then retry.");
            else EnableWindow(a.send, FALSE);
            break;
        }
        case ID_QUERY: {
            char from[25], to[25], *result;
            if (!utc(a.from, from) || !utc(a.to, to) || strcmp(from, to) >= 0) {
                error(L"Enter real UTC dates as YYYY-MM-DDTHH:MM:SS.mmmZ; From must be before exclusive To.");
                break;
            }
            if (!a.db) { error(L"Local database is unavailable."); break; }
            result = (char *)calloc(65536, 1);
            if (!result) { error(L"Not enough memory for query results."); break; }
            if (!da_db_query(a.db, from, to, result, 65536)) SetWindowTextW(a.results, L"Local query failed. Check database status.");
            else { result[65535] = 0; utf8_display(a.results, result); }
            free(result);
            break;
        }
        case ID_DOWNLOAD: {
            char from[25], to[25];
            if (!utc(a.from, from) || !utc(a.to, to) || strcmp(from, to) >= 0) {
                error(L"Enter a nonempty UTC range as YYYY-MM-DDTHH:MM:SS.mmmZ.");
                break;
            }
            if (!a.db || !a.online_requested) { error(L"Click Enable online first; download was not started."); break; }
            if (!da_db_refresh_remote(a.db, from, to)) error(L"Online download was not queued. Check database status and retry.");
            else SetWindowTextW(a.results, L"Online download queued. Watch database status, then click Query Local DB to view the cached rows.");
            break;
        }
        case ID_ONLINE: enable_online(); break;
        case ID_OFFLINE:
            if (a.db) da_db_offline(a.db);
            a.online_requested = FALSE;
            EnableWindow(a.download, FALSE);
            SetWindowTextW(a.password, L"");
            break;
        }
        return 0;
    case WM_CLOSE: begin_close(); return 0;
    case WM_DESTROY:
        KillTimer(window, POLL_TIMER);
        KillTimer(window, CLOSE_TIMER);
        if (!a.closing) {
            da_serial_detach(a.serial);
            drain_serial();
            a.cleanup = CreateThread(NULL, 0, cleanup_thread, NULL, 0, NULL);
            a.closing = TRUE;
        }
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(window, msg, wp, lp);
}
int WINAPI wWinMain(HINSTANCE instance, HINSTANCE previous, PWSTR command_line, int show) {
    WNDCLASSEXW wc = {0}; MSG msg; HWND window; INITCOMMONCONTROLSEX init = {sizeof(init), ICC_STANDARD_CLASSES};
    (void)previous; (void)command_line;
    InitCommonControlsEx(&init);
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = window_proc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.hbrBackground = NULL;
    wc.lpszClassName = L"DoAnSensorHost";
    if (!RegisterClassExW(&wc)) return 1;
    window = CreateWindowExW(WS_EX_CONTROLPARENT, wc.lpszClassName,
        L"Aim_Radiant_HCMUS  |  DoAn2026 Telemetry & RFID Host",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 1020, 835, NULL, NULL, instance, NULL);
    if (!window) return 1;
    ShowWindow(window, show);
    UpdateWindow(window);
    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        if (!IsDialogMessageW(window, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    if (a.cleanup) { WaitForSingleObject(a.cleanup, INFINITE); CloseHandle(a.cleanup); }
    else { da_serial_detach(a.serial); drain_serial(); da_serial_destroy(a.serial); da_db_close(a.db); }
    if (a.font) DeleteObject(a.font);
    if (a.font_small) DeleteObject(a.font_small);
    if (a.heading) DeleteObject(a.heading);
    if (a.kpi_font) DeleteObject(a.kpi_font);
    if (a.mono_font) DeleteObject(a.mono_font);
    if (a.mono_kpi) DeleteObject(a.mono_kpi);
    if (a.canvas_brush) DeleteObject(a.canvas_brush);
    if (a.card_brush) DeleteObject(a.card_brush);
    if (a.header_brush) DeleteObject(a.header_brush);
    if (a.border_pen) DeleteObject(a.border_pen);
    return (int)msg.wParam;
}
#if defined(__GNUC__) && !defined(__MINGW64_VERSION_MAJOR)
int WINAPI WinMain(HINSTANCE instance, HINSTANCE previous, LPSTR command_line, int show) {
    (void)command_line;
    return wWinMain(instance, previous, NULL, show);
}
#endif

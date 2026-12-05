#define _POSIX_C_SOURCE 200809L
#include <dlfcn.h>
#include <inttypes.h>
#include <limits.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "serial_linux.h"
#include "sensor_math.h"

/* Dynamically loaded GTK3 / GObject / GLib C ABI (zero -dev headers required). */
typedef void GtkWidget;
typedef void GtkTextBuffer;
typedef void (*GCallback)(void);
typedef int (*GSourceFunc)(void *);

enum {
    DA_GTK_WINDOW_TOPLEVEL = 0,
    DA_GTK_ORIENTATION_HORIZONTAL = 0,
    DA_GTK_ORIENTATION_VERTICAL = 1,
    DA_GTK_POLICY_AUTOMATIC = 1,
    DA_GTK_SHADOW_IN = 1,
    DA_GTK_ALIGN_START = 1,
    DA_GTK_DIALOG_MODAL = 1,
    DA_GTK_DIALOG_DESTROY_WITH_PARENT = 2,
    DA_GTK_MESSAGE_WARNING = 1,
    DA_GTK_BUTTONS_OK = 1
};

typedef struct {
    void *gtk_so, *gobj_so, *glib_so;
    int (*init_check)(int *, char ***);
    void (*main)(void);
    void (*main_quit)(void);
    GtkWidget *(*window_new)(int);
    void (*window_set_title)(GtkWidget *, const char *);
    void (*window_set_default_size)(GtkWidget *, int, int);
    void (*container_add)(GtkWidget *, GtkWidget *);
    void (*container_set_border_width)(GtkWidget *, unsigned int);
    void (*widget_show_all)(GtkWidget *);
    void (*widget_set_sensitive)(GtkWidget *, int);
    void (*widget_destroy)(GtkWidget *);
    void (*widget_set_size_request)(GtkWidget *, int, int);
    void (*widget_set_hexpand)(GtkWidget *, int);
    void (*widget_set_vexpand)(GtkWidget *, int);
    void (*widget_set_halign)(GtkWidget *, int);
    void (*widget_set_margin_top)(GtkWidget *, int);
    void (*widget_set_margin_bottom)(GtkWidget *, int);
    GtkWidget *(*box_new)(int, int);
    void (*box_pack_start)(GtkWidget *, GtkWidget *, int, int, unsigned int);
    GtkWidget *(*grid_new)(void);
    void (*grid_attach)(GtkWidget *, GtkWidget *, int, int, int, int);
    void (*grid_set_row_spacing)(GtkWidget *, unsigned int);
    void (*grid_set_column_spacing)(GtkWidget *, unsigned int);
    GtkWidget *(*label_new)(const char *);
    void (*label_set_text)(GtkWidget *, const char *);
    void (*label_set_markup)(GtkWidget *, const char *);
    void (*label_set_xalign)(GtkWidget *, float);
    void (*label_set_line_wrap)(GtkWidget *, int);
    void (*label_set_selectable)(GtkWidget *, int);
    GtkWidget *(*entry_new)(void);
    void (*entry_set_text)(GtkWidget *, const char *);
    const char *(*entry_get_text)(GtkWidget *);
    void (*entry_set_max_length)(GtkWidget *, int);
    void (*entry_set_visibility)(GtkWidget *, int);
    void (*entry_set_width_chars)(GtkWidget *, int);
    void (*entry_set_placeholder_text)(GtkWidget *, const char *);
    GtkWidget *(*combo_new_with_entry)(void);
    void (*combo_append_text)(GtkWidget *, const char *);
    void (*combo_remove_all)(GtkWidget *);
    GtkWidget *(*bin_get_child)(GtkWidget *);
    GtkWidget *(*button_new_with_label)(const char *);
    GtkWidget *(*scrolled_window_new)(void *, void *);
    void (*scrolled_window_set_policy)(GtkWidget *, int, int);
    void (*scrolled_window_set_shadow_type)(GtkWidget *, int);
    GtkWidget *(*text_view_new)(void);
    GtkTextBuffer *(*text_view_get_buffer)(GtkWidget *);
    void (*text_view_set_editable)(GtkWidget *, int);
    void (*text_view_set_monospace)(GtkWidget *, int);
    void (*text_view_set_cursor_visible)(GtkWidget *, int);
    void (*text_buffer_set_text)(GtkTextBuffer *, const char *, int);
    GtkWidget *(*separator_new)(int);
    GtkWidget *(*message_dialog_new)(GtkWidget *, int, int, int, const char *, ...);
    int (*dialog_run)(GtkWidget *);
    unsigned long (*signal_connect_data)(void *, const char *, GCallback, void *, void *, int);
    unsigned int (*timeout_add)(unsigned int, GSourceFunc, void *);
    unsigned int (*idle_add)(GSourceFunc, void *);
    int (*source_remove)(unsigned int);
} gtk_api;

static gtk_api g;

static bool load_gtk(void) {
    bool ok = true;
    g.gtk_so = dlopen("libgtk-3.so.0", RTLD_LAZY | RTLD_GLOBAL);
    g.gobj_so = dlopen("libgobject-2.0.so.0", RTLD_LAZY | RTLD_GLOBAL);
    g.glib_so = dlopen("libglib-2.0.so.0", RTLD_LAZY | RTLD_GLOBAL);
    if (!g.gtk_so || !g.gobj_so || !g.glib_so) return false;
#define L(so, field, sym) do { void *p = dlsym(so, sym); if (!p) { fprintf(stderr, "Missing symbol: %s\n", sym); ok = false; } else memcpy(&g.field, &p, sizeof p); } while (0)
    L(g.gtk_so, init_check, "gtk_init_check");
    L(g.gtk_so, main, "gtk_main");
    L(g.gtk_so, main_quit, "gtk_main_quit");
    L(g.gtk_so, window_new, "gtk_window_new");
    L(g.gtk_so, window_set_title, "gtk_window_set_title");
    L(g.gtk_so, window_set_default_size, "gtk_window_set_default_size");
    L(g.gtk_so, container_add, "gtk_container_add");
    L(g.gtk_so, container_set_border_width, "gtk_container_set_border_width");
    L(g.gtk_so, widget_show_all, "gtk_widget_show_all");
    L(g.gtk_so, widget_set_sensitive, "gtk_widget_set_sensitive");
    L(g.gtk_so, widget_destroy, "gtk_widget_destroy");
    L(g.gtk_so, widget_set_size_request, "gtk_widget_set_size_request");
    L(g.gtk_so, widget_set_hexpand, "gtk_widget_set_hexpand");
    L(g.gtk_so, widget_set_vexpand, "gtk_widget_set_vexpand");
    L(g.gtk_so, widget_set_halign, "gtk_widget_set_halign");
    L(g.gtk_so, widget_set_margin_top, "gtk_widget_set_margin_top");
    L(g.gtk_so, widget_set_margin_bottom, "gtk_widget_set_margin_bottom");
    L(g.gtk_so, box_new, "gtk_box_new");
    L(g.gtk_so, box_pack_start, "gtk_box_pack_start");
    L(g.gtk_so, grid_new, "gtk_grid_new");
    L(g.gtk_so, grid_attach, "gtk_grid_attach");
    L(g.gtk_so, grid_set_row_spacing, "gtk_grid_set_row_spacing");
    L(g.gtk_so, grid_set_column_spacing, "gtk_grid_set_column_spacing");
    L(g.gtk_so, label_new, "gtk_label_new");
    L(g.gtk_so, label_set_text, "gtk_label_set_text");
    L(g.gtk_so, label_set_markup, "gtk_label_set_markup");
    L(g.gtk_so, label_set_xalign, "gtk_label_set_xalign");
    L(g.gtk_so, label_set_line_wrap, "gtk_label_set_line_wrap");
    L(g.gtk_so, label_set_selectable, "gtk_label_set_selectable");
    L(g.gtk_so, entry_new, "gtk_entry_new");
    L(g.gtk_so, entry_set_text, "gtk_entry_set_text");
    L(g.gtk_so, entry_get_text, "gtk_entry_get_text");
    L(g.gtk_so, entry_set_max_length, "gtk_entry_set_max_length");
    L(g.gtk_so, entry_set_visibility, "gtk_entry_set_visibility");
    L(g.gtk_so, entry_set_width_chars, "gtk_entry_set_width_chars");
    L(g.gtk_so, entry_set_placeholder_text, "gtk_entry_set_placeholder_text");
    L(g.gtk_so, combo_new_with_entry, "gtk_combo_box_text_new_with_entry");
    L(g.gtk_so, combo_append_text, "gtk_combo_box_text_append_text");
    L(g.gtk_so, combo_remove_all, "gtk_combo_box_text_remove_all");
    L(g.gtk_so, bin_get_child, "gtk_bin_get_child");
    L(g.gtk_so, button_new_with_label, "gtk_button_new_with_label");
    L(g.gtk_so, scrolled_window_new, "gtk_scrolled_window_new");
    L(g.gtk_so, scrolled_window_set_policy, "gtk_scrolled_window_set_policy");
    L(g.gtk_so, scrolled_window_set_shadow_type, "gtk_scrolled_window_set_shadow_type");
    L(g.gtk_so, text_view_new, "gtk_text_view_new");
    L(g.gtk_so, text_view_get_buffer, "gtk_text_view_get_buffer");
    L(g.gtk_so, text_view_set_editable, "gtk_text_view_set_editable");
    L(g.gtk_so, text_view_set_monospace, "gtk_text_view_set_monospace");
    L(g.gtk_so, text_view_set_cursor_visible, "gtk_text_view_set_cursor_visible");
    L(g.gtk_so, text_buffer_set_text, "gtk_text_buffer_set_text");
    L(g.gtk_so, separator_new, "gtk_separator_new");
    L(g.gtk_so, message_dialog_new, "gtk_message_dialog_new");
    L(g.gtk_so, dialog_run, "gtk_dialog_run");
    L(g.gobj_so, signal_connect_data, "g_signal_connect_data");
    L(g.glib_so, timeout_add, "g_timeout_add");
    L(g.glib_so, idle_add, "g_idle_add");
    L(g.glib_so, source_remove, "g_source_remove");
#undef L
    return ok;
}

static void clear_secret(void *p, size_t n) {
    volatile unsigned char *bytes = (volatile unsigned char *)p;
    while (n--) *bytes++ = 0;
}

typedef struct {
    GtkWidget *window, *port_combo, *port_entry, *refresh_ports, *connect, *disconnect;
    GtkWidget *sample, *adv, *filter, *display, *send;
    GtkWidget *serial_status, *sht, *rc522, *identity;
    GtkWidget *from, *to, *query, *download, *results_view;
    GtkWidget *url, *key, *email, *password, *online, *offline, *db_status, *ingest_status;
    da_db *db;
    da_serial *serial;
    pthread_t cleanup_thread;
    bool cleanup_started;
    atomic_int cleanup_done;
    bool closing, online_requested, was_connected;
    unsigned config_revision;
    unsigned int poll_timer, close_timer;
} app;

static app a;

static void connect_sig(void *obj, const char *sig, GCallback cb, void *data) {
    g.signal_connect_data(obj, sig, cb, data, NULL, 0);
}

static void show_warning(const char *text) {
    GtkWidget *dlg = g.message_dialog_new(
        a.window, DA_GTK_DIALOG_MODAL | DA_GTK_DIALOG_DESTROY_WITH_PARENT,
        DA_GTK_MESSAGE_WARNING, DA_GTK_BUTTONS_OK, "%s", text);
    g.window_set_title(dlg, "Check input");
    g.dialog_run(dlg);
    g.widget_destroy(dlg);
}

static void set_results_text(const char *text) {
    GtkTextBuffer *buf = g.text_view_get_buffer(a.results_view);
    g.text_buffer_set_text(buf, text ? text : "", -1);
}

static GtkWidget *make_section(GtkWidget *parent, const char *title, bool sep) {
    GtkWidget *lbl;
    char markup[160];
    if (sep) {
        GtkWidget *s = g.separator_new(DA_GTK_ORIENTATION_HORIZONTAL);
        g.widget_set_margin_top(s, 6);
        g.widget_set_margin_bottom(s, 2);
        g.box_pack_start(parent, s, 0, 0, 0);
    }
    lbl = g.label_new(NULL);
    snprintf(markup, sizeof markup, "<span weight='bold' size='large'>%s</span>", title);
    g.label_set_markup(lbl, markup);
    g.label_set_xalign(lbl, 0.0f);
    g.box_pack_start(parent, lbl, 0, 0, 2);
    return lbl;
}

static GtkWidget *make_label(const char *text) {
    GtkWidget *lbl = g.label_new(text);
    g.label_set_xalign(lbl, 0.0f);
    return lbl;
}

static GtkWidget *make_entry(const char *text, int max_len, int width_chars, bool secret) {
    GtkWidget *e = g.entry_new();
    g.entry_set_max_length(e, max_len);
    if (width_chars > 0) g.entry_set_width_chars(e, width_chars);
    if (text && *text) g.entry_set_text(e, text);
    if (secret) g.entry_set_visibility(e, 0);
    return e;
}

static bool parse_number(GtkWidget *entry, uint32_t min, uint32_t max, uint32_t *out) {
    const char *text = g.entry_get_text(entry);
    uint32_t n = 0;
    if (!text || !*text || strlen(text) >= 24) return false;
    for (size_t i = 0; text[i]; ++i) {
        unsigned digit;
        if (text[i] < '0' || text[i] > '9') return false;
        digit = (unsigned)(text[i] - '0');
        if (n > max / 10u || (n == max / 10u && digit > max % 10u)) return false;
        n = n * 10u + digit;
    }
    if (n < min) return false;
    *out = n;
    return true;
}

static void set_number(GtkWidget *entry, uint32_t n) {
    char buf[24];
    snprintf(buf, sizeof buf, "%u", (unsigned)n);
    g.entry_set_text(entry, buf);
}

static void apply_config(const da_config *c) {
    set_number(a.sample, c->sample_ms);
    set_number(a.adv, c->adv_ms);
    set_number(a.filter, c->filter);
    set_number(a.display, c->display);
}

static const char *sensor_status_str(uint8_t s) {
    switch (s) {
    case DA_SENSOR_OK: return "OK";
    case DA_SENSOR_TIMEOUT: return "Timeout";
    case DA_SENSOR_CHECKSUM: return "Checksum error";
    case DA_SENSOR_BUS_ERROR: return "Bus error";
    case DA_SENSOR_PENDING: return "Pending";
    case DA_SENSOR_DISABLED: return "Disabled";
    case DA_RFID_NO_CARD: return "No card";
    default: return "Unknown status";
    }
}

static void show_sample(const da_sample *s) {
    char text[256];
    if (s->sht_status == DA_SENSOR_OK) {
        snprintf(text, sizeof text, "HTU21D   Temperature %.2f C    RH %.2f %%    Status: %s",
                 s->sht_temp / 100.0, s->sht_rh / 100.0, sensor_status_str(s->sht_status));
    } else {
        snprintf(text, sizeof text, "HTU21D   Temperature --    RH --    Status: %s",
                 sensor_status_str(s->sht_status));
    }
    g.label_set_text(a.sht, text);

    if (s->rfid_status == DA_SENSOR_OK && s->rfid_uid_len > 0 && s->rfid_uid_len <= DA_RFID_MAX_UID) {
        char uid_s[40] = {0};
        size_t pos = 0;
        for (uint8_t i = 0; i < s->rfid_uid_len && pos + 4 < sizeof uid_s; ++i) {
            pos += (size_t)snprintf(uid_s + pos, sizeof uid_s - pos, i ? ":%02X" : "%02X", s->rfid_uid[i]);
        }
        snprintf(text, sizeof text, "RC522    UID: %s    SAK: 0x%02X (%s)    Status: OK",
                 uid_s, s->rfid_sak, da_rc522_card_type(s->rfid_sak));
    } else {
        snprintf(text, sizeof text, "RC522    UID: %s    Status: %s",
                 s->rfid_status == DA_RFID_NO_CARD ? "(No card)" : "--",
                 sensor_status_str(s->rfid_status));
    }
    g.label_set_text(a.rc522, text);

    snprintf(text, sizeof text,
             "Device %016" PRIX64 "    Session %" PRIu32 "    Sample %" PRIu32
             "    Uptime %" PRIu32 " ms    Flags 0x%02X",
             s->device_id, s->session, s->sequence, s->uptime_ms, (unsigned)s->flags);
    g.label_set_text(a.identity, text);
}

static bool parse_utc(GtkWidget *entry, char out[25]) {
    static const int mdays[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    const char *text = g.entry_get_text(entry);
    int y, m, d, H, M, S, maxd;
    if (!text || strlen(text) != 24) return false;
    for (int i = 0; i < 24; ++i) {
        char expected = i == 4 || i == 7 ? '-' : i == 10 ? 'T' : i == 13 || i == 16 ? ':' : i == 19 ? '.' : i == 23 ? 'Z' : 0;
        if (expected ? text[i] != expected : text[i] < '0' || text[i] > '9') return false;
        out[i] = text[i];
    }
    out[24] = 0;
    y = atoi(out); m = atoi(out + 5); d = atoi(out + 8);
    H = atoi(out + 11); M = atoi(out + 14); S = atoi(out + 17);
    if (y < 1601 || m < 1 || m > 12 || H > 23 || M > 59 || S > 59) return false;
    maxd = mdays[m - 1] + (m == 2 && ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0) ? 1 : 0);
    return d >= 1 && d <= maxd;
}

static void populate_ports(void) {
    char ports[32][64];
    char prev[128] = {0};
    const char *cur = g.entry_get_text(a.port_entry);
    size_t n;
    if (cur) snprintf(prev, sizeof prev, "%s", cur);
    g.combo_remove_all(a.port_combo);
    n = da_serial_list_ports(ports, 32);
    for (size_t i = 0; i < n; ++i) {
        g.combo_append_text(a.port_combo, ports[i]);
    }
    if (prev[0]) {
        g.entry_set_text(a.port_entry, prev);
    } else if (n > 0) {
        g.entry_set_text(a.port_entry, ports[0]);
    }
}

typedef struct { da_serial *serial; da_serial_event *event; } idle_event;

static int on_serial_event_idle(void *data) {
    idle_event *ie = (idle_event *)data;
    if (!a.closing) {
        if (ie->event->kind == DA_SERIAL_SAMPLE) {
            show_sample(&ie->event->sample);
        } else if (ie->event->kind == DA_SERIAL_NOTE) {
            g.label_set_text(a.serial_status, ie->event->text);
        }
    }
    da_serial_event_free(ie->serial, ie->event);
    free(ie);
    return 0; /* G_SOURCE_REMOVE */
}

static void serial_event_callback(da_serial_event *event, void *user_data) {
    idle_event *ie = (idle_event *)malloc(sizeof *ie);
    (void)user_data;
    if (!ie) {
        da_serial_event_free(a.serial, event);
        return;
    }
    ie->serial = a.serial;
    ie->event = event;
    g.idle_add(on_serial_event_idle, ie);
}

static int on_poll_timer(void *unused) {
    da_serial_state state;
    char status[2048] = {0};
    (void)unused;
    if (a.closing) return 0;
    if (da_serial_state_get(a.serial, &state)) {
        char ingest[192];
        snprintf(ingest, sizeof ingest, "Host DB retry backlog: %u; samples dropped: %lu%s",
                 state.db_backlog, state.db_dropped,
                 state.db_dropped ? ". Some samples could not be retained." : "");
        g.label_set_text(a.ingest_status, ingest);
        g.label_set_text(a.serial_status, state.status);
        if (a.was_connected && !state.connected) {
            g.label_set_text(a.sht, "HTU21D   Temperature --    RH --    Status: disconnected");
            g.label_set_text(a.rc522, "RC522    UID: --    Status: disconnected");
            g.label_set_text(a.identity, "No live device connection. Reconnect manually.");
        }
        a.was_connected = state.connected;
        g.widget_set_sensitive(a.connect, !state.connected);
        g.widget_set_sensitive(a.disconnect, state.connected);
        g.widget_set_sensitive(a.send, state.connected && !state.pending);
        if (state.config_revision != a.config_revision) {
            apply_config(&state.config);
            a.config_revision = state.config_revision;
        }
    }
    if (a.db) {
        da_db_status(a.db, status, sizeof status);
        status[sizeof status - 1] = 0;
        g.label_set_text(a.db_status, status);
    }
    return 1; /* G_SOURCE_CONTINUE */
}

static void on_refresh_ports_clicked(GtkWidget *w, void *unused) {
    (void)w; (void)unused;
    if (!a.closing) populate_ports();
}

static void on_connect_clicked(GtkWidget *w, void *unused) {
    const char *port;
    (void)w; (void)unused;
    if (a.closing) return;
    port = g.entry_get_text(a.port_entry);
    if (!da_serial_connect(a.serial, port)) {
        show_warning("Enter a valid Linux serial device path (e.g. /dev/ttyACM0 or /dev/ttyUSB0), or retry if the command queue is full.");
    }
}

static void on_disconnect_clicked(GtkWidget *w, void *unused) {
    (void)w; (void)unused;
    if (a.closing) return;
    if (!da_serial_disconnect(a.serial)) {
        show_warning("Serial command queue is busy. Retry disconnect.");
    } else {
        g.label_set_text(a.sht, "HTU21D   No live sample (disconnect requested).");
        g.label_set_text(a.rc522, "RC522    No live sample (disconnect requested).");
    }
}

static void on_send_clicked(GtkWidget *w, void *unused) {
    da_config config;
    uint32_t filter, display;
    (void)w; (void)unused;
    if (a.closing) return;
    if (!parse_number(a.sample, DA_MIN_SAMPLE_MS, DA_MAX_SAMPLE_MS, &config.sample_ms) ||
        !parse_number(a.adv, DA_MIN_ADV_MS, DA_MAX_ADV_MS, &config.adv_ms) ||
        !parse_number(a.filter, 0, 1, &filter) ||
        !parse_number(a.display, 0, 1, &display)) {
        show_warning("Use digits only: sample 500-60000 ms, advertising 100-10000 ms, filter/display 0 or 1.");
        return;
    }
    config.filter = (uint8_t)filter;
    config.display = (uint8_t)display;
    if (!da_serial_configure(a.serial, &config)) {
        show_warning("Connect and wait for the current configuration request, then retry.");
    } else {
        g.widget_set_sensitive(a.send, 0);
    }
}

static void on_query_clicked(GtkWidget *w, void *unused) {
    char from[25], to[25], *result;
    (void)w; (void)unused;
    if (a.closing) return;
    if (!parse_utc(a.from, from) || !parse_utc(a.to, to) || strcmp(from, to) >= 0) {
        show_warning("Enter real UTC dates as YYYY-MM-DDTHH:MM:SS.mmmZ; From must be before exclusive To.");
        return;
    }
    if (!a.db) { show_warning("Local database is unavailable."); return; }
    result = (char *)calloc(65536, 1);
    if (!result) { show_warning("Not enough memory for query results."); return; }
    if (!da_db_query(a.db, from, to, result, 65536)) {
        set_results_text("Local query failed. Check database status.");
    } else {
        result[65535] = 0;
        set_results_text(result);
    }
    free(result);
}

static void on_download_clicked(GtkWidget *w, void *unused) {
    char from[25], to[25];
    (void)w; (void)unused;
    if (a.closing) return;
    if (!parse_utc(a.from, from) || !parse_utc(a.to, to) || strcmp(from, to) >= 0) {
        show_warning("Enter a nonempty UTC range as YYYY-MM-DDTHH:MM:SS.mmmZ.");
        return;
    }
    if (!a.db || !a.online_requested) {
        show_warning("Click Enable online first; download was not started.");
        return;
    }
    if (!da_db_refresh_remote(a.db, from, to)) {
        show_warning("Online download was not queued. Check database status and retry.");
    } else {
        set_results_text("Online download queued. Watch database status, then click Query local DB to view the cached rows.");
    }
}

static void on_online_clicked(GtkWidget *w, void *unused) {
    char url[1024] = {0}, key[2048] = {0}, email[1024] = {0}, password[2048] = {0};
    const char *u_txt, *k_txt, *e_txt, *p_txt;
    bool accepted = false;
    (void)w; (void)unused;
    if (a.closing) return;
    u_txt = g.entry_get_text(a.url);
    k_txt = g.entry_get_text(a.key);
    e_txt = g.entry_get_text(a.email);
    p_txt = g.entry_get_text(a.password);
    if (!a.db) { show_warning("Local database is unavailable; online mode was not enabled."); goto done; }
    if (!u_txt || strncmp(u_txt, "https://", 8) != 0 || !u_txt[8] || strlen(u_txt) >= sizeof url) {
        show_warning("Enter an HTTPS project URL.");
        goto done;
    }
    if (!k_txt || !*k_txt || strlen(k_txt) >= sizeof key ||
        !e_txt || !*e_txt || strlen(e_txt) >= sizeof email ||
        !p_txt || !*p_txt || strlen(p_txt) >= sizeof password) {
        show_warning("Enter a publishable key, email and password within the field limits.");
        goto done;
    }
    snprintf(url, sizeof url, "%s", u_txt);
    snprintf(key, sizeof key, "%s", k_txt);
    snprintf(email, sizeof email, "%s", e_txt);
    snprintf(password, sizeof password, "%s", p_txt);
    accepted = da_db_online(a.db, url, key, email, password);
    if (!accepted) {
        show_warning("Online request was not queued. Use a publishable or legacy anon key, never a service-role/secret key, and check database status.");
    } else {
        a.online_requested = true;
        g.widget_set_sensitive(a.download, 1);
    }
done:
    g.entry_set_text(a.password, "");
    clear_secret(password, sizeof password);
    clear_secret(key, sizeof key);
    clear_secret(email, sizeof email);
}

static void on_offline_clicked(GtkWidget *w, void *unused) {
    (void)w; (void)unused;
    if (a.closing) return;
    if (a.db) da_db_offline(a.db);
    a.online_requested = false;
    g.widget_set_sensitive(a.download, 0);
    g.entry_set_text(a.password, "");
}

static void *cleanup_worker(void *unused) {
    (void)unused;
    da_serial_destroy(a.serial);
    a.serial = NULL;
    da_db_close(a.db);
    a.db = NULL;
    atomic_store(&a.cleanup_done, 1);
    return NULL;
}

static int on_close_timer(void *unused) {
    (void)unused;
    if (atomic_load(&a.cleanup_done)) {
        a.close_timer = 0;
        g.widget_destroy(a.window);
        g.main_quit();
        return 0;
    }
    return 1;
}

static int on_delete_event(GtkWidget *w, void *event, void *unused) {
    (void)w; (void)event; (void)unused;
    if (a.closing) return 1;
    a.closing = true;
    if (a.poll_timer) { g.source_remove(a.poll_timer); a.poll_timer = 0; }
    da_serial_detach(a.serial);
    g.label_set_text(a.serial_status, "Closing workers safely...");
    g.widget_set_sensitive(a.window, 0);
    atomic_store(&a.cleanup_done, 0);
    if (pthread_create(&a.cleanup_thread, NULL, cleanup_worker, NULL) == 0) {
        a.cleanup_started = true;
        a.close_timer = g.timeout_add(50, on_close_timer, NULL);
        return 1; /* Defer destroy until cleanup finishes */
    }
    /* Fallback if thread creation failed: synchronous safe shutdown. */
    da_serial_destroy(a.serial); a.serial = NULL;
    da_db_close(a.db); a.db = NULL;
    g.main_quit();
    return 0;
}

static void build_ui(void) {
    GtkWidget *root, *row, *grid, *scroll;
    time_t now_t;
    struct tm tm;
    char time_from[32], time_to[32];

    a.window = g.window_new(DA_GTK_WINDOW_TOPLEVEL);
    g.window_set_title(a.window, "Sensor host | Local acquisition (Linux)");
    g.window_set_default_size(a.window, 980, 780);
    g.container_set_border_width(a.window, 14);
    connect_sig(a.window, "delete-event", (GCallback)on_delete_event, NULL);

    root = g.box_new(DA_GTK_ORIENTATION_VERTICAL, 6);
    g.container_add(a.window, root);

    /* 1. Device connection */
    make_section(root, "Device connection", false);
    row = g.box_new(DA_GTK_ORIENTATION_HORIZONTAL, 8);
    g.box_pack_start(root, row, 0, 0, 0);
    g.box_pack_start(row, make_label("Serial port"), 0, 0, 0);
    a.port_combo = g.combo_new_with_entry();
    a.port_entry = g.bin_get_child(a.port_combo);
    g.entry_set_max_length(a.port_entry, 120);
    g.entry_set_width_chars(a.port_entry, 20);
    g.entry_set_placeholder_text(a.port_entry, "/dev/ttyACM0");
    g.box_pack_start(row, a.port_combo, 0, 0, 0);
    a.refresh_ports = g.button_new_with_label("Scan");
    a.connect = g.button_new_with_label("Connect");
    a.disconnect = g.button_new_with_label("Disconnect");
    g.box_pack_start(row, a.refresh_ports, 0, 0, 0);
    g.box_pack_start(row, a.connect, 0, 0, 0);
    g.box_pack_start(row, a.disconnect, 0, 0, 0);
    g.box_pack_start(row, make_label("115200 baud, 8N1 (e.g. /dev/ttyACM0 or /dev/ttyUSB0)"), 1, 1, 4);
    a.serial_status = make_label("Disconnected. Select or enter a serial port to begin.");
    g.box_pack_start(root, a.serial_status, 0, 0, 0);

    /* 2. Device configuration */
    make_section(root, "Device configuration", true);
    grid = g.grid_new();
    g.grid_set_row_spacing(grid, 6);
    g.grid_set_column_spacing(grid, 10);
    g.box_pack_start(root, grid, 0, 0, 0);
    a.sample = make_entry("1000", 23, 10, false);
    a.adv = make_entry("1000", 23, 10, false);
    a.filter = make_entry("0", 23, 6, false);
    a.display = make_entry("1", 23, 6, false);
    a.send = g.button_new_with_label("Send config");
    g.grid_attach(grid, make_label("Sample ms (500-60000)"), 0, 0, 1, 1);
    g.grid_attach(grid, a.sample, 1, 0, 1, 1);
    g.grid_attach(grid, make_label("Advertising ms (100-10000)"), 2, 0, 1, 1);
    g.grid_attach(grid, a.adv, 3, 0, 1, 1);
    g.grid_attach(grid, make_label("Filter (0/1)"), 0, 1, 1, 1);
    g.grid_attach(grid, a.filter, 1, 1, 1, 1);
    g.grid_attach(grid, make_label("Display (0/1)"), 2, 1, 1, 1);
    g.grid_attach(grid, a.display, 3, 1, 1, 1);
    g.grid_attach(grid, a.send, 4, 1, 1, 1);
    g.grid_attach(grid, make_label("Configuration is read from the device on every connection."), 5, 1, 1, 1);

    /* 3. Sensor readings */
    make_section(root, "Sensor readings", true);
    a.sht = make_label("HTU21D   Temperature --    RH --    Status: no sample");
    a.rc522 = make_label("RC522    UID: --    Status: no sample");
    a.identity = make_label("No device samples received.");
    g.label_set_selectable(a.sht, 1);
    g.label_set_selectable(a.rc522, 1);
    g.label_set_selectable(a.identity, 1);
    g.box_pack_start(root, a.sht, 0, 0, 0);
    g.box_pack_start(root, a.rc522, 0, 0, 0);
    g.box_pack_start(root, a.identity, 0, 0, 0);

    /* 4. Local history */
    make_section(root, "Local history", true);
    now_t = time(NULL);
    gmtime_r(&now_t, &tm);
    snprintf(time_from, sizeof time_from, "%04u-%02u-%02uT00:00:00.000Z",
             (unsigned)(tm.tm_year + 1900) % 10000u, (unsigned)(tm.tm_mon + 1) % 100u,
             (unsigned)tm.tm_mday % 100u);
    snprintf(time_to, sizeof time_to, "%04u-%02u-%02uT%02u:%02u:%02u.000Z",
             (unsigned)(tm.tm_year + 1900) % 10000u, (unsigned)(tm.tm_mon + 1) % 100u,
             (unsigned)tm.tm_mday % 100u, (unsigned)tm.tm_hour % 100u,
             (unsigned)tm.tm_min % 100u, (unsigned)tm.tm_sec % 100u);
    row = g.box_new(DA_GTK_ORIENTATION_HORIZONTAL, 8);
    g.box_pack_start(root, row, 0, 0, 0);
    g.box_pack_start(row, make_label("From UTC"), 0, 0, 0);
    a.from = make_entry(time_from, 24, 24, false);
    g.box_pack_start(row, a.from, 0, 0, 0);
    g.box_pack_start(row, make_label("To (excl.)"), 0, 0, 0);
    a.to = make_entry(time_to, 24, 24, false);
    g.box_pack_start(row, a.to, 0, 0, 0);
    a.query = g.button_new_with_label("Query local DB");
    a.download = g.button_new_with_label("Download online");
    g.box_pack_start(row, a.query, 0, 0, 0);
    g.box_pack_start(row, a.download, 0, 0, 0);

    scroll = g.scrolled_window_new(NULL, NULL);
    g.scrolled_window_set_policy(scroll, DA_GTK_POLICY_AUTOMATIC, DA_GTK_POLICY_AUTOMATIC);
    g.scrolled_window_set_shadow_type(scroll, DA_GTK_SHADOW_IN);
    g.widget_set_size_request(scroll, -1, 150);
    a.results_view = g.text_view_new();
    g.text_view_set_editable(a.results_view, 0);
    g.text_view_set_monospace(a.results_view, 1);
    g.text_view_set_cursor_visible(a.results_view, 0);
    set_results_text("Use YYYY-MM-DDTHH:MM:SS.mmmZ. Queries use only the local database.");
    g.container_add(scroll, a.results_view);
    g.box_pack_start(root, scroll, 1, 1, 2);

    /* 5. Optional online upload */
    make_section(root, "Optional online upload", true);
    g.box_pack_start(root, make_label("Off until you click Enable online. Your click permits uploading stored samples."), 0, 0, 0);
    grid = g.grid_new();
    g.grid_set_row_spacing(grid, 6);
    g.grid_set_column_spacing(grid, 10);
    g.box_pack_start(root, grid, 0, 0, 0);
    a.url = make_entry("", 1023, 38, false);
    a.email = make_entry("", 255, 28, false);
    a.key = make_entry("", 1023, 38, false);
    a.password = make_entry("", 511, 28, true);
    g.entry_set_placeholder_text(a.url, "https://<project-ref>.supabase.co");
    g.entry_set_placeholder_text(a.key, "sb_publishable_... or legacy anon JWT");
    g.widget_set_hexpand(a.url, 1);
    g.widget_set_hexpand(a.key, 1);
    g.widget_set_hexpand(a.email, 1);
    g.widget_set_hexpand(a.password, 1);
    g.grid_attach(grid, make_label("Project HTTPS URL"), 0, 0, 1, 1);
    g.grid_attach(grid, a.url, 1, 0, 1, 1);
    g.grid_attach(grid, make_label("Email"), 2, 0, 1, 1);
    g.grid_attach(grid, a.email, 3, 0, 1, 1);
    g.grid_attach(grid, make_label("Publishable key"), 0, 1, 1, 1);
    g.grid_attach(grid, a.key, 1, 1, 1, 1);
    g.grid_attach(grid, make_label("Password"), 2, 1, 1, 1);
    g.grid_attach(grid, a.password, 3, 1, 1, 1);

    g.box_pack_start(root, make_label("Publishable / anon key is public, not secret. No service-role keys. Password is cleared; tokens are never logged."), 0, 0, 0);

    row = g.box_new(DA_GTK_ORIENTATION_HORIZONTAL, 8);
    g.box_pack_start(root, row, 0, 0, 2);
    a.online = g.button_new_with_label("Enable online");
    a.offline = g.button_new_with_label("Go offline");
    a.db_status = make_label("Opening local database...");
    g.label_set_line_wrap(a.db_status, 1);
    g.box_pack_start(row, a.online, 0, 0, 0);
    g.box_pack_start(row, a.offline, 0, 0, 0);
    g.box_pack_start(row, a.db_status, 1, 1, 6);

    a.ingest_status = make_label("Host DB retry backlog: 0; samples dropped: 0");
    g.box_pack_start(root, a.ingest_status, 0, 0, 0);

    /* Initial button states */
    g.widget_set_sensitive(a.send, 0);
    g.widget_set_sensitive(a.disconnect, 0);
    g.widget_set_sensitive(a.download, 0);

    /* Wire signals */
    connect_sig(a.refresh_ports, "clicked", (GCallback)on_refresh_ports_clicked, NULL);
    connect_sig(a.connect, "clicked", (GCallback)on_connect_clicked, NULL);
    connect_sig(a.disconnect, "clicked", (GCallback)on_disconnect_clicked, NULL);
    connect_sig(a.send, "clicked", (GCallback)on_send_clicked, NULL);
    connect_sig(a.query, "clicked", (GCallback)on_query_clicked, NULL);
    connect_sig(a.download, "clicked", (GCallback)on_download_clicked, NULL);
    connect_sig(a.online, "clicked", (GCallback)on_online_clicked, NULL);
    connect_sig(a.offline, "clicked", (GCallback)on_offline_clicked, NULL);

    populate_ports();
}

static void resolve_db_path(char out[PATH_MAX]) {
    char exe[PATH_MAX];
    ssize_t n = readlink("/proc/self/exe", exe, sizeof exe - 1);
    if (n > 0) {
        char *slash;
        exe[n] = 0;
        slash = strrchr(exe, '/');
        if (slash && (size_t)(slash - exe) + 12 < PATH_MAX) {
            size_t dir_len = (size_t)(slash - exe) + 1;
            memcpy(out, exe, dir_len);
            memcpy(out + dir_len, "samples.db", 11);
            return;
        }
    }
    snprintf(out, PATH_MAX, "samples.db");
}

int main(int argc, char **argv) {
    char db_path[PATH_MAX];

    if (!load_gtk()) {
        fprintf(stderr, "Error: GTK3 runtime library (libgtk-3.so.0) could not be loaded.\n"
                        "Install libgtk-3-0 (Debian/Ubuntu) or gtk3 (Fedora/Arch).\n");
        return 1;
    }
    if (!g.init_check(&argc, &argv)) {
        fprintf(stderr, "Error: Cannot open GUI display (check DISPLAY or WAYLAND_DISPLAY).\n");
        return 1;
    }

    build_ui();

    resolve_db_path(db_path);
    a.db = da_db_open(db_path);
    if (!a.db) {
        g.label_set_text(a.db_status, "Local DB could not open beside the executable (check libsqlite3.so.0 and permissions).");
    }

    a.serial = da_serial_create(serial_event_callback, NULL, a.db);
    if (!a.serial) {
        g.label_set_text(a.serial_status, "Serial worker could not start.");
        g.widget_set_sensitive(a.connect, 0);
    }

    a.poll_timer = g.timeout_add(500, on_poll_timer, NULL);
    g.widget_show_all(a.window);
    g.main();

    if (a.cleanup_started) {
        pthread_join(a.cleanup_thread, NULL);
    } else {
        da_serial_detach(a.serial);
        da_serial_destroy(a.serial);
        da_db_close(a.db);
    }
    return 0;
}

#define _POSIX_C_SOURCE 200809L
#include "db_worker_linux.h"

#include <dlfcn.h>
#include <errno.h>
#include <inttypes.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static void secure_zero(void *memory, size_t size) {
    volatile unsigned char *p = (volatile unsigned char *)memory;
    while (size--) *p++ = 0;
}

static uint64_t tick_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000ULL + (uint64_t)(ts.tv_nsec / 1000000L);
}

/* Dynamically loaded libsqlite3.so.0 C ABI (no -dev package required). */
typedef struct sqlite3 sqlite3;
typedef struct sqlite3_stmt sqlite3_stmt;
typedef int64_t sqlite3_int64;
#define SQL_OK 0
#define SQL_ROW 100
#define SQL_DONE 101
#define SQL_TRANSIENT ((void (*)(void *))-1)

typedef struct {
    int (*open)(const char *, sqlite3 **);
    int (*close)(sqlite3 *);
    int (*exec)(sqlite3 *, const char *, int (*)(void *, int, char **, char **), void *, char **);
    int (*prepare)(sqlite3 *, const char *, int, sqlite3_stmt **, const char **);
    int (*step)(sqlite3_stmt *);
    int (*finalize)(sqlite3_stmt *);
    int (*text)(sqlite3_stmt *, int, const char *, int, void (*)(void *));
    int (*integer)(sqlite3_stmt *, int, int);
    int (*int64)(sqlite3_stmt *, int, sqlite3_int64);
    const unsigned char *(*column_text)(sqlite3_stmt *, int);
    sqlite3_int64 (*column_int64)(sqlite3_stmt *, int);
    int (*busy)(sqlite3 *, int);
} sql_api;

/* Dynamically loaded libcurl.so.4 C ABI (verified stable option IDs). */
typedef void CURL;
typedef struct curl_slist curl_slist;
#define DA_CURL_GLOBAL_DEFAULT 3L
#define DA_CURLOPT_WRITEDATA 10001
#define DA_CURLOPT_URL 10002
#define DA_CURLOPT_POSTFIELDS 10015
#define DA_CURLOPT_USERAGENT 10018
#define DA_CURLOPT_HTTPHEADER 10023
#define DA_CURLOPT_NOPROGRESS 43
#define DA_CURLOPT_FOLLOWLOCATION 52
#define DA_CURLOPT_POSTFIELDSIZE 60
#define DA_CURLOPT_SSL_VERIFYPEER 64
#define DA_CURLOPT_SSL_VERIFYHOST 81
#define DA_CURLOPT_NOSIGNAL 99
#define DA_CURLOPT_TIMEOUT_MS 155
#define DA_CURLOPT_CONNECTTIMEOUT_MS 156
#define DA_CURLOPT_XFERINFODATA 10057
#define DA_CURLOPT_WRITEFUNCTION 20011
#define DA_CURLOPT_XFERINFOFUNCTION 20219
#define DA_CURLOPT_PROTOCOLS_STR 10318
#define DA_CURLOPT_REDIR_PROTOCOLS_STR 10319
#define DA_CURLINFO_RESPONSE_CODE 0x200002

typedef struct {
    void *so;
    bool attempted;
    int (*global_init)(long);
    CURL *(*easy_init)(void);
    int (*easy_setopt)(CURL *, int, ...);
    int (*easy_perform)(CURL *);
    int (*easy_getinfo)(CURL *, int, ...);
    void (*easy_cleanup)(CURL *);
    curl_slist *(*slist_append)(curl_slist *, const char *);
    void (*slist_free_all)(curl_slist *);
} curl_api;

static pthread_mutex_t g_curl_lock = PTHREAD_MUTEX_INITIALIZER;
static curl_api g_curl;

static bool curl_ready(void) {
    bool ok = false;
    pthread_mutex_lock(&g_curl_lock);
    if (!g_curl.attempted) {
        g_curl.attempted = true;
        g_curl.so = dlopen("libcurl.so.4", RTLD_LAZY);
        if (!g_curl.so) g_curl.so = dlopen("libcurl-gnutls.so.4", RTLD_LAZY);
        if (g_curl.so) {
            bool all = true;
#define CL(f, n) do { void *sym = dlsym(g_curl.so, n); if (!sym) all = false; else memcpy(&g_curl.f, &sym, sizeof sym); } while (0)
            CL(global_init, "curl_global_init");
            CL(easy_init, "curl_easy_init");
            CL(easy_setopt, "curl_easy_setopt");
            CL(easy_perform, "curl_easy_perform");
            CL(easy_getinfo, "curl_easy_getinfo");
            CL(easy_cleanup, "curl_easy_cleanup");
            CL(slist_append, "curl_slist_append");
            CL(slist_free_all, "curl_slist_free_all");
#undef CL
            if (all && g_curl.global_init(DA_CURL_GLOBAL_DEFAULT) == 0) {
                ok = true;
            } else {
                dlclose(g_curl.so);
                g_curl.so = NULL;
            }
        }
    } else {
        ok = (g_curl.so != NULL);
    }
    pthread_mutex_unlock(&g_curl_lock);
    return ok;
}

#define QMAX 256
#define KEYMAX 4096
#define PASSMAX 1024
#define BODYMAX 131072

typedef struct { da_sample s; char utc[25], owner[37]; } queued;
typedef struct {
    char origin_url[320]; /* Canonical "https://host" or "https://host:port" */
    char key[KEYMAX], email[320], password[PASSMAX];
} online_config;

struct da_db {
    void *sql_so;
    sql_api a;
    sqlite3 *sql;
    pthread_mutex_t state, storage;
    pthread_cond_t wake;
    pthread_t thread;
    bool thread_started, stop, woken;
    queued queue[QMAX];
    unsigned first, count;
    unsigned long refused;
    unsigned generation;
    bool desired, configured, read_pending;
    online_config config;
    char read_from[25], read_to[25];
    unsigned read_offset;
    char owner[37], message[192];
};

typedef struct { char *p; size_t n, cap; bool ok; } buffer;

static void add(buffer *b, const char *fmt, ...) {
    int n;
    va_list ap;
    if (!b->ok) return;
    va_start(ap, fmt);
    n = vsnprintf(b->p + b->n, b->cap - b->n, fmt, ap);
    va_end(ap);
    if (n < 0 || (size_t)n >= b->cap - b->n) {
        b->ok = false;
        b->p[b->cap - 1] = 0;
    } else {
        b->n += (size_t)n;
    }
}

static void json_string(buffer *b, const char *s) {
    const unsigned char *p = (const unsigned char *)s;
    add(b, "\"");
    for (; *p; ++p) {
        if (*p == '"' || *p == '\\') add(b, "\\%c", *p);
        else if (*p < 32) add(b, "\\u%04x", *p);
        else add(b, "%c", *p);
    }
    add(b, "\"");
}

static void wait_worker(da_db *d, uint32_t wait_ms) {
    struct timespec ts;
    pthread_mutex_lock(&d->state);
    if (!d->stop && !d->woken && wait_ms > 0) {
        clock_gettime(CLOCK_MONOTONIC, &ts);
        ts.tv_sec += (time_t)(wait_ms / 1000u);
        ts.tv_nsec += (long)(wait_ms % 1000u) * 1000000L;
        if (ts.tv_nsec >= 1000000000L) {
            ts.tv_sec += 1;
            ts.tv_nsec -= 1000000000L;
        }
        pthread_cond_timedwait(&d->wake, &d->state, &ts);
    }
    d->woken = false;
    pthread_mutex_unlock(&d->state);
}

static void status(da_db *d, const char *s) {
    pthread_mutex_lock(&d->state);
    snprintf(d->message, sizeof d->message, "%s", s);
    pthread_mutex_unlock(&d->state);
}

static bool current(da_db *d, unsigned g) {
    bool yes;
    pthread_mutex_lock(&d->state);
    yes = !d->stop && d->desired && d->generation == g;
    pthread_mutex_unlock(&d->state);
    return yes;
}

static bool prepare(da_db *d, const char *s, sqlite3_stmt **q) {
    *q = NULL;
    return d->a.prepare(d->sql, s, -1, q, NULL) == SQL_OK;
}

static bool bind_text(da_db *d, sqlite3_stmt *q, int i, const char *s) {
    return d->a.text(q, i, s, -1, SQL_TRANSIENT) == SQL_OK;
}

static bool exec_sql(da_db *d, const char *s) {
    return d->a.exec(d->sql, s, NULL, NULL, NULL) == SQL_OK;
}

static const char *column(da_db *d, sqlite3_stmt *q, int i) {
    const unsigned char *s = d->a.column_text(q, i);
    return s ? (const char *)s : "";
}

static void stamp(char out[25]) {
    struct timespec ts;
    struct tm tm;
    clock_gettime(CLOCK_REALTIME, &ts);
    gmtime_r(&ts.tv_sec, &tm);
    snprintf(out, 25, "%04u-%02u-%02uT%02u:%02u:%02u.%03uZ",
             (unsigned)(tm.tm_year + 1900) % 10000u, (unsigned)(tm.tm_mon + 1) % 100u,
             (unsigned)tm.tm_mday % 100u, (unsigned)tm.tm_hour % 100u,
             (unsigned)tm.tm_min % 100u, (unsigned)tm.tm_sec % 100u,
             (unsigned)(ts.tv_nsec / 1000000L) % 1000u);
}

static bool is_leap_year(int y) {
    return (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
}

static bool utc_valid(const char *s) {
    static const int mdays[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int i, y, m, d, H, M, S, maxd;
    if (!s || strlen(s) != 24) return false;
    for (i = 0; i < 24; i++) {
        if (i == 4 || i == 7) { if (s[i] != '-') return false; }
        else if (i == 10) { if (s[i] != 'T') return false; }
        else if (i == 13 || i == 16) { if (s[i] != ':') return false; }
        else if (i == 19) { if (s[i] != '.') return false; }
        else if (i == 23) { if (s[i] != 'Z') return false; }
        else if (s[i] < '0' || s[i] > '9') return false;
    }
    y = atoi(s);
    m = atoi(s + 5);
    d = atoi(s + 8);
    H = atoi(s + 11);
    M = atoi(s + 14);
    S = atoi(s + 17);
    if (y < 1601 || m < 1 || m > 12 || H > 23 || M > 59 || S > 59) return false;
    maxd = mdays[m - 1] + (m == 2 && is_leap_year(y) ? 1 : 0);
    return d >= 1 && d <= maxd;
}

static bool uuid_valid(const char *s) {
    int i;
    if (strlen(s) != 36) return false;
    for (i = 0; i < 36; i++) {
        if (i == 8 || i == 13 || i == 18 || i == 23) {
            if (s[i] != '-') return false;
        } else if (!((s[i] >= '0' && s[i] <= '9') || (s[i] >= 'a' && s[i] <= 'f') ||
                     (s[i] >= 'A' && s[i] <= 'F'))) {
            return false;
        }
    }
    return true;
}

/* Bounded recursive JSON recognizer (exact parity with Windows host). */
typedef struct { const char *p, *end; unsigned depth; bool ok; } parser;
static void ws(parser *p) {
    while (p->p < p->end && (*p->p == ' ' || *p->p == '\r' || *p->p == '\n' || *p->p == '\t')) p->p++;
}
static int hexval(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}
static bool str_val(parser *p, char *out, size_t cap) {
    size_t n = 0;
    bool fit = true;
    ws(p);
    if (p->p == p->end || *p->p++ != '"') return p->ok = false;
    while (p->p < p->end) {
        unsigned c = (unsigned char)*p->p++;
        if (c == '"') {
            if (out && cap) out[n < cap ? n : cap - 1] = 0;
            return fit;
        }
        if (c < 32) return p->ok = false;
        if (c == '\\') {
            if (p->p == p->end) return p->ok = false;
            c = (unsigned char)*p->p++;
            if (c == 'u') {
                unsigned v = 0;
                int i, h;
                for (i = 0; i < 4; i++) {
                    if (p->p == p->end || (h = hexval(*p->p++)) < 0) return p->ok = false;
                    v = (v << 4) | (unsigned)h;
                }
                c = v;
                if (out && (v < 32 || v > 126)) fit = false;
            } else if (c == 'b') c = '\b';
            else if (c == 'f') c = '\f';
            else if (c == 'n') c = '\n';
            else if (c == 'r') c = '\r';
            else if (c == 't') c = '\t';
            else if (c != '"' && c != '\\' && c != '/') return p->ok = false;
        }
        if (out) {
            if (n + 1 < cap) out[n] = (char)c;
            else fit = false;
        }
        n++;
    }
    return p->ok = false;
}
static bool value(parser *p);
static bool compound(parser *p, bool object) {
    char end = object ? '}' : ']';
    ws(p);
    p->p++;
    if (++p->depth > 24) return p->ok = false;
    ws(p);
    if (p->p < p->end && *p->p == end) { p->p++; p->depth--; return true; }
    for (;;) {
        if (object) {
            if (!str_val(p, NULL, 0)) return false;
            ws(p);
            if (p->p == p->end || *p->p++ != ':') return p->ok = false;
        }
        if (!value(p)) return false;
        ws(p);
        if (p->p == p->end) return p->ok = false;
        if (*p->p == end) { p->p++; p->depth--; return true; }
        if (*p->p++ != ',') return p->ok = false;
    }
}
static bool value(parser *p) {
    const char *start;
    size_t n;
    ws(p);
    if (p->p == p->end) return p->ok = false;
    if (*p->p == '{') return compound(p, true);
    if (*p->p == '[') return compound(p, false);
    if (*p->p == '"') return str_val(p, NULL, 0);
    start = p->p;
    if (*p->p == '-' || (*p->p >= '0' && *p->p <= '9')) {
        if (*p->p == '-') p->p++;
        if (p->p == p->end) return p->ok = false;
        if (*p->p == '0') p->p++;
        else {
            if (*p->p < '1' || *p->p > '9') return p->ok = false;
            while (p->p < p->end && *p->p >= '0' && *p->p <= '9') p->p++;
        }
        if (p->p < p->end && *p->p == '.') {
            p->p++;
            start = p->p;
            while (p->p < p->end && *p->p >= '0' && *p->p <= '9') p->p++;
            if (start == p->p) return p->ok = false;
        }
        if (p->p < p->end && (*p->p == 'e' || *p->p == 'E')) {
            p->p++;
            if (p->p < p->end && (*p->p == '+' || *p->p == '-')) p->p++;
            start = p->p;
            while (p->p < p->end && *p->p >= '0' && *p->p <= '9') p->p++;
            if (start == p->p) return p->ok = false;
        }
        return true;
    }
    while (p->p < p->end && *p->p >= 'a' && *p->p <= 'z') p->p++;
    n = (size_t)(p->p - start);
    return (n == 4 && (!memcmp(start, "true", 4) || !memcmp(start, "null", 4))) ||
           (n == 5 && !memcmp(start, "false", 5))
               ? true
               : (p->ok = false);
}
static bool member(const char *s, size_t len, const char *key, const char **v, size_t *n) {
    parser p = {s, s + len, 0, true};
    bool found = false;
    char k[128];
    ws(&p);
    if (p.p == p.end || *p.p++ != '{') return false;
    ws(&p);
    if (p.p < p.end && *p.p == '}') return false;
    for (;;) {
        bool match;
        const char *start;
        if (!str_val(&p, k, sizeof k)) return false;
        match = !strcmp(k, key);
        ws(&p);
        if (p.p == p.end || *p.p++ != ':') return false;
        ws(&p);
        start = p.p;
        if (!value(&p)) return false;
        if (match) {
            if (found) return false;
            found = true;
            *v = start;
            *n = (size_t)(p.p - start);
        }
        ws(&p);
        if (p.p == p.end) return false;
        if (*p.p == '}') { p.p++; ws(&p); return found && p.p == p.end; }
        if (*p.p++ != ',') return false;
    }
}
static bool string_member(const char *s, size_t len, const char *key, char *out, size_t cap) {
    const char *v;
    size_t n;
    parser p;
    if (!member(s, len, key, &v, &n)) return false;
    p.p = v;
    p.end = v + n;
    p.depth = 0;
    p.ok = true;
    return str_val(&p, out, cap) && p.p == p.end;
}

static bool token_safe(const char *s) {
    const unsigned char *p = (const unsigned char *)s;
    if (!*p) return false;
    for (; *p; p++) if (*p <= 32 || *p >= 127) return false;
    return true;
}

static bool public_key(const char *key) {
    const char *p, *end;
    char decoded[2048], role[32];
    size_t n = 0;
    unsigned acc = 0, bits = 0;
    if (!token_safe(key)) return false;
    if (!strncmp(key, "sb_publishable_", 15)) return strlen(key) > 15;
    p = strchr(key, '.');
    if (!p) return false;
    p++;
    end = strchr(p, '.');
    if (!end) return false;
    for (; p < end; p++) {
        unsigned v;
        char ch = *p;
        if (ch >= 'A' && ch <= 'Z') v = (unsigned)(ch - 'A');
        else if (ch >= 'a' && ch <= 'z') v = (unsigned)(ch - 'a' + 26);
        else if (ch >= '0' && ch <= '9') v = (unsigned)(ch - '0' + 52);
        else if (ch == '-') v = 62;
        else if (ch == '_') v = 63;
        else return false;
        acc = (acc << 6) | v;
        bits += 6;
        if (bits >= 8) {
            bits -= 8;
            if (n + 1 >= sizeof decoded) return false;
            decoded[n++] = (char)((acc >> bits) & 255);
        }
    }
    decoded[n] = 0;
    return !memchr(decoded, 0, n) &&
           string_member(decoded, n, "role", role, sizeof role) &&
           !strcmp(role, "anon");
}

static bool origin(const char *url, online_config *c) {
    const char *rest, *p, *colon = NULL, *end;
    size_t len, host_len;
    if (!curl_ready() || !url) return false;
    len = strlen(url);
    if (len < 9 || len > 300 || strncmp(url, "https://", 8) != 0) return false;
    for (p = url; *p; p++) {
        unsigned char ch = (unsigned char)*p;
        if (ch <= 32 || ch >= 127 || ch == '\\' || ch == '@' || ch == '?' || ch == '#') return false;
    }
    rest = url + 8;
    end = rest + strlen(rest);
    if (end > rest && end[-1] == '/') end--;
    if (end == rest) return false;
    for (p = rest; p < end; p++) {
        if (*p == '/') return false;
        if (*p == ':') {
            if (colon) return false;
            colon = p;
        }
    }
    host_len = (size_t)((colon ? colon : end) - rest);
    if (host_len == 0 || host_len >= 256) return false;
    for (p = rest; p < rest + host_len; p++) {
        char ch = *p;
        if (!((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
              (ch >= '0' && ch <= '9') || ch == '.' || ch == '-')) return false;
    }
    if (colon) {
        unsigned port = 0;
        if (colon + 1 == end) return false;
        for (p = colon + 1; p < end; p++) {
            if (*p < '0' || *p > '9') return false;
            port = port * 10 + (unsigned)(*p - '0');
            if (port > 65535) return false;
        }
        if (port == 0) return false;
    }
    if ((size_t)(end - url) >= sizeof c->origin_url) return false;
    memcpy(c->origin_url, url, (size_t)(end - url));
    c->origin_url[end - url] = 0;
    return true;
}

typedef struct {
    da_db *d;
    unsigned gen;
    char *response;
    size_t cap, used;
    bool overflow;
} http_ctx;

static size_t curl_write_cb(char *ptr, size_t size, size_t nmemb, void *userdata) {
    http_ctx *ctx = (http_ctx *)userdata;
    size_t total;
    if (size != 0 && nmemb > SIZE_MAX / size) { ctx->overflow = true; return 0; }
    total = size * nmemb;
    if (!current(ctx->d, ctx->gen) || ctx->used + total + 1 > ctx->cap || memchr(ptr, 0, total)) {
        ctx->overflow = true;
        return 0;
    }
    memcpy(ctx->response + ctx->used, ptr, total);
    ctx->used += total;
    ctx->response[ctx->used] = 0;
    return total;
}

static int curl_xfer_cb(void *userdata, int64_t dltotal, int64_t dlnow,
                        int64_t ultotal, int64_t ulnow) {
    http_ctx *ctx = (http_ctx *)userdata;
    (void)dltotal; (void)dlnow; (void)ultotal; (void)ulnow;
    return current(ctx->d, ctx->gen) ? 0 : 1;
}

static int http(da_db *d, unsigned gen, const online_config *c, const char *path,
                const char *token, const char *body, char *response, size_t cap) {
    CURL *curl = NULL;
    curl_slist *hdrs = NULL;
    char full_url[1600];
    char *h_apikey = NULL, *h_auth = NULL;
    long code = 0;
    int result = 0;
    http_ctx ctx;
    if (!curl_ready() || !current(d, gen) || !cap) return 0;
    if (snprintf(full_url, sizeof full_url, "%s%s", c->origin_url, path) >= (int)sizeof full_url)
        return 0;

    h_apikey = (char *)calloc(KEYMAX + 32, 1);
    h_auth = (char *)calloc(17000, 1);
    if (!h_apikey || !h_auth) goto done;

    snprintf(h_apikey, KEYMAX + 32, "apikey: %s", c->key);
    hdrs = g_curl.slist_append(hdrs, "Content-Type: application/json");
    hdrs = g_curl.slist_append(hdrs, h_apikey);
    if (token) {
        snprintf(h_auth, 17000, "Authorization: Bearer %s", token);
        hdrs = g_curl.slist_append(hdrs, h_auth);
    }
    if (body && strstr(path, "/rest/v1/")) {
        hdrs = g_curl.slist_append(hdrs, "Prefer: resolution=ignore-duplicates,return=minimal");
    }

    curl = g_curl.easy_init();
    if (!curl) goto done;

    response[0] = 0;
    ctx.d = d;
    ctx.gen = gen;
    ctx.response = response;
    ctx.cap = cap;
    ctx.used = 0;
    ctx.overflow = false;

    g_curl.easy_setopt(curl, DA_CURLOPT_URL, full_url);
    g_curl.easy_setopt(curl, DA_CURLOPT_USERAGENT, "DoAnLocalCache/1.0");
    g_curl.easy_setopt(curl, DA_CURLOPT_HTTPHEADER, hdrs);
    g_curl.easy_setopt(curl, DA_CURLOPT_FOLLOWLOCATION, 0L);
    g_curl.easy_setopt(curl, DA_CURLOPT_SSL_VERIFYPEER, 1L);
    g_curl.easy_setopt(curl, DA_CURLOPT_SSL_VERIFYHOST, 2L);
    g_curl.easy_setopt(curl, DA_CURLOPT_PROTOCOLS_STR, "https");
    g_curl.easy_setopt(curl, DA_CURLOPT_REDIR_PROTOCOLS_STR, "https");
    g_curl.easy_setopt(curl, DA_CURLOPT_NOSIGNAL, 1L);
    g_curl.easy_setopt(curl, DA_CURLOPT_CONNECTTIMEOUT_MS, 5000L);
    g_curl.easy_setopt(curl, DA_CURLOPT_TIMEOUT_MS, 20000L);
    g_curl.easy_setopt(curl, DA_CURLOPT_WRITEFUNCTION, curl_write_cb);
    g_curl.easy_setopt(curl, DA_CURLOPT_WRITEDATA, &ctx);
    g_curl.easy_setopt(curl, DA_CURLOPT_NOPROGRESS, 0L);
    g_curl.easy_setopt(curl, DA_CURLOPT_XFERINFOFUNCTION, curl_xfer_cb);
    g_curl.easy_setopt(curl, DA_CURLOPT_XFERINFODATA, &ctx);
    if (body) {
        g_curl.easy_setopt(curl, DA_CURLOPT_POSTFIELDS, body);
        g_curl.easy_setopt(curl, DA_CURLOPT_POSTFIELDSIZE, (long)strlen(body));
    }

    if (g_curl.easy_perform(curl) == 0 && !ctx.overflow && current(d, gen)) {
        if (g_curl.easy_getinfo(curl, DA_CURLINFO_RESPONSE_CODE, &code) == 0) {
            result = (int)code;
        }
    }

done:
    if (curl) g_curl.easy_cleanup(curl);
    if (hdrs) g_curl.slist_free_all(hdrs);
    if (h_apikey) { secure_zero(h_apikey, KEYMAX + 32); free(h_apikey); }
    if (h_auth) { secure_zero(h_auth, 17000); free(h_auth); }
    return result;
}

static void uid_to_hex(const uint8_t *uid, uint8_t len, char out[21]) {
    static const char hex[] = "0123456789ABCDEF";
    uint8_t n = len <= DA_RFID_MAX_UID ? len : DA_RFID_MAX_UID;
    for (uint8_t i = 0; i < n; i++) {
        out[i * 2] = hex[(uid[i] >> 4) & 0x0Fu];
        out[i * 2 + 1] = hex[uid[i] & 0x0Fu];
    }
    out[n * 2] = 0;
}

static bool hex_uid_valid(const char *s, sqlite3_int64 len) {
    size_t slen = strlen(s);
    if (len < 0 || len > DA_RFID_MAX_UID || slen != (size_t)(len * 2)) return false;
    for (size_t i = 0; i < slen; i++) {
        if (!((s[i] >= '0' && s[i] <= '9') || (s[i] >= 'A' && s[i] <= 'F'))) return false;
    }
    return true;
}

static bool save_sample(da_db *d, const queued *v) {
    sqlite3_stmt *q;
    bool ok;
    char dev[17], sess[11], seq[11], uid_hex[21];
    const da_sample *s = &v->s;
    snprintf(dev, sizeof dev, "%08" PRIx32 "%08" PRIx32,
             (uint32_t)(s->device_id >> 32), (uint32_t)(s->device_id & 0xffffffffu));
    snprintf(sess, sizeof sess, "%" PRIu32, s->session);
    snprintf(seq, sizeof seq, "%" PRIu32, s->sequence);
    uid_to_hex(s->rfid_uid, s->rfid_uid_len, uid_hex);
    if (!prepare(d, "INSERT INTO samples(device_id,session,sequence,received_utc,sht_temp,sht_rh,sht_status,rfid_status,rfid_uid_len,rfid_uid,rfid_sak,flags,uptime_ms,owner_id) VALUES(?,?,?,?,?,?,?,?,?,?,?,?,?,NULLIF(?,'')) ON CONFLICT(device_id,session,sequence) DO NOTHING", &q))
        return false;
    ok = bind_text(d, q, 1, dev) && bind_text(d, q, 2, sess) && bind_text(d, q, 3, seq) &&
         bind_text(d, q, 4, v->utc) && d->a.integer(q, 5, s->sht_temp) == SQL_OK &&
         d->a.integer(q, 6, s->sht_rh) == SQL_OK && d->a.integer(q, 7, s->sht_status) == SQL_OK &&
         d->a.integer(q, 8, s->rfid_status) == SQL_OK && d->a.integer(q, 9, s->rfid_uid_len) == SQL_OK &&
         bind_text(d, q, 10, uid_hex) && d->a.integer(q, 11, s->rfid_sak) == SQL_OK &&
         d->a.integer(q, 12, s->flags) == SQL_OK && d->a.int64(q, 13, s->uptime_ms) == SQL_OK &&
         bind_text(d, q, 14, v->owner) && d->a.step(q) == SQL_DONE;
    d->a.finalize(q);
    return ok;
}

static bool drain(da_db *d) {
    unsigned limit = QMAX;
    bool ok = true;
    pthread_mutex_lock(&d->storage);
    while (limit--) {
        queued v;
        pthread_mutex_lock(&d->state);
        if (!d->count) { pthread_mutex_unlock(&d->state); break; }
        v = d->queue[d->first];
        pthread_mutex_unlock(&d->state);
        if (!save_sample(d, &v)) {
            ok = false;
            status(d, "Local write failed; queue retained, check disk space");
            break;
        }
        pthread_mutex_lock(&d->state);
        d->first = (d->first + 1) % QMAX;
        d->count--;
        pthread_mutex_unlock(&d->state);
    }
    pthread_mutex_unlock(&d->storage);
    return ok;
}

static bool associate(da_db *d, const char *owner) {
    sqlite3_stmt *q = NULL;
    bool ok = false;
    pthread_mutex_lock(&d->storage);
    if (!exec_sql(d, "BEGIN IMMEDIATE")) goto done;
    if (!prepare(d, "UPDATE samples SET owner_id=? WHERE owner_id IS NULL", &q)) goto rollback;
    if (!bind_text(d, q, 1, owner) || d->a.step(q) != SQL_DONE) goto rollback;
    d->a.finalize(q); q = NULL;
    if (!prepare(d, "INSERT INTO meta(key,value) VALUES('last_owner',?) ON CONFLICT(key) DO UPDATE SET value=excluded.value", &q)) goto rollback;
    if (!bind_text(d, q, 1, owner) || d->a.step(q) != SQL_DONE) goto rollback;
    d->a.finalize(q); q = NULL;
    ok = exec_sql(d, "COMMIT");
    if (!ok) exec_sql(d, "ROLLBACK");
    else {
        unsigned i;
        pthread_mutex_lock(&d->state);
        snprintf(d->owner, sizeof d->owner, "%s", owner);
        for (i = 0; i < d->count; i++) {
            queued *v = &d->queue[(d->first + i) % QMAX];
            if (!v->owner[0]) snprintf(v->owner, sizeof v->owner, "%s", owner);
        }
        pthread_mutex_unlock(&d->state);
    }
    goto done;
rollback:
    if (q) d->a.finalize(q);
    exec_sql(d, "ROLLBACK");
done:
    pthread_mutex_unlock(&d->storage);
    return ok;
}

static bool auth_response(const char *response, char *access, char *refresh,
                          char *owner, uint64_t *expiry) {
    const char *v, *u;
    size_t n, un, i;
    unsigned long seconds = 0;
    if (!string_member(response, strlen(response), "access_token", access, 16384) ||
        !token_safe(access) ||
        !string_member(response, strlen(response), "refresh_token", refresh, 4096) ||
        !token_safe(refresh) ||
        !member(response, strlen(response), "user", &u, &un) ||
        !string_member(u, un, "id", owner, 37) ||
        !uuid_valid(owner) ||
        !member(response, strlen(response), "expires_in", &v, &n) ||
        !n || n > 7) return false;
    for (i = 0; i < n; i++) {
        if (v[i] < '0' || v[i] > '9') return false;
        seconds = seconds * 10 + (unsigned)(v[i] - '0');
    }
    if (!seconds || seconds > 604800) return false;
    *expiry = tick_ms() + (uint64_t)seconds * 1000ULL;
    return true;
}

static int upload(da_db *d, unsigned gen, const online_config *c,
                  const char *access, const char *owner, char *reply) {
    sqlite3_stmt *q = NULL;
    sqlite3_int64 id = 0;
    char body[2048];
    buffer b = {body, 0, sizeof body, true};
    int code = 0, rc;
    pthread_mutex_lock(&d->storage);
    if (!prepare(d, "SELECT id,device_id,session,sequence,received_utc,sht_temp,sht_rh,sht_status,rfid_status,rfid_uid_len,rfid_uid,rfid_sak,flags,uptime_ms FROM samples WHERE owner_id=? AND sync_state=0 ORDER BY id LIMIT 1", &q) ||
        !bind_text(d, q, 1, owner)) goto local_fail;
    rc = d->a.step(q);
    if (rc == SQL_DONE) { d->a.finalize(q); pthread_mutex_unlock(&d->storage); return -1; }
    if (rc != SQL_ROW) goto local_fail;
    id = d->a.column_int64(q, 0);
    add(&b, "{\"owner_id\":"); json_string(&b, owner);
    add(&b, ",\"device_id\":"); json_string(&b, column(d, q, 1));
    add(&b, ",\"session\":"); json_string(&b, column(d, q, 2));
    add(&b, ",\"sequence\":"); json_string(&b, column(d, q, 3));
    add(&b, ",\"received_utc\":"); json_string(&b, column(d, q, 4));
    add(&b, ",\"sht_temp\":%" PRId64 ",\"sht_rh\":%" PRId64 ",\"sht_status\":%" PRId64
            ",\"rfid_status\":%" PRId64 ",\"rfid_uid_len\":%" PRId64 ",\"rfid_uid\":",
        d->a.column_int64(q, 5), d->a.column_int64(q, 6), d->a.column_int64(q, 7),
        d->a.column_int64(q, 8), d->a.column_int64(q, 9));
    json_string(&b, column(d, q, 10));
    add(&b, ",\"rfid_sak\":%" PRId64 ",\"flags\":%" PRId64 ",\"uptime_ms\":%" PRId64 "}",
        d->a.column_int64(q, 11), d->a.column_int64(q, 12), d->a.column_int64(q, 13));
    d->a.finalize(q); q = NULL;
    pthread_mutex_unlock(&d->storage);
    if (!b.ok) return 0;
    code = http(d, gen, c, "/rest/v1/samples?on_conflict=owner_id,device_id,session,sequence",
                access, body, reply, BODYMAX);
    if (!current(d, gen)) return 0;
    if ((code >= 200 && code < 300) ||
        (code >= 400 && code < 500 && code != 401 && code != 403 && code != 408 && code != 429)) {
        bool success = code >= 200 && code < 300, ok;
        pthread_mutex_lock(&d->storage);
        ok = prepare(d, "UPDATE samples SET sync_state=?,last_http=? WHERE id=? AND owner_id=? AND sync_state=0", &q);
        if (ok) {
            ok = d->a.integer(q, 1, success ? 1 : 2) == SQL_OK &&
                 d->a.integer(q, 2, code) == SQL_OK &&
                 d->a.int64(q, 3, id) == SQL_OK &&
                 bind_text(d, q, 4, owner) &&
                 d->a.step(q) == SQL_DONE;
        }
        if (q) d->a.finalize(q);
        pthread_mutex_unlock(&d->storage);
        if (!ok) { status(d, "Local acknowledgement failed; idempotent retry pending"); return 0; }
        if (!success) status(d, "Remote rejected row; retained locally as rejected");
    }
    return code;
local_fail:
    if (q) d->a.finalize(q);
    pthread_mutex_unlock(&d->storage);
    status(d, "Local outbox read failed");
    return 0;
}

static bool number_member(const char *s, size_t len, const char *key,
                          sqlite3_int64 min, sqlite3_int64 max, sqlite3_int64 *out) {
    const char *v;
    size_t n, i = 0;
    bool neg = false;
    sqlite3_int64 x = 0;
    if (!member(s, len, key, &v, &n) || !n || n > 12) return false;
    if (v[0] == '-') { neg = true; i++; }
    if (i == n) return false;
    for (; i < n; i++) {
        if (v[i] < '0' || v[i] > '9') return false;
        x = x * 10 + (v[i] - '0');
    }
    if (neg) x = -x;
    if (x < min || x > max) return false;
    *out = x;
    return true;
}

static bool decimal32(const char *s) {
    unsigned long long n = 0;
    size_t i, len = strlen(s);
    if (!len || len > 10 || (len > 1 && s[0] == '0')) return false;
    for (i = 0; i < len; i++) {
        if (s[i] < '0' || s[i] > '9') return false;
        n = n * 10 + (unsigned)(s[i] - '0');
    }
    return n <= 4294967295ULL;
}

static bool remote_time(const char *in, char out[25]) {
    size_t n = strlen(in), i = 19, j = 0;
    if (n < 20) return false;
    memcpy(out, in, 19);
    out[19] = '.';
    memcpy(out + 20, "000Z", 5);
    if (in[i] == '.') {
        i++;
        while (in[i] >= '0' && in[i] <= '9') {
            if (j < 3) out[20 + j] = in[i];
            j++;
            i++;
        }
        if (!j || j > 6) return false;
    }
    if (strcmp(in + i, "Z") && strcmp(in + i, "+00:00")) return false;
    return utc_valid(out);
}

static bool cache_remote(da_db *d, const char *object, size_t len,
                         const char *owner, const char *from, const char *to) {
    char user[37], dev[17], sess[11], seq[11], tbuf[40], utc[25], uid_hex[21];
    sqlite3_int64 nums[8];
    int i;
    sqlite3_stmt *q = NULL;
    bool ok = false;
    static const char *names[] = {"sht_temp", "sht_rh", "sht_status", "rfid_status",
                                  "rfid_uid_len", "rfid_sak", "flags", "uptime_ms"};
    static const sqlite3_int64 mins[] = {-32768, 0, 0, 0, 0, 0, 0, 0};
    static const sqlite3_int64 maxs[] = {32767, 65535, 255, 255, 10, 255, 255, 4294967295LL};
    if (!string_member(object, len, "owner_id", user, sizeof user) || strcmp(user, owner) ||
        !string_member(object, len, "device_id", dev, sizeof dev) || strlen(dev) != 16 ||
        !string_member(object, len, "session", sess, sizeof sess) || !decimal32(sess) ||
        !string_member(object, len, "sequence", seq, sizeof seq) || !decimal32(seq) ||
        !string_member(object, len, "received_utc", tbuf, sizeof tbuf) || !remote_time(tbuf, utc) ||
        strcmp(utc, from) < 0 || strcmp(utc, to) >= 0 ||
        !string_member(object, len, "rfid_uid", uid_hex, sizeof uid_hex)) return false;
    for (i = 0; i < 16; i++) {
        if (!((dev[i] >= '0' && dev[i] <= '9') || (dev[i] >= 'a' && dev[i] <= 'f'))) return false;
    }
    for (i = 0; i < 8; i++) {
        if (!number_member(object, len, names[i], mins[i], maxs[i], &nums[i])) return false;
    }
    if (!hex_uid_valid(uid_hex, nums[4])) return false;
    pthread_mutex_lock(&d->storage);
    if (!prepare(d, "INSERT INTO remote_samples(device_id,session,sequence,received_utc,sht_temp,sht_rh,sht_status,rfid_status,rfid_uid_len,rfid_uid,rfid_sak,flags,uptime_ms,owner_id,sync_state,last_http) VALUES(?,?,?,?,?,?,?,?,?,?,?,?,?,?,1,200) ON CONFLICT(owner_id,device_id,session,sequence) DO NOTHING", &q))
        goto done;
    ok = bind_text(d, q, 1, dev) && bind_text(d, q, 2, sess) && bind_text(d, q, 3, seq) &&
         bind_text(d, q, 4, utc) && d->a.int64(q, 5, nums[0]) == SQL_OK &&
         d->a.int64(q, 6, nums[1]) == SQL_OK && d->a.int64(q, 7, nums[2]) == SQL_OK &&
         d->a.int64(q, 8, nums[3]) == SQL_OK && d->a.int64(q, 9, nums[4]) == SQL_OK &&
         bind_text(d, q, 10, uid_hex) && d->a.int64(q, 11, nums[5]) == SQL_OK &&
         d->a.int64(q, 12, nums[6]) == SQL_OK && d->a.int64(q, 13, nums[7]) == SQL_OK &&
         bind_text(d, q, 14, owner) && d->a.step(q) == SQL_DONE;
done:
    if (q) d->a.finalize(q);
    pthread_mutex_unlock(&d->storage);
    return ok;
}

static int download(da_db *d, unsigned gen, const online_config *c,
                    const char *access, const char *owner, char *reply) {
    char from[25], to[25], path[1200];
    unsigned offset;
    int code;
    parser p;
    const char *start;
    size_t n;
    bool empty = false;
    pthread_mutex_lock(&d->state);
    if (!d->read_pending) { pthread_mutex_unlock(&d->state); return -1; }
    memcpy(from, d->read_from, 25);
    memcpy(to, d->read_to, 25);
    offset = d->read_offset;
    pthread_mutex_unlock(&d->state);
    snprintf(path, sizeof path,
             "/rest/v1/samples?select=owner_id,device_id,session,sequence,received_utc,sht_temp,sht_rh,sht_status,rfid_status,rfid_uid_len,rfid_uid,rfid_sak,flags,uptime_ms&owner_id=eq.%s&received_utc=gte.%s&received_utc=lt.%s&order=received_utc.asc,device_id.asc,session.asc,sequence.asc&limit=1&offset=%u",
             owner, from, to, offset);
    code = http(d, gen, c, path, access, NULL, reply, BODYMAX);
    if (!current(d, gen)) return 0;
    if (code >= 200 && code < 300) {
        p.p = reply; p.end = reply + strlen(reply); p.depth = 0; p.ok = true;
        ws(&p);
        if (p.p == p.end || *p.p++ != '[') goto malformed;
        ws(&p);
        if (p.p < p.end && *p.p == ']') { empty = true; p.p++; }
        else {
            start = p.p;
            if (!value(&p)) goto malformed;
            n = (size_t)(p.p - start);
            ws(&p);
            if (p.p == p.end || *p.p++ != ']') goto malformed;
            ws(&p);
            if (p.p != p.end || !cache_remote(d, start, n, owner, from, to)) goto malformed;
        }
        ws(&p);
        if (p.p != p.end) goto malformed;
        pthread_mutex_lock(&d->state);
        if (d->generation == gen && d->read_pending) {
            d->read_offset++;
            if (empty || d->read_offset >= 1000) d->read_pending = false;
        }
        pthread_mutex_unlock(&d->state);
        if (empty) status(d, "Remote download complete; Query local DB to view cached rows");
        else if (offset + 1 >= 1000) status(d, "Download capped at 1000 rows; use a narrower UTC range");
        else status(d, "Downloading owner-scoped remote cache");
    } else if (code >= 300 && code < 500 && code != 401 && code != 408 && code != 429) {
        pthread_mutex_lock(&d->state);
        if (d->generation == gen) d->read_pending = false;
        pthread_mutex_unlock(&d->state);
        status(d, "Remote download rejected; request stopped");
    }
    return code;
malformed:
    pthread_mutex_lock(&d->state);
    if (d->generation == gen) d->read_pending = false;
    pthread_mutex_unlock(&d->state);
    status(d, "Remote download stopped: malformed row/response or cache write failure");
    return 422;
}

static uint32_t backoff(unsigned *failures) {
    uint32_t base;
    if (*failures < 7) (*failures)++;
    base = 1000u << (*failures - 1);
    if (base > 60000u) base = 60000u;
    return base + (uint32_t)(tick_ms() % 1000ULL);
}

static void *worker(void *arg) {
    da_db *d = (da_db *)arg;
    online_config c;
    unsigned gen = 0, failures = 0;
    bool active = false, authed = false, refreshing = false, refreshed401 = false;
    char *reply = (char *)malloc(BODYMAX);
    char *access = (char *)calloc(16384, 1);
    char *refresh = (char *)calloc(4096, 1);
    char owner[37] = {0};
    uint64_t expiry = 0, next = 0;
    uint32_t wait_ms = 1000;
    memset(&c, 0, sizeof c);
    if (!reply || !access || !refresh) {
        status(d, "Worker allocation failed; submissions refused");
        pthread_mutex_lock(&d->state); d->stop = true; pthread_mutex_unlock(&d->state);
        goto done;
    }
    for (;;) {
        bool changed = false, local_ok, stopping;
        uint64_t now;
        int code;
        pthread_mutex_lock(&d->state);
        stopping = d->stop;
        pthread_mutex_unlock(&d->state);
        if (stopping) break;

        local_ok = drain(d);
        now = tick_ms();
        pthread_mutex_lock(&d->state);
        if (gen != d->generation) {
            gen = d->generation;
            secure_zero(&c, sizeof c);
            active = d->desired && d->configured;
            if (active) c = d->config;
            secure_zero(d->config.password, sizeof d->config.password);
            changed = true;
        }
        pthread_mutex_unlock(&d->state);
        if (changed) {
            secure_zero(access, 16384);
            secure_zero(refresh, 4096);
            owner[0] = 0;
            authed = false;
            refreshing = false;
            refreshed401 = false;
            next = 0;
            failures = 0;
        }
        if (!local_ok) { wait_ms = 1000; goto waiting; }
        if (!active || !current(d, gen)) { wait_ms = 1000; goto waiting; }
        if (now < next) { wait_ms = (uint32_t)((next - now) > 1000 ? 1000 : (next - now)); goto waiting; }
        if (!authed || expiry <= now + 30000ULL) {
            char body[PASSMAX * 6 + 4096 * 6 + 2048];
            buffer b = {body, 0, sizeof body, true};
            refreshing = authed;
            add(&b, "{");
            if (refreshing) {
                add(&b, "\"refresh_token\":"); json_string(&b, refresh);
            } else {
                add(&b, "\"email\":"); json_string(&b, c.email);
                add(&b, ",\"password\":"); json_string(&b, c.password);
            }
            add(&b, "}");
            code = b.ok ? http(d, gen, &c,
                               refreshing ? "/auth/v1/token?grant_type=refresh_token"
                                          : "/auth/v1/token?grant_type=password",
                               NULL, body, reply, BODYMAX)
                        : 0;
            secure_zero(body, sizeof body);
            if (!current(d, gen)) continue;
            if (code >= 200 && code < 300) {
                char newowner[37];
                secure_zero(c.password, sizeof c.password);
                if (!auth_response(reply, access, refresh, newowner, &expiry) ||
                    (refreshing && strcmp(owner, newowner))) {
                    status(d, "Invalid authentication response; enable online to sign in again");
                    active = false;
                    goto waiting;
                }
                if (!drain(d)) {
                    active = false;
                    status(d, "Identity binding blocked by local write failure; sign in again");
                    goto waiting;
                }
                if (!current(d, gen)) continue;
                if (!associate(d, newowner)) {
                    active = false;
                    status(d, "Cannot persist account ownership; sign in again");
                    goto waiting;
                }
                pthread_mutex_lock(&d->state);
                if (d->generation == gen && d->desired) snprintf(d->owner, sizeof d->owner, "%s", newowner);
                pthread_mutex_unlock(&d->state);
                snprintf(owner, sizeof owner, "%s", newowner);
                authed = true; failures = 0; next = 0;
                status(d, "Online; authenticated, local outbox enabled");
            } else {
                if (code == 0 || code == 408 || code == 429 || code >= 500) {
                    next = now + backoff(&failures);
                    status(d, "Authentication delayed; local collection continues");
                } else {
                    secure_zero(c.password, sizeof c.password);
                    active = false;
                    status(d, "Authentication paused; explicitly enable online to sign in again");
                }
            }
            secure_zero(reply, BODYMAX);
            wait_ms = 1000;
            goto waiting;
        }
        code = download(d, gen, &c, access, owner, reply);
        if (code == -1) code = upload(d, gen, &c, access, owner, reply);
        secure_zero(reply, BODYMAX);
        if (code == 401) {
            if (refreshed401) {
                active = false;
                status(d, "Online paused: repeated unauthorized response; sign in again");
            } else {
                refreshed401 = true; expiry = 0; next = 0;
                status(d, "Access expired; refreshing authentication");
            }
        } else if (code == 403) {
            active = false;
            status(d, "Online paused: authorization/RLS denied; sign in again");
        } else if (code == 0 || code == 408 || code == 429 || code >= 500) {
            next = now + backoff(&failures);
            status(d, "Upload delayed; durable outbox retained");
        } else if (code >= 300 && code < 400) {
            active = false;
            status(d, "Online paused: redirects are forbidden");
        } else {
            if (code >= 200 && code < 300) refreshed401 = false;
            failures = 0;
            next = (code == -1) ? (now + 2000ULL) : 0;
        }
        wait_ms = (code > 0 && next == 0) ? 0 : 1000;
waiting:
        wait_worker(d, wait_ms);
    }
    drain(d);
done:
    secure_zero(&c, sizeof c);
    if (access) { secure_zero(access, 16384); free(access); }
    if (refresh) { secure_zero(refresh, 4096); free(refresh); }
    if (reply) { secure_zero(reply, BODYMAX); free(reply); }
    return NULL;
}

da_db *da_db_open(const char *path) {
    da_db *d;
    sqlite3_stmt *q = NULL;
    pthread_condattr_t cattr;
    bool loaded = true, cond_init = false;
    if (!path || !*path) return NULL;
    d = (da_db *)calloc(1, sizeof *d);
    if (!d) return NULL;
    pthread_mutex_init(&d->state, NULL);
    pthread_mutex_init(&d->storage, NULL);
    if (pthread_condattr_init(&cattr) != 0) goto fail;
    pthread_condattr_setclock(&cattr, CLOCK_MONOTONIC);
    cond_init = (pthread_cond_init(&d->wake, &cattr) == 0);
    pthread_condattr_destroy(&cattr);
    if (!cond_init) goto fail;

    d->sql_so = dlopen("libsqlite3.so.0", RTLD_LAZY);
    if (!d->sql_so) d->sql_so = dlopen("libsqlite3.so", RTLD_LAZY);
    if (!d->sql_so) goto fail;
#define LOAD(field, name) do { void *sym = dlsym(d->sql_so, name); if (!sym) loaded = false; else memcpy(&d->a.field, &sym, sizeof sym); } while (0)
    LOAD(open, "sqlite3_open");
    LOAD(close, "sqlite3_close");
    LOAD(exec, "sqlite3_exec");
    LOAD(prepare, "sqlite3_prepare_v2");
    LOAD(step, "sqlite3_step");
    LOAD(finalize, "sqlite3_finalize");
    LOAD(text, "sqlite3_bind_text");
    LOAD(integer, "sqlite3_bind_int");
    LOAD(int64, "sqlite3_bind_int64");
    LOAD(column_text, "sqlite3_column_text");
    LOAD(column_int64, "sqlite3_column_int64");
    LOAD(busy, "sqlite3_busy_timeout");
#undef LOAD
    if (!loaded || d->a.open(path, &d->sql) != SQL_OK) goto fail;
    d->a.busy(d->sql, 250);
    if (prepare(d, "SELECT 1 FROM pragma_table_info('samples') WHERE name='dht_status'", &q) &&
        d->a.step(q) == SQL_ROW) {
        d->a.finalize(q); q = NULL;
        (void)exec_sql(d, "DROP TABLE IF EXISTS samples; DROP TABLE IF EXISTS remote_samples;");
    }
    if (q) { d->a.finalize(q); q = NULL; }
    if (!exec_sql(d, "PRAGMA journal_mode=WAL; PRAGMA synchronous=FULL; CREATE TABLE IF NOT EXISTS samples(id INTEGER PRIMARY KEY,device_id TEXT NOT NULL,session TEXT NOT NULL,sequence TEXT NOT NULL,received_utc TEXT NOT NULL,sht_temp INTEGER NOT NULL,sht_rh INTEGER NOT NULL,sht_status INTEGER NOT NULL,rfid_status INTEGER NOT NULL,rfid_uid_len INTEGER NOT NULL,rfid_uid TEXT NOT NULL,rfid_sak INTEGER NOT NULL,flags INTEGER NOT NULL,uptime_ms INTEGER NOT NULL,owner_id TEXT,sync_state INTEGER NOT NULL DEFAULT 0,last_http INTEGER NOT NULL DEFAULT 0,UNIQUE(device_id,session,sequence)); CREATE INDEX IF NOT EXISTS samples_time ON samples(received_utc); CREATE INDEX IF NOT EXISTS samples_outbox ON samples(owner_id,sync_state,id); CREATE TABLE IF NOT EXISTS meta(key TEXT PRIMARY KEY,value TEXT NOT NULL);"))
        goto fail;
    if (!exec_sql(d, "CREATE TABLE IF NOT EXISTS remote_samples(device_id TEXT NOT NULL,session TEXT NOT NULL,sequence TEXT NOT NULL,received_utc TEXT NOT NULL,sht_temp INTEGER NOT NULL,sht_rh INTEGER NOT NULL,sht_status INTEGER NOT NULL,rfid_status INTEGER NOT NULL,rfid_uid_len INTEGER NOT NULL,rfid_uid TEXT NOT NULL,rfid_sak INTEGER NOT NULL,flags INTEGER NOT NULL,uptime_ms INTEGER NOT NULL,owner_id TEXT NOT NULL,sync_state INTEGER NOT NULL,last_http INTEGER NOT NULL,UNIQUE(owner_id,device_id,session,sequence)); CREATE INDEX IF NOT EXISTS remote_time ON remote_samples(owner_id,received_utc);"))
        goto fail;
    if (!prepare(d, "SELECT value FROM meta WHERE key='last_owner'", &q)) goto fail;
    {
        int rc = d->a.step(q);
        if (rc == SQL_ROW) {
            const char *s = column(d, q, 0);
            if (!uuid_valid(s)) { d->a.finalize(q); goto fail; }
            snprintf(d->owner, sizeof d->owner, "%s", s);
        } else if (rc != SQL_DONE) {
            d->a.finalize(q); goto fail;
        }
    }
    d->a.finalize(q); q = NULL;
    snprintf(d->message, sizeof d->message, "Offline; local cache only (Enable online to sign in)");
    if (pthread_create(&d->thread, NULL, worker, d) != 0) goto fail;
    d->thread_started = true;
    return d;

fail:
    if (d->sql && d->a.close) d->a.close(d->sql);
    if (d->sql_so) dlclose(d->sql_so);
    if (cond_init) pthread_cond_destroy(&d->wake);
    pthread_mutex_destroy(&d->storage);
    pthread_mutex_destroy(&d->state);
    secure_zero(d, sizeof *d);
    free(d);
    return NULL;
}

void da_db_close(da_db *d) {
    if (!d) return;
    pthread_mutex_lock(&d->state);
    d->stop = true;
    d->woken = true;
    pthread_cond_signal(&d->wake);
    pthread_mutex_unlock(&d->state);
    if (d->thread_started) pthread_join(d->thread, NULL);
    if (d->sql && d->a.close) d->a.close(d->sql);
    if (d->sql_so) dlclose(d->sql_so);
    pthread_cond_destroy(&d->wake);
    pthread_mutex_destroy(&d->storage);
    pthread_mutex_destroy(&d->state);
    secure_zero(d, sizeof *d);
    free(d);
}

bool da_db_enqueue_at(da_db *d, const da_sample *s, const char *utc) {
    queued *v;
    if (!d || !s || !utc_valid(utc)) return false;
    pthread_mutex_lock(&d->state);
    if (d->stop || d->count == QMAX) {
        d->refused++;
        snprintf(d->message, sizeof d->message, "Submission refused: worker stopped or bounded queue full");
        pthread_mutex_unlock(&d->state);
        return false;
    }
    v = &d->queue[(d->first + d->count) % QMAX];
    v->s = *s;
    memcpy(v->utc, utc, 25);
    snprintf(v->owner, sizeof v->owner, "%s", d->owner);
    d->count++;
    d->woken = true;
    pthread_cond_signal(&d->wake);
    pthread_mutex_unlock(&d->state);
    return true;
}

bool da_db_enqueue(da_db *d, const da_sample *s) {
    char utc[25];
    stamp(utc);
    return da_db_enqueue_at(d, s, utc);
}

bool da_db_store_at(da_db *d, const da_sample *s, const char *utc) {
    queued v;
    bool ok;
    if (!d || !s || !utc_valid(utc)) return false;
    v.s = *s;
    memcpy(v.utc, utc, 25);
    pthread_mutex_lock(&d->state);
    snprintf(v.owner, sizeof v.owner, "%s", d->owner);
    pthread_mutex_unlock(&d->state);
    pthread_mutex_lock(&d->storage);
    ok = save_sample(d, &v);
    pthread_mutex_unlock(&d->storage);
    return ok;
}

bool da_db_online(da_db *d, const char *url, const char *key,
                  const char *email, const char *password) {
    online_config c;
    bool ok;
    if (!d) return false;
    memset(&c, 0, sizeof c);
    if (!key || !email || !password || !*email || !*password ||
        strlen(key) >= sizeof c.key || strlen(email) >= sizeof c.email ||
        strlen(password) >= sizeof c.password || !public_key(key) || !origin(url, &c)) {
        status(d, "Online request refused: invalid HTTPS origin, key, or libcurl unavailable");
        return false;
    }
    snprintf(c.key, sizeof c.key, "%s", key);
    snprintf(c.email, sizeof c.email, "%s", email);
    snprintf(c.password, sizeof c.password, "%s", password);
    pthread_mutex_lock(&d->state);
    ok = !d->stop;
    if (ok) {
        secure_zero(&d->config, sizeof d->config);
        d->config = c;
        d->configured = true;
        d->desired = true;
        d->read_pending = false;
        d->generation++;
        snprintf(d->message, sizeof d->message, "Online requested; authentication pending");
        d->woken = true;
        pthread_cond_signal(&d->wake);
    }
    pthread_mutex_unlock(&d->state);
    secure_zero(&c, sizeof c);
    return ok;
}

void da_db_offline(da_db *d) {
    if (!d) return;
    pthread_mutex_lock(&d->state);
    d->desired = false;
    d->read_pending = false;
    d->generation++;
    secure_zero(&d->config, sizeof d->config);
    d->configured = false;
    snprintf(d->message, sizeof d->message, "Offline; local cache continues");
    d->woken = true;
    pthread_cond_signal(&d->wake);
    pthread_mutex_unlock(&d->state);
}

bool da_db_refresh_remote(da_db *d, const char *from, const char *to) {
    bool ok;
    if (!d || !utc_valid(from) || !utc_valid(to) || strcmp(from, to) >= 0) return false;
    pthread_mutex_lock(&d->state);
    ok = !d->stop && d->desired && !d->read_pending;
    if (ok) {
        memcpy(d->read_from, from, 25);
        memcpy(d->read_to, to, 25);
        d->read_offset = 0;
        d->read_pending = true;
        snprintf(d->message, sizeof d->message, "Owner-scoped remote download queued");
        d->woken = true;
        pthread_cond_signal(&d->wake);
    }
    pthread_mutex_unlock(&d->state);
    return ok;
}

bool da_db_query(da_db *d, const char *from, const char *to, char *output, size_t capacity) {
    sqlite3_stmt *q = NULL;
    buffer b;
    int rc = SQL_DONE;
    bool ok = false;
    char owner[37];
    if (!output || !capacity) return false;
    output[0] = 0;
    if (!d || !utc_valid(from) || !utc_valid(to) || strcmp(from, to) > 0) {
        snprintf(output, capacity, "Invalid UTC bounds (use YYYY-MM-DDTHH:MM:SS.mmmZ)");
        return false;
    }
    b.p = output; b.n = 0; b.cap = capacity; b.ok = true;
    pthread_mutex_lock(&d->state);
    snprintf(owner, sizeof owner, "%s", d->owner);
    pthread_mutex_unlock(&d->state);
    pthread_mutex_lock(&d->storage);
    if (prepare(d, "SELECT COUNT(*),COALESCE(SUM(sht_status=1),0),COALESCE(MIN(CASE WHEN sht_status=1 THEN sht_temp END),0),COALESCE(CAST(ROUND(AVG(CASE WHEN sht_status=1 THEN sht_temp END)) AS INTEGER),0),COALESCE(MAX(CASE WHEN sht_status=1 THEN sht_temp END),0),COALESCE(SUM(rfid_status=1),0),COUNT(DISTINCT CASE WHEN rfid_status=1 THEN rfid_uid END) FROM samples WHERE received_utc>=? AND received_utc<?", &q) &&
        bind_text(d, q, 1, from) && bind_text(d, q, 2, to) && d->a.step(q) == SQL_ROW) {
        sqlite3_int64 tot = d->a.column_int64(q, 0), sn = d->a.column_int64(q, 1);
        sqlite3_int64 rn = d->a.column_int64(q, 5), ru = d->a.column_int64(q, 6);
        add(&b, "Local capture summary (download cache excluded): total=%" PRId64
                " | HTU21D valid=%" PRId64 " (T min/avg/max=%.2f/%.2f/%.2f C)"
                " | RC522 reads=%" PRId64 " (unique cards=%" PRId64 ")\n",
            tot, sn, d->a.column_int64(q, 2) / 100.0, d->a.column_int64(q, 3) / 100.0,
            d->a.column_int64(q, 4) / 100.0, rn, ru);
    }
    if (q) { d->a.finalize(q); q = NULL; }
    if (!prepare(d, "SELECT received_utc,device_id,session,sequence,sht_temp,sht_rh,sht_status,rfid_status,rfid_uid,rfid_sak,flags,uptime_ms,sync_state FROM (SELECT received_utc,device_id,session,sequence,sht_temp,sht_rh,sht_status,rfid_status,rfid_uid,rfid_sak,flags,uptime_ms,sync_state FROM samples UNION ALL SELECT received_utc,device_id,session,sequence,sht_temp,sht_rh,sht_status,rfid_status,rfid_uid,rfid_sak,flags,uptime_ms,sync_state FROM remote_samples r WHERE r.owner_id=?3 AND NOT EXISTS(SELECT 1 FROM samples l WHERE l.device_id=r.device_id AND l.session=r.session AND l.sequence=r.sequence)) WHERE received_utc>=?1 AND received_utc<?2 ORDER BY received_utc,device_id,session,sequence", &q) ||
        !bind_text(d, q, 1, from) || !bind_text(d, q, 2, to) || !bind_text(d, q, 3, owner))
        goto done;
    add(&b, "UTC | device | session/seq | HTU T/RH | status H/R | RFID UID (SAK) | flags | uptime | sync\n");
    while (b.ok && (rc = d->a.step(q)) == SQL_ROW) {
        const char *u = column(d, q, 8);
        add(&b, "%s | %s | %s/%s | %" PRId64 "/%" PRId64 " | %" PRId64 "/%" PRId64 " | %s (0x%02" PRIX64 ") | %" PRId64 " | %" PRId64 " | %s\n",
            column(d, q, 0), column(d, q, 1), column(d, q, 2), column(d, q, 3),
            d->a.column_int64(q, 4), d->a.column_int64(q, 5),
            d->a.column_int64(q, 6), d->a.column_int64(q, 7),
            u[0] ? u : "-", (uint64_t)d->a.column_int64(q, 9),
            d->a.column_int64(q, 10), d->a.column_int64(q, 11),
            d->a.column_int64(q, 12) == 1 ? "synced" : d->a.column_int64(q, 12) == 2 ? "rejected" : "pending");
    }
    ok = b.ok && rc == SQL_DONE;
done:
    if (q) d->a.finalize(q);
    pthread_mutex_unlock(&d->storage);
    if (!ok) {
        const char *msg = b.ok ? "Local query failed" : "[truncated: use narrower UTC range]";
        size_t len = strlen(msg);
        if (capacity > len + 1) {
            size_t pos = b.n;
            if (pos + len + 1 > capacity) pos = capacity - len - 1;
            memcpy(output + pos, msg, len + 1);
        }
    }
    return ok;
}

void da_db_status(da_db *d, char *output, size_t capacity) {
    sqlite3_stmt *q = NULL;
    char message[192];
    unsigned count;
    unsigned long refused;
    sqlite3_int64 pending = 0, synced = 0, rejected = 0, unbound = 0;
    bool ok = false;
    if (!output || !capacity) return;
    if (!d) { snprintf(output, capacity, "Database unavailable"); return; }
    pthread_mutex_lock(&d->state);
    snprintf(message, sizeof message, "%s", d->message);
    count = d->count;
    refused = d->refused;
    pthread_mutex_unlock(&d->state);
    pthread_mutex_lock(&d->storage);
    if (prepare(d, "SELECT COALESCE(SUM(sync_state=0),0),COALESCE(SUM(sync_state=1),0),COALESCE(SUM(sync_state=2),0),COALESCE(SUM(owner_id IS NULL),0) FROM samples", &q) &&
        d->a.step(q) == SQL_ROW) {
        pending = d->a.column_int64(q, 0);
        synced = d->a.column_int64(q, 1);
        rejected = d->a.column_int64(q, 2);
        unbound = d->a.column_int64(q, 3);
        ok = true;
    }
    if (q) d->a.finalize(q);
    pthread_mutex_unlock(&d->storage);
    {
        buffer out = {output, 0, capacity, true};
        add(&out, "%s; volatile queue=%u/%u; refused=%lu; pending=%" PRId64 " synced=%" PRId64
                  " rejected=%" PRId64 " unbound=%" PRId64 "%s; temperatures/RH are x100",
            message, count, QMAX, refused, pending, synced, rejected, unbound,
            ok ? "" : " (cache read failed)");
    }
}

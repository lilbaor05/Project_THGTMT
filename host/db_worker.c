#ifndef __USE_MINGW_ANSI_STDIO
#define __USE_MINGW_ANSI_STDIO 1
#endif
#include <stdbool.h>
#include <string.h>
#define WIN32_LEAN_AND_MEAN
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0602
#endif
#include <windows.h>
#if defined(__GNUC__) && !defined(__MINGW64_VERSION_MAJOR)
#define DA_DYNAMIC_WINHTTP 1
typedef LPVOID HINTERNET;
typedef WORD INTERNET_PORT;
typedef int INTERNET_SCHEME;
#define INTERNET_SCHEME_HTTPS 2
#define WINHTTP_ACCESS_TYPE_DEFAULT_PROXY 0
#define WINHTTP_NO_PROXY_NAME NULL
#define WINHTTP_NO_PROXY_BYPASS NULL
#define WINHTTP_NO_REFERER NULL
#define WINHTTP_DEFAULT_ACCEPT_TYPES NULL
#define WINHTTP_FLAG_SECURE 0x00800000
#define WINHTTP_OPTION_REDIRECT_POLICY 88
#define WINHTTP_OPTION_REDIRECT_POLICY_NEVER 0
#define WINHTTP_QUERY_STATUS_CODE 19
#define WINHTTP_QUERY_FLAG_NUMBER 0x20000000
#define WINHTTP_HEADER_NAME_BY_INDEX NULL
#define WINHTTP_NO_HEADER_INDEX NULL
typedef struct {
    DWORD dwStructSize;
    LPWSTR lpszScheme; DWORD dwSchemeLength;
    INTERNET_SCHEME nScheme;
    LPWSTR lpszHostName; DWORD dwHostNameLength;
    INTERNET_PORT nPort;
    LPWSTR lpszUserName; DWORD dwUserNameLength;
    LPWSTR lpszPassword; DWORD dwPasswordLength;
    LPWSTR lpszUrlPath; DWORD dwUrlPathLength;
    LPWSTR lpszExtraInfo; DWORD dwExtraInfoLength;
} URL_COMPONENTS;
WINBASEAPI ULONGLONG WINAPI GetTickCount64(void);
typedef struct {
    HMODULE dll;
    BOOL (WINAPI *CrackUrl)(LPCWSTR, DWORD, DWORD, URL_COMPONENTS *);
    HINTERNET (WINAPI *Open)(LPCWSTR, DWORD, LPCWSTR, LPCWSTR, DWORD);
    BOOL (WINAPI *SetTimeouts)(HINTERNET, int, int, int, int);
    HINTERNET (WINAPI *Connect)(HINTERNET, LPCWSTR, INTERNET_PORT, DWORD);
    HINTERNET (WINAPI *OpenRequest)(HINTERNET, LPCWSTR, LPCWSTR, LPCWSTR, LPCWSTR, LPCWSTR *, DWORD);
    BOOL (WINAPI *SetOption)(HINTERNET, DWORD, LPVOID, DWORD);
    BOOL (WINAPI *SendRequest)(HINTERNET, LPCWSTR, DWORD, LPVOID, DWORD, DWORD, DWORD_PTR);
    BOOL (WINAPI *ReceiveResponse)(HINTERNET, LPVOID);
    BOOL (WINAPI *QueryHeaders)(HINTERNET, DWORD, LPCWSTR, LPVOID, LPDWORD, LPDWORD);
    BOOL (WINAPI *ReadData)(HINTERNET, LPVOID, DWORD, LPDWORD);
    BOOL (WINAPI *CloseHandle)(HINTERNET);
} winhttp_api;
static winhttp_api g_wh;
static bool winhttp_ready(void) {
    if (g_wh.dll) return g_wh.CloseHandle != NULL;
    g_wh.dll = LoadLibraryExW(L"winhttp.dll", NULL, 0x00000800);
    if (!g_wh.dll) return false;
#define WHL(f, n) do { FARPROC fp = GetProcAddress(g_wh.dll, n); if (!fp) return false; memcpy(&g_wh.f, &fp, sizeof fp); } while (0)
    WHL(CrackUrl, "WinHttpCrackUrl"); WHL(Open, "WinHttpOpen"); WHL(SetTimeouts, "WinHttpSetTimeouts");
    WHL(Connect, "WinHttpConnect"); WHL(OpenRequest, "WinHttpOpenRequest"); WHL(SetOption, "WinHttpSetOption");
    WHL(SendRequest, "WinHttpSendRequest"); WHL(ReceiveResponse, "WinHttpReceiveResponse");
    WHL(QueryHeaders, "WinHttpQueryHeaders"); WHL(ReadData, "WinHttpReadData"); WHL(CloseHandle, "WinHttpCloseHandle");
#undef WHL
    return true;
}
#define WinHttpCrackUrl g_wh.CrackUrl
#define WinHttpOpen g_wh.Open
#define WinHttpSetTimeouts g_wh.SetTimeouts
#define WinHttpConnect g_wh.Connect
#define WinHttpOpenRequest g_wh.OpenRequest
#define WinHttpSetOption g_wh.SetOption
#define WinHttpSendRequest g_wh.SendRequest
#define WinHttpReceiveResponse g_wh.ReceiveResponse
#define WinHttpQueryHeaders g_wh.QueryHeaders
#define WinHttpReadData g_wh.ReadData
#define WinHttpCloseHandle g_wh.CloseHandle
#else
#include <winhttp.h>
static bool winhttp_ready(void) { return true; }
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <stdint.h>
#include "db_worker.h"
#ifdef _MSC_VER
#pragma comment(lib, "winhttp.lib")
#endif
#ifndef LOAD_LIBRARY_SEARCH_SYSTEM32
#define LOAD_LIBRARY_SEARCH_SYSTEM32 0x00000800
#endif

static void secure_zero(void *memory, size_t size) {
    volatile unsigned char *p=(volatile unsigned char *)memory;
    while(size--)*p++=0;
}
/* winsqlite3 exposes the SQLite C ABI; no import library is required. */
typedef struct sqlite3 sqlite3;
typedef struct sqlite3_stmt sqlite3_stmt;
typedef __int64 sqlite3_int64;
#define SQL_OK 0
#define SQL_ROW 100
#define SQL_DONE 101
#define SQL_TRANSIENT ((void (WINAPI *)(void *))-1)
#define QMAX 256
#define KEYMAX 4096
#define PASSMAX 1024
#define BODYMAX 131072

typedef struct {
    int (WINAPI *open16)(const void *, sqlite3 **);
    int (WINAPI *close)(sqlite3 *);
    int (WINAPI *exec)(sqlite3 *, const char *, int (WINAPI *)(void *, int, char **, char **), void *, char **);
    int (WINAPI *prepare)(sqlite3 *, const char *, int, sqlite3_stmt **, const char **);
    int (WINAPI *step)(sqlite3_stmt *);
    int (WINAPI *finalize)(sqlite3_stmt *);
    int (WINAPI *text)(sqlite3_stmt *, int, const char *, int, void (WINAPI *)(void *));
    int (WINAPI *integer)(sqlite3_stmt *, int, int);
    int (WINAPI *int64)(sqlite3_stmt *, int, sqlite3_int64);
    const unsigned char *(WINAPI *column_text)(sqlite3_stmt *, int);
    sqlite3_int64 (WINAPI *column_int64)(sqlite3_stmt *, int);
    int (WINAPI *busy)(sqlite3 *, int);
} sql_api;
typedef struct { da_sample s; char utc[25], owner[37]; } queued;
typedef struct {
    wchar_t host[256]; INTERNET_PORT port;
    char key[KEYMAX], email[320], password[PASSMAX];
} online_config;
struct da_db {
    HMODULE dll; sql_api a; sqlite3 *sql;
    CRITICAL_SECTION state, storage;
    HANDLE wake, thread; volatile LONG stop;
    queued queue[QMAX]; unsigned first, count;
    unsigned long refused; unsigned generation;
    bool desired, configured, read_pending; online_config config;
    char read_from[25], read_to[25]; unsigned read_offset;
    char owner[37], message[192];
};
typedef struct { char *p; size_t n, cap; bool ok; } buffer;
static void add(buffer *b, const char *fmt, ...) {
    int n; va_list ap;
    if (!b->ok) return;
    va_start(ap, fmt); n = vsnprintf(b->p + b->n, b->cap - b->n, fmt, ap); va_end(ap);
    if (n < 0 || (size_t)n >= b->cap - b->n) { b->ok = false; b->p[b->cap-1] = 0; }
    else b->n += (size_t)n;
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
static void status(da_db *d, const char *s) {
    EnterCriticalSection(&d->state);
    snprintf(d->message, sizeof d->message, "%s", s);
    LeaveCriticalSection(&d->state);
}
static bool current(da_db *d, unsigned g) {
    bool yes;
    EnterCriticalSection(&d->state);
    yes = !d->stop && d->desired && d->generation == g;
    LeaveCriticalSection(&d->state); return yes;
}
static bool prepare(da_db *d, const char *s, sqlite3_stmt **q) {
    *q = NULL; return d->a.prepare(d->sql,s,-1,q,NULL) == SQL_OK;
}
static bool bind(da_db *d, sqlite3_stmt *q, int i, const char *s) {
    return d->a.text(q,i,s,-1,SQL_TRANSIENT) == SQL_OK;
}
static bool exec(da_db *d, const char *s) { return d->a.exec(d->sql,s,NULL,NULL,NULL) == SQL_OK; }
static const char *column(da_db *d, sqlite3_stmt *q, int i) {
    const unsigned char *s = d->a.column_text(q,i); return s ? (const char *)s : "";
}
static void stamp(char out[25]) {
    SYSTEMTIME t; GetSystemTime(&t);
    snprintf(out,25,"%04u-%02u-%02uT%02u:%02u:%02u.%03uZ",t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond,t.wMilliseconds);
}
static bool utc_valid(const char *s) {
    SYSTEMTIME t; FILETIME ft; int i;
    if (!s || strlen(s)!=24) return false;
    for (i=0;i<24;i++) {
        if (i==4 || i==7) { if(s[i]!='-') return false; }
        else if (i==10) { if(s[i]!='T') return false; }
        else if (i==13 || i==16) { if(s[i]!=':') return false; }
        else if (i==19) { if(s[i]!='.') return false; }
        else if (i==23) { if(s[i]!='Z') return false; }
        else if (s[i]<'0'||s[i]>'9') return false;
    }
    memset(&t,0,sizeof t); t.wYear=(WORD)atoi(s); t.wMonth=(WORD)atoi(s+5); t.wDay=(WORD)atoi(s+8);
    t.wHour=(WORD)atoi(s+11); t.wMinute=(WORD)atoi(s+14); t.wSecond=(WORD)atoi(s+17); t.wMilliseconds=(WORD)atoi(s+20);
    return SystemTimeToFileTime(&t,&ft)!=0;
}
static bool uuid_valid(const char *s) {
    int i; if(strlen(s)!=36) return false;
    for(i=0;i<36;i++) if(i==8||i==13||i==18||i==23) { if(s[i]!='-') return false; }
    else if(!((s[i]>='0'&&s[i]<='9')||(s[i]>='a'&&s[i]<='f')||(s[i]>='A'&&s[i]<='F'))) return false;
    return true;
}
/* A bounded recursive JSON recognizer. It validates the entire response, not
 * substring matches (e.g. user.id cannot be confused with identities[].id). */
typedef struct { const char *p, *end; unsigned depth; bool ok; } parser;
static void ws(parser *p) { while(p->p<p->end && (*p->p==' '||*p->p=='\r'||*p->p=='\n'||*p->p=='\t')) p->p++; }
static int hexval(char c) { if(c>='0'&&c<='9')return c-'0'; if(c>='a'&&c<='f')return c-'a'+10; if(c>='A'&&c<='F')return c-'A'+10; return -1; }
static bool str(parser *p, char *out, size_t cap) {
    size_t n=0; bool fit=true;
    ws(p); if(p->p==p->end||*p->p++!='"')return p->ok=false;
    while(p->p<p->end) {
        unsigned c=(unsigned char)*p->p++;
        if(c=='"') { if(out && cap)out[n<cap?n:cap-1]=0; return fit; }
        if(c<32)return p->ok=false;
        if(c=='\\') {
            if(p->p==p->end)return p->ok=false;
            c=(unsigned char)*p->p++;
            if(c=='u') {
                unsigned v=0; int i,h;
                for(i=0;i<4;i++) { if(p->p==p->end||(h=hexval(*p->p++))<0)return p->ok=false; v=(v<<4)|(unsigned)h; }
                /* Auth fields are ASCII. Unicode in unrelated fields is skipped. */
                c=v; if(out && (v<32||v>126))fit=false;
            } else if(c=='b') c='\b'; else if(c=='f')c='\f'; else if(c=='n')c='\n'; else if(c=='r')c='\r'; else if(c=='t')c='\t';
            else if(c!='"'&&c!='\\'&&c!='/')return p->ok=false;
        }
        if(out) { if(n+1<cap)out[n]=(char)c; else fit=false; }
        n++;
    }
    return p->ok=false;
}
static bool value(parser *p);
static bool compound(parser *p, bool object) {
    char end=object?'}':']'; ws(p); p->p++;
    if(++p->depth>24)return p->ok=false;
    ws(p); if(p->p<p->end&&*p->p==end) { p->p++; p->depth--; return true; }
    for(;;) {
        if(object) { if(!str(p,NULL,0))return false; ws(p); if(p->p==p->end||*p->p++!=':')return p->ok=false; }
        if(!value(p))return false;
        ws(p);
        if(p->p==p->end)return p->ok=false;
        if(*p->p==end) { p->p++; p->depth--; return true; }
        if(*p->p++!=',')return p->ok=false;
    }
}
static bool value(parser *p) {
    const char *start; size_t n; ws(p); if(p->p==p->end)return p->ok=false;
    if(*p->p=='{')return compound(p,true);
    if(*p->p=='[')return compound(p,false);
    if(*p->p=='"')return str(p,NULL,0);
    start=p->p;
    if(*p->p=='-'||(*p->p>='0'&&*p->p<='9')) {
        if(*p->p=='-')p->p++;
        if(p->p==p->end)return p->ok=false;
        if(*p->p=='0')p->p++; else { if(*p->p<'1'||*p->p>'9')return p->ok=false; while(p->p<p->end&&*p->p>='0'&&*p->p<='9')p->p++; }
        if(p->p<p->end&&*p->p=='.') { p->p++; start=p->p; while(p->p<p->end&&*p->p>='0'&&*p->p<='9')p->p++; if(start==p->p)return p->ok=false; }
        if(p->p<p->end&&(*p->p=='e'||*p->p=='E')) { p->p++; if(p->p<p->end&&(*p->p=='+'||*p->p=='-'))p->p++; start=p->p; while(p->p<p->end&&*p->p>='0'&&*p->p<='9')p->p++; if(start==p->p)return p->ok=false; }
        return true;
    }
    while(p->p<p->end&&*p->p>='a'&&*p->p<='z')p->p++;
    n=(size_t)(p->p-start);
    return (n==4&&(!memcmp(start,"true",4)||!memcmp(start,"null",4)))||(n==5&&!memcmp(start,"false",5)) ? true : (p->ok=false);
}
/* Get one immediate object member after validating JSON; reject duplicate keys. */
static bool member(const char *s, size_t len, const char *key, const char **v, size_t *n) {
    parser p={s,s+len,0,true}; bool found=false; char k[128];
    ws(&p); if(p.p==p.end||*p.p++!='{')return false; ws(&p);
    if(p.p<p.end&&*p.p=='}')return false;
    for(;;) {
        bool match; const char *start;
        if(!str(&p,k,sizeof k))return false;
        match=!strcmp(k,key); ws(&p);
        if(p.p==p.end||*p.p++!=':')return false;
        ws(&p); start=p.p;
        if(!value(&p))return false;
        if(match) { if(found)return false; found=true; *v=start; *n=(size_t)(p.p-start); }
        ws(&p); if(p.p==p.end)return false;
        if(*p.p=='}') { p.p++; ws(&p); return found && p.p==p.end; }
        if(*p.p++!=',')return false;
    }
}
static bool string_member(const char *s,size_t len,const char *key,char *out,size_t cap) {
    const char *v; size_t n; parser p;
    if(!member(s,len,key,&v,&n))return false;
    p.p=v;p.end=v+n;p.depth=0;p.ok=true; return str(&p,out,cap)&&p.p==p.end;
}
static bool token_safe(const char *s) {
    const unsigned char *p=(const unsigned char *)s; if(!*p)return false;
    for(;*p;p++)if(*p<=32||*p>=127)return false;
    return true;
}
static bool public_key(const char *key) {
    const char *p,*end;char decoded[2048],role[32];size_t n=0;unsigned acc=0,bits=0;
    if(!token_safe(key))return false;
    if(!strncmp(key,"sb_publishable_",15))return strlen(key)>15;
    /* Legacy anon JWT project keys remain supported, but never service_role
     * or new sb_secret keys. This is classification, not JWT verification. */
    p=strchr(key,'.');if(!p)return false;p++;end=strchr(p,'.');if(!end)return false;
    for(;p<end;p++) {
        unsigned v;char ch=*p;
        if(ch>='A'&&ch<='Z')v=(unsigned)(ch-'A');
        else if(ch>='a'&&ch<='z')v=(unsigned)(ch-'a'+26);
        else if(ch>='0'&&ch<='9')v=(unsigned)(ch-'0'+52);
        else if(ch=='-')v=62;else if(ch=='_')v=63;else return false;
        acc=(acc<<6)|v;bits+=6;
        if(bits>=8) {bits-=8;if(n+1>=sizeof decoded)return false;decoded[n++]=(char)((acc>>bits)&255);}
    }
    decoded[n]=0;
    return !memchr(decoded,0,n)&&string_member(decoded,n,"role",role,sizeof role)&&!strcmp(role,"anon");
}
static bool origin(const wchar_t *url, online_config *c) {
    URL_COMPONENTS u; size_t len; const wchar_t *p;
    if(!winhttp_ready()||!url||(len=wcslen(url))>1024||len<9)return false;
    for(p=url;*p;p++)if(*p<=32||*p==L'\\')return false;
    memset(&u,0,sizeof u); u.dwStructSize=sizeof u;
    u.dwHostNameLength=u.dwUserNameLength=u.dwPasswordLength=u.dwUrlPathLength=u.dwExtraInfoLength=(DWORD)-1;
    if(!WinHttpCrackUrl(url,0,0,&u)||u.nScheme!=INTERNET_SCHEME_HTTPS||!u.dwHostNameLength||u.dwHostNameLength>=256||u.dwUserNameLength||u.dwPasswordLength||u.dwExtraInfoLength)return false;
    if(u.dwUrlPathLength && !(u.dwUrlPathLength==1&&u.lpszUrlPath[0]==L'/'))return false;
    memcpy(c->host,u.lpszHostName,u.dwHostNameLength*sizeof(wchar_t)); c->host[u.dwHostNameLength]=0;c->port=u.nPort;return true;
}
/* Synchronous handles belong exclusively to the worker. Close/offline signal
 * cancellation; each operation has a timeout and response reads a total deadline.
 * Never close a WinHTTP handle concurrently with another thread using it. */
static int http(da_db *d,unsigned gen,const online_config *c,const wchar_t *path,
                const char *token,const char *body,char *response,size_t cap) {
    HINTERNET session=NULL,conn=NULL,req=NULL; wchar_t *headers=NULL;
    char *ascii=NULL; DWORD code=0,n=sizeof code,got; size_t used=0,hcap=KEYMAX+17000;
    int result=0; ULONGLONG start=GetTickCount64(); buffer b;
    if(!winhttp_ready()||!current(d,gen))return 0;
    ascii=(char *)calloc(hcap,1);headers=(wchar_t *)calloc(hcap,sizeof(wchar_t));
    if(!ascii||!headers)goto done;
    b.p=ascii;b.n=0;b.cap=hcap;b.ok=true;
    add(&b,"Content-Type: application/json\r\napikey: %s\r\n",c->key);
    if(token)add(&b,"Authorization: Bearer %s\r\n",token);
    if(body&&wcsstr(path,L"/rest/v1/"))add(&b,"Prefer: resolution=ignore-duplicates,return=minimal\r\n");
    if(!b.ok||!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,ascii,-1,headers,(int)hcap))goto done;
    session=WinHttpOpen(L"DoAnLocalCache/1.0",WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,WINHTTP_NO_PROXY_NAME,WINHTTP_NO_PROXY_BYPASS,0);
    if(!session)goto done;
    if(!WinHttpSetTimeouts(session,5000,5000,5000,5000))goto done;
    conn=WinHttpConnect(session,c->host,c->port,0); if(!conn)goto done;
    req=WinHttpOpenRequest(conn,body?L"POST":L"GET",path,NULL,WINHTTP_NO_REFERER,WINHTTP_DEFAULT_ACCEPT_TYPES,WINHTTP_FLAG_SECURE); if(!req)goto done;
    /* Redirects may otherwise forward credentials outside the configured origin. */
    { DWORD policy=WINHTTP_OPTION_REDIRECT_POLICY_NEVER;
      if(!WinHttpSetOption(req,WINHTTP_OPTION_REDIRECT_POLICY,&policy,sizeof policy))goto done; }
    if(!current(d,gen)||!WinHttpSendRequest(req,headers,(DWORD)-1,(void *)body,body?(DWORD)strlen(body):0,body?(DWORD)strlen(body):0,0))goto done;
    if(!current(d,gen)||GetTickCount64()-start>20000||!WinHttpReceiveResponse(req,NULL))goto done;
    if(!WinHttpQueryHeaders(req,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,WINHTTP_HEADER_NAME_BY_INDEX,&code,&n,WINHTTP_NO_HEADER_INDEX))goto done;
    for(;;) {
        if(!current(d,gen)||GetTickCount64()-start>20000)goto done;
        if(used+1>=cap)goto done;
        if(!WinHttpReadData(req,response+used,(DWORD)((cap-used-1)>4096?4096:(cap-used-1)),&got))goto done;
        if(!got)break;
        if(memchr(response+used,0,got))goto done;
        used+=got;
    }
    response[used]=0;result=(int)code;
done:
    if(req)WinHttpCloseHandle(req);if(conn)WinHttpCloseHandle(conn);if(session)WinHttpCloseHandle(session);
    if(ascii) { secure_zero(ascii,hcap);free(ascii); } if(headers) { secure_zero(headers,hcap*sizeof(wchar_t));free(headers); }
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
static bool save_sample(da_db *d,const queued *v) {
    sqlite3_stmt *q; bool ok; char dev[17],sess[11],seq[11],uid_hex[21]; const da_sample *s=&v->s;
    snprintf(dev,sizeof dev,"%08lx%08lx",(unsigned long)(s->device_id>>32),(unsigned long)(s->device_id&0xffffffffu));
    snprintf(sess,sizeof sess,"%lu",(unsigned long)s->session);snprintf(seq,sizeof seq,"%lu",(unsigned long)s->sequence);
    uid_to_hex(s->rfid_uid,s->rfid_uid_len,uid_hex);
    if(!prepare(d,"INSERT INTO samples(device_id,session,sequence,received_utc,sht_temp,sht_rh,sht_status,rfid_status,rfid_uid_len,rfid_uid,rfid_sak,flags,uptime_ms,owner_id) VALUES(?,?,?,?,?,?,?,?,?,?,?,?,?,NULLIF(?,'')) ON CONFLICT(device_id,session,sequence) DO NOTHING",&q))return false;
    ok=bind(d,q,1,dev)&&bind(d,q,2,sess)&&bind(d,q,3,seq)&&bind(d,q,4,v->utc)&&d->a.integer(q,5,s->sht_temp)==SQL_OK&&d->a.integer(q,6,s->sht_rh)==SQL_OK&&d->a.integer(q,7,s->sht_status)==SQL_OK&&d->a.integer(q,8,s->rfid_status)==SQL_OK&&d->a.integer(q,9,s->rfid_uid_len)==SQL_OK&&bind(d,q,10,uid_hex)&&d->a.integer(q,11,s->rfid_sak)==SQL_OK&&d->a.integer(q,12,s->flags)==SQL_OK&&d->a.int64(q,13,s->uptime_ms)==SQL_OK&&bind(d,q,14,v->owner)&&d->a.step(q)==SQL_DONE;
    d->a.finalize(q);return ok;
}
/* Leave a failed disk write at the head, so it can be retried without drops. */
static bool drain(da_db *d) {
    unsigned limit=QMAX; bool ok=true;
    EnterCriticalSection(&d->storage);
    while(limit--) {
        queued v;
        EnterCriticalSection(&d->state);
        if(!d->count) { LeaveCriticalSection(&d->state);break; }
        v=d->queue[d->first];LeaveCriticalSection(&d->state);
        if(!save_sample(d,&v)) { ok=false;status(d,"Local write failed; queue retained, check disk space");break; }
        EnterCriticalSection(&d->state);d->first=(d->first+1)%QMAX;d->count--;LeaveCriticalSection(&d->state);
    }
    LeaveCriticalSection(&d->storage);return ok;
}
/* Identity is sticky on disk. Owned rows are never rebound on an account change. */
static bool associate(da_db *d,const char *owner) {
    sqlite3_stmt *q=NULL;bool ok=false;
    EnterCriticalSection(&d->storage);
    if(!exec(d,"BEGIN IMMEDIATE"))goto done;
    if(!prepare(d,"UPDATE samples SET owner_id=? WHERE owner_id IS NULL",&q))goto rollback;
    if(!bind(d,q,1,owner)||d->a.step(q)!=SQL_DONE)goto rollback;
    d->a.finalize(q);q=NULL;
    if(!prepare(d,"INSERT INTO meta(key,value) VALUES('last_owner',?) ON CONFLICT(key) DO UPDATE SET value=excluded.value",&q))goto rollback;
    if(!bind(d,q,1,owner)||d->a.step(q)!=SQL_DONE)goto rollback;
    d->a.finalize(q);q=NULL;
    ok=exec(d,"COMMIT");
    if(!ok)exec(d,"ROLLBACK");
    else {
        unsigned i;
        /* Hold storage until queued unowned admissions are stamped too: a
         * concurrent enqueue cannot leave a first-login row for a later user. */
        EnterCriticalSection(&d->state);
        snprintf(d->owner,sizeof d->owner,"%s",owner);
        for(i=0;i<d->count;i++) {
            queued *v=&d->queue[(d->first+i)%QMAX];
            if(!v->owner[0])snprintf(v->owner,sizeof v->owner,"%s",owner);
        }
        LeaveCriticalSection(&d->state);
    }
    goto done;
rollback: if(q)d->a.finalize(q);exec(d,"ROLLBACK");
done: LeaveCriticalSection(&d->storage);return ok;
}
static bool auth_response(const char *response,char *access,char *refresh,char *owner,ULONGLONG *expiry) {
    const char *v,*u;size_t n,un,i;unsigned long seconds=0;
    if(!string_member(response,strlen(response),"access_token",access,16384)||!token_safe(access)||!string_member(response,strlen(response),"refresh_token",refresh,4096)||!token_safe(refresh)||!member(response,strlen(response),"user",&u,&un)||!string_member(u,un,"id",owner,37)||!uuid_valid(owner)||!member(response,strlen(response),"expires_in",&v,&n)||!n||n>7)return false;
    for(i=0;i<n;i++) { if(v[i]<'0'||v[i]>'9')return false; seconds=seconds*10+(unsigned)(v[i]-'0'); }
    if(!seconds||seconds>604800)return false;
    *expiry=GetTickCount64()+(ULONGLONG)seconds*1000;return true;
}
/* One row per request: ack applies to exactly this durable row, never a queue
 * snapshot or an entire batch. Malformed permanent 4xx goes to a visible dead letter. */
static int upload(da_db *d,unsigned gen,const online_config *c,const char *access,const char *owner,char *reply) {
    sqlite3_stmt *q=NULL; sqlite3_int64 id=0; char body[2048]; buffer b={body,0,sizeof body,true};int code=0,rc;
    EnterCriticalSection(&d->storage);
    if(!prepare(d,"SELECT id,device_id,session,sequence,received_utc,sht_temp,sht_rh,sht_status,rfid_status,rfid_uid_len,rfid_uid,rfid_sak,flags,uptime_ms FROM samples WHERE owner_id=? AND sync_state=0 ORDER BY id LIMIT 1",&q)||!bind(d,q,1,owner))goto local_fail;
    rc=d->a.step(q);
    if(rc==SQL_DONE) { d->a.finalize(q);LeaveCriticalSection(&d->storage);return -1; }
    if(rc!=SQL_ROW)goto local_fail;
    id=d->a.column_int64(q,0);
    add(&b,"{\"owner_id\":");json_string(&b,owner);
    add(&b,",\"device_id\":");json_string(&b,column(d,q,1));add(&b,",\"session\":");json_string(&b,column(d,q,2));
    add(&b,",\"sequence\":");json_string(&b,column(d,q,3));add(&b,",\"received_utc\":");json_string(&b,column(d,q,4));
    add(&b,",\"sht_temp\":%lld,\"sht_rh\":%lld,\"sht_status\":%lld,\"rfid_status\":%lld,\"rfid_uid_len\":%lld,\"rfid_uid\":",d->a.column_int64(q,5),d->a.column_int64(q,6),d->a.column_int64(q,7),d->a.column_int64(q,8),d->a.column_int64(q,9));
    json_string(&b,column(d,q,10));
    add(&b,",\"rfid_sak\":%lld,\"flags\":%lld,\"uptime_ms\":%lld}",d->a.column_int64(q,11),d->a.column_int64(q,12),d->a.column_int64(q,13));
    d->a.finalize(q);q=NULL;LeaveCriticalSection(&d->storage);
    if(!b.ok)return 0;
    code=http(d,gen,c,L"/rest/v1/samples?on_conflict=owner_id,device_id,session,sequence",access,body,reply,BODYMAX);
    if(!current(d,gen))return 0;
    if((code>=200&&code<300)||(code>=400&&code<500&&code!=401&&code!=403&&code!=408&&code!=429)) {
        bool success=code>=200&&code<300,ok;
        EnterCriticalSection(&d->storage);
        ok=prepare(d,"UPDATE samples SET sync_state=?,last_http=? WHERE id=? AND owner_id=? AND sync_state=0",&q);
        if(ok)ok=d->a.integer(q,1,success?1:2)==SQL_OK&&d->a.integer(q,2,code)==SQL_OK&&d->a.int64(q,3,id)==SQL_OK&&bind(d,q,4,owner)&&d->a.step(q)==SQL_DONE;
        if(q)d->a.finalize(q);
    LeaveCriticalSection(&d->storage);
        if(!ok) { status(d,"Local acknowledgement failed; idempotent retry pending");return 0; }
        if(!success)status(d,"Remote rejected row; retained locally as rejected");
    }
    return code;
local_fail:
    if(q)d->a.finalize(q);
    LeaveCriticalSection(&d->storage);status(d,"Local outbox read failed");return 0;
}
static bool number_member(const char *s,size_t len,const char *key,sqlite3_int64 min,sqlite3_int64 max,sqlite3_int64 *out) {
    const char *v;size_t n,i=0;bool neg=false;sqlite3_int64 x=0;
    if(!member(s,len,key,&v,&n)||!n||n>12)return false;
    if(v[0]=='-'){neg=true;i++;}if(i==n)return false;
    for(;i<n;i++){if(v[i]<'0'||v[i]>'9')return false;x=x*10+v[i]-'0';}
    if(neg)x=-x;
    if(x<min||x>max)return false;
    *out=x;return true;
}
static bool decimal32(const char *s) {
    unsigned long long n=0;size_t i,len=strlen(s);
    if(!len||len>10||(len>1&&s[0]=='0'))return false;
    for(i=0;i<len;i++){if(s[i]<'0'||s[i]>'9')return false;n=n*10+(unsigned)(s[i]-'0');}
    return n<=4294967295ULL;
}
static bool remote_time(const char *in,char out[25]) {
    size_t n=strlen(in),i=19,j=0;
    if(n<20)return false;
    memcpy(out,in,19);out[19]='.';memcpy(out+20,"000Z",5);
    if(in[i]=='.'){i++;while(in[i]>='0'&&in[i]<='9'){if(j<3)out[20+j]=in[i];j++;i++;}if(!j||j>6)return false;}
    if(strcmp(in+i,"Z")&&strcmp(in+i,"+00:00"))return false;
    return utc_valid(out);
}
/* A separate owner-keyed download cache cannot overwrite locally captured or
 * pending data. Single-row pages work even with a server's very small row cap. */
static bool cache_remote(da_db *d,const char *object,size_t len,const char *owner,const char *from,const char *to) {
    char user[37],dev[17],sess[11],seq[11],time[40],utc[25],uid_hex[21];sqlite3_int64 nums[8];int i;sqlite3_stmt *q=NULL;bool ok=false;
    static const char *names[]={"sht_temp","sht_rh","sht_status","rfid_status","rfid_uid_len","rfid_sak","flags","uptime_ms"};
    static const sqlite3_int64 mins[]={-32768,0,0,0,0,0,0,0};
    static const sqlite3_int64 maxs[]={32767,65535,255,255,10,255,255,4294967295LL};
    if(!string_member(object,len,"owner_id",user,sizeof user)||strcmp(user,owner)||!string_member(object,len,"device_id",dev,sizeof dev)||strlen(dev)!=16||!string_member(object,len,"session",sess,sizeof sess)||!decimal32(sess)||!string_member(object,len,"sequence",seq,sizeof seq)||!decimal32(seq)||!string_member(object,len,"received_utc",time,sizeof time)||!remote_time(time,utc)||strcmp(utc,from)<0||strcmp(utc,to)>=0||!string_member(object,len,"rfid_uid",uid_hex,sizeof uid_hex))return false;
    for(i=0;i<16;i++)if(!((dev[i]>='0'&&dev[i]<='9')||(dev[i]>='a'&&dev[i]<='f')))return false;
    for(i=0;i<8;i++)if(!number_member(object,len,names[i],mins[i],maxs[i],&nums[i]))return false;
    if(!hex_uid_valid(uid_hex,nums[4]))return false;
    EnterCriticalSection(&d->storage);
    if(!prepare(d,"INSERT INTO remote_samples(device_id,session,sequence,received_utc,sht_temp,sht_rh,sht_status,rfid_status,rfid_uid_len,rfid_uid,rfid_sak,flags,uptime_ms,owner_id,sync_state,last_http) VALUES(?,?,?,?,?,?,?,?,?,?,?,?,?,?,1,200) ON CONFLICT(owner_id,device_id,session,sequence) DO NOTHING",&q))goto done;
    ok=bind(d,q,1,dev)&&bind(d,q,2,sess)&&bind(d,q,3,seq)&&bind(d,q,4,utc)&&
       d->a.int64(q,5,nums[0])==SQL_OK&&d->a.int64(q,6,nums[1])==SQL_OK&&d->a.int64(q,7,nums[2])==SQL_OK&&
       d->a.int64(q,8,nums[3])==SQL_OK&&d->a.int64(q,9,nums[4])==SQL_OK&&bind(d,q,10,uid_hex)&&
       d->a.int64(q,11,nums[5])==SQL_OK&&d->a.int64(q,12,nums[6])==SQL_OK&&d->a.int64(q,13,nums[7])==SQL_OK&&
       bind(d,q,14,owner)&&d->a.step(q)==SQL_DONE;
done:if(q)d->a.finalize(q);
    LeaveCriticalSection(&d->storage);return ok;
}
static int download(da_db *d,unsigned gen,const online_config *c,const char *access,const char *owner,char *reply) {
    char from[25],to[25],path[1200];wchar_t wide[1200];unsigned offset;int code;parser p;const char *start;size_t n;bool empty=false;
    EnterCriticalSection(&d->state);
    if(!d->read_pending){LeaveCriticalSection(&d->state);return -1;}
    memcpy(from,d->read_from,25);memcpy(to,d->read_to,25);offset=d->read_offset;LeaveCriticalSection(&d->state);
    snprintf(path,sizeof path,"/rest/v1/samples?select=owner_id,device_id,session,sequence,received_utc,sht_temp,sht_rh,sht_status,rfid_status,rfid_uid_len,rfid_uid,rfid_sak,flags,uptime_ms&owner_id=eq.%s&received_utc=gte.%s&received_utc=lt.%s&order=received_utc.asc,device_id.asc,session.asc,sequence.asc&limit=1&offset=%u",owner,from,to,offset);
    if(!MultiByteToWideChar(CP_UTF8,0,path,-1,wide,1200))return 0;
    code=http(d,gen,c,wide,access,NULL,reply,BODYMAX);
    if(!current(d,gen))return 0;
    if(code>=200&&code<300) {
        p.p=reply;p.end=reply+strlen(reply);p.depth=0;p.ok=true;ws(&p);
        if(p.p==p.end||*p.p++!='[')goto malformed;
        ws(&p);
        if(p.p<p.end&&*p.p==']'){empty=true;p.p++;}
        else {start=p.p;if(!value(&p))goto malformed;n=(size_t)(p.p-start);ws(&p);if(p.p==p.end||*p.p++!=']')goto malformed;ws(&p);if(p.p!=p.end||!cache_remote(d,start,n,owner,from,to))goto malformed;}
        ws(&p);if(p.p!=p.end)goto malformed;
        EnterCriticalSection(&d->state);
        if(d->generation==gen&&d->read_pending){d->read_offset++;if(empty||d->read_offset>=1000)d->read_pending=false;}
        LeaveCriticalSection(&d->state);
        if(empty)status(d,"Remote download complete; Query local DB to view cached rows");
        else if(offset+1>=1000)status(d,"Download capped at 1000 rows; use a narrower UTC range");
        else status(d,"Downloading owner-scoped remote cache");
    } else if(code>=300&&code<500&&code!=401&&code!=408&&code!=429) {
        EnterCriticalSection(&d->state);if(d->generation==gen)d->read_pending=false;LeaveCriticalSection(&d->state);status(d,"Remote download rejected; request stopped");
    }
    return code;
malformed:
    EnterCriticalSection(&d->state);if(d->generation==gen)d->read_pending=false;LeaveCriticalSection(&d->state);status(d,"Remote download stopped: malformed row/response or cache write failure");return 422;
}
static DWORD backoff(unsigned *failures) {
    DWORD base; if(*failures<7)(*failures)++;base=1000u<<( *failures-1 );if(base>60000)base=60000;
    return base+(DWORD)(GetTickCount64()%1000);
}
static DWORD WINAPI worker(void *arg) {
    da_db *d=(da_db *)arg;online_config c;unsigned gen=0,failures=0;bool active=false,authed=false,refreshing=false,refreshed401=false;
    char *reply=(char *)malloc(BODYMAX),*access=(char *)calloc(16384,1),*refresh=(char *)calloc(4096,1),owner[37]={0};
    ULONGLONG expiry=0,next=0;DWORD wait=1000;
    memset(&c,0,sizeof c);
    if(!reply||!access||!refresh) { status(d,"Worker allocation failed; submissions refused");InterlockedExchange(&d->stop,1);goto done; }
    while(!d->stop) {
        bool changed=false,local_ok;ULONGLONG now;int code;
        local_ok=drain(d);now=GetTickCount64();
        EnterCriticalSection(&d->state);
        if(gen!=d->generation) {
            gen=d->generation;secure_zero(&c,sizeof c);active=d->desired&&d->configured;
            if(active)c=d->config;
            secure_zero(d->config.password,sizeof d->config.password);
            changed=true;
        }
        LeaveCriticalSection(&d->state);
        if(changed) { secure_zero(access,16384);secure_zero(refresh,4096);owner[0]=0;authed=false;refreshing=false;refreshed401=false;next=0;failures=0; }
        if(!local_ok) { wait=1000;goto waiting; }
        if(!active||!current(d,gen)) { wait=1000;goto waiting; }
        if(now<next) { wait=(DWORD)((next-now)>1000?1000:next-now);goto waiting; }
        if(!authed || expiry<=now+30000) {
            char body[PASSMAX*6+4096*6+2048];buffer b={body,0,sizeof body,true};
            refreshing=authed;
            add(&b,"{");
            if(refreshing) { add(&b,"\"refresh_token\":");json_string(&b,refresh); }
            else { add(&b,"\"email\":");json_string(&b,c.email);add(&b,",\"password\":");json_string(&b,c.password); }
            add(&b,"}");
            code=b.ok?http(d,gen,&c,refreshing?L"/auth/v1/token?grant_type=refresh_token":L"/auth/v1/token?grant_type=password",NULL,body,reply,BODYMAX):0;
            secure_zero(body,sizeof body);
            if(!current(d,gen))continue;
            if(code>=200&&code<300) {
                secure_zero(c.password,sizeof c.password);
                char newowner[37];
                if(!auth_response(reply,access,refresh,newowner,&expiry)||(refreshing&&strcmp(owner,newowner))) {
                    status(d,"Invalid authentication response; enable online to sign in again");active=false;goto waiting;
                }
                /* Queue items with no prior identity must reach disk before binding. */
                if(!drain(d)) { active=false;status(d,"Identity binding blocked by local write failure; sign in again");goto waiting; }
                EnterCriticalSection(&d->state);
                if(d->generation!=gen||!d->desired||d->stop) { LeaveCriticalSection(&d->state);continue; }
                /* storage->state is the normal lock order; release state before SQL. */
                LeaveCriticalSection(&d->state);
                if(!associate(d,newowner)) { active=false;status(d,"Cannot persist account ownership; sign in again");goto waiting; }
                EnterCriticalSection(&d->state);
                if(d->generation==gen&&d->desired)snprintf(d->owner,sizeof d->owner,"%s",newowner);
                LeaveCriticalSection(&d->state);
                snprintf(owner,sizeof owner,"%s",newowner);authed=true;failures=0;next=0;status(d,"Online; authenticated, local outbox enabled");
            } else {
                /* Keep credentials only while a transient login is pending;
                 * clear immediately after successful or permanent authentication. */
                if(code==0||code==408||code==429||code>=500) { next=now+backoff(&failures);status(d,"Authentication delayed; local collection continues"); }
                else { secure_zero(c.password,sizeof c.password);active=false;status(d,"Authentication paused; explicitly enable online to sign in again"); }
            }
            secure_zero(reply,BODYMAX);wait=1000;goto waiting;
        }
        code=download(d,gen,&c,access,owner,reply);
        if(code==-1)code=upload(d,gen,&c,access,owner,reply);
        secure_zero(reply,BODYMAX);
        if(code==401) {
            /* One forced refresh only: persistent 401 must not form an auth loop. */
            if(refreshed401) {active=false;status(d,"Online paused: repeated unauthorized response; sign in again");}
            else {refreshed401=true;expiry=0;next=0;status(d,"Access expired; refreshing authentication");}
        } else if(code==403) { active=false;status(d,"Online paused: authorization/RLS denied; sign in again"); }
        else if(code==0||code==408||code==429||code>=500) { next=now+backoff(&failures);status(d,"Upload delayed; durable outbox retained"); }
        else if(code>=300&&code<400) { active=false;status(d,"Online paused: redirects are forbidden"); }
        else { if(code>=200&&code<300)refreshed401=false;failures=0;next=code==-1?now+2000:0; }
        wait=code>0&&next==0?0:1000;
waiting:
        if(!d->stop)WaitForSingleObject(d->wake,wait);
    }
    drain(d);
done:
    secure_zero(&c,sizeof c);
    if(access){secure_zero(access,16384);free(access);}if(refresh){secure_zero(refresh,4096);free(refresh);}if(reply){secure_zero(reply,BODYMAX);free(reply);}return 0;
}

da_db *da_db_open(const wchar_t *path) {
    da_db *d;sqlite3_stmt *q=NULL;bool loaded=true;
    if(!path||!*path)return NULL;
    d=(da_db *)calloc(1,sizeof *d);if(!d)return NULL;
    InitializeCriticalSection(&d->state);InitializeCriticalSection(&d->storage);
    d->dll=LoadLibraryExW(L"winsqlite3.dll",NULL,LOAD_LIBRARY_SEARCH_SYSTEM32);if(!d->dll)goto fail;
#define LOAD(field,name) do { FARPROC fp=GetProcAddress(d->dll,name); if(!fp)loaded=false; else memcpy(&d->a.field,&fp,sizeof fp); } while(0)
    LOAD(open16,"sqlite3_open16");LOAD(close,"sqlite3_close");LOAD(exec,"sqlite3_exec");LOAD(prepare,"sqlite3_prepare_v2");LOAD(step,"sqlite3_step");LOAD(finalize,"sqlite3_finalize");LOAD(text,"sqlite3_bind_text");LOAD(integer,"sqlite3_bind_int");LOAD(int64,"sqlite3_bind_int64");LOAD(column_text,"sqlite3_column_text");LOAD(column_int64,"sqlite3_column_int64");LOAD(busy,"sqlite3_busy_timeout");
#undef LOAD
    if(!loaded||d->a.open16(path,&d->sql)!=SQL_OK)goto fail;
    d->a.busy(d->sql,250);
    if(prepare(d,"SELECT 1 FROM pragma_table_info('samples') WHERE name='dht_status'",&q)&&d->a.step(q)==SQL_ROW) {
        d->a.finalize(q);q=NULL;
        (void)exec(d,"DROP TABLE IF EXISTS samples; DROP TABLE IF EXISTS remote_samples;");
    }
    if(q){d->a.finalize(q);q=NULL;}
    if(!exec(d,"PRAGMA journal_mode=WAL; PRAGMA synchronous=FULL; CREATE TABLE IF NOT EXISTS samples(id INTEGER PRIMARY KEY,device_id TEXT NOT NULL,session TEXT NOT NULL,sequence TEXT NOT NULL,received_utc TEXT NOT NULL,sht_temp INTEGER NOT NULL,sht_rh INTEGER NOT NULL,sht_status INTEGER NOT NULL,rfid_status INTEGER NOT NULL,rfid_uid_len INTEGER NOT NULL,rfid_uid TEXT NOT NULL,rfid_sak INTEGER NOT NULL,flags INTEGER NOT NULL,uptime_ms INTEGER NOT NULL,owner_id TEXT,sync_state INTEGER NOT NULL DEFAULT 0,last_http INTEGER NOT NULL DEFAULT 0,UNIQUE(device_id,session,sequence)); CREATE INDEX IF NOT EXISTS samples_time ON samples(received_utc); CREATE INDEX IF NOT EXISTS samples_outbox ON samples(owner_id,sync_state,id); CREATE TABLE IF NOT EXISTS meta(key TEXT PRIMARY KEY,value TEXT NOT NULL);"))goto fail;
    if(!exec(d,"CREATE TABLE IF NOT EXISTS remote_samples(device_id TEXT NOT NULL,session TEXT NOT NULL,sequence TEXT NOT NULL,received_utc TEXT NOT NULL,sht_temp INTEGER NOT NULL,sht_rh INTEGER NOT NULL,sht_status INTEGER NOT NULL,rfid_status INTEGER NOT NULL,rfid_uid_len INTEGER NOT NULL,rfid_uid TEXT NOT NULL,rfid_sak INTEGER NOT NULL,flags INTEGER NOT NULL,uptime_ms INTEGER NOT NULL,owner_id TEXT NOT NULL,sync_state INTEGER NOT NULL,last_http INTEGER NOT NULL,UNIQUE(owner_id,device_id,session,sequence)); CREATE INDEX IF NOT EXISTS remote_time ON remote_samples(owner_id,received_utc);"))goto fail;
    if(!prepare(d,"SELECT value FROM meta WHERE key='last_owner'",&q))goto fail;
    { int rc=d->a.step(q);if(rc==SQL_ROW) { const char *s=column(d,q,0);if(!uuid_valid(s)) {d->a.finalize(q);goto fail;}snprintf(d->owner,sizeof d->owner,"%s",s); }else if(rc!=SQL_DONE){d->a.finalize(q);goto fail;} }
    d->a.finalize(q);q=NULL;
    snprintf(d->message,sizeof d->message,"Offline; local cache only (Enable online to sign in)");
    d->wake=CreateEventW(NULL,FALSE,FALSE,NULL);if(!d->wake)goto fail;
    d->thread=CreateThread(NULL,0,worker,d,0,NULL);if(!d->thread)goto fail;
    return d;
fail:
    if(d->wake)CloseHandle(d->wake);
    if(d->sql&&d->a.close)d->a.close(d->sql);
    if(d->dll)FreeLibrary(d->dll);
    DeleteCriticalSection(&d->storage);DeleteCriticalSection(&d->state);secure_zero(d,sizeof *d);free(d);return NULL;
}
void da_db_close(da_db *d) {
    if(!d)return;
    InterlockedExchange(&d->stop,1);SetEvent(d->wake);WaitForSingleObject(d->thread,INFINITE);
    /* On an unrecoverable disk error, admitted volatile queue entries cannot be
     * made durable. Callers should monitor status and stop collection on refusal. */
    CloseHandle(d->thread);CloseHandle(d->wake);d->a.close(d->sql);FreeLibrary(d->dll);
    DeleteCriticalSection(&d->storage);DeleteCriticalSection(&d->state);secure_zero(d,sizeof *d);free(d);
}
bool da_db_enqueue_at(da_db *d,const da_sample *s,const char *utc) {
    queued *v; if(!d||!s||!utc_valid(utc))return false;
    EnterCriticalSection(&d->state);
    if(d->stop||d->count==QMAX) { d->refused++;snprintf(d->message,sizeof d->message,"Submission refused: worker stopped or bounded queue full");LeaveCriticalSection(&d->state);return false; }
    v=&d->queue[(d->first+d->count)%QMAX];v->s=*s;memcpy(v->utc,utc,25);snprintf(v->owner,sizeof v->owner,"%s",d->owner);d->count++;
    LeaveCriticalSection(&d->state);SetEvent(d->wake);return true;
}
bool da_db_enqueue(da_db *d,const da_sample *s) {
    char utc[25]; stamp(utc); return da_db_enqueue_at(d,s,utc);
}
bool da_db_store_at(da_db *d,const da_sample *s,const char *utc) {
    queued v;bool ok;
    if(!d||!s||!utc_valid(utc))return false;
    v.s=*s;memcpy(v.utc,utc,25);
    EnterCriticalSection(&d->state);snprintf(v.owner,sizeof v.owner,"%s",d->owner);LeaveCriticalSection(&d->state);
    EnterCriticalSection(&d->storage);ok=save_sample(d,&v);LeaveCriticalSection(&d->storage);
    return ok;
}
bool da_db_online(da_db *d,const wchar_t *url,const char *key,const char *email,const char *password) {
    online_config c;bool ok;
    if(!d)return false;
    memset(&c,0,sizeof c);
    if(!key||!email||!password||!*email||!*password||strlen(key)>=sizeof c.key||strlen(email)>=sizeof c.email||strlen(password)>=sizeof c.password||!public_key(key)||!origin(url,&c)) {status(d,"Online request refused: invalid HTTPS origin or credentials length");return false;}
    snprintf(c.key,sizeof c.key,"%s",key);snprintf(c.email,sizeof c.email,"%s",email);snprintf(c.password,sizeof c.password,"%s",password);
    EnterCriticalSection(&d->state);ok=!d->stop;
    if(ok) {secure_zero(&d->config,sizeof d->config);d->config=c;d->configured=true;d->desired=true;d->read_pending=false;d->generation++;snprintf(d->message,sizeof d->message,"Online requested; authentication pending");}
    LeaveCriticalSection(&d->state);secure_zero(&c,sizeof c);if(ok)SetEvent(d->wake);return ok;
}
void da_db_offline(da_db *d) {
    if(!d)return;
    EnterCriticalSection(&d->state);d->desired=false;d->read_pending=false;d->generation++;secure_zero(&d->config,sizeof d->config);d->configured=false;snprintf(d->message,sizeof d->message,"Offline; local cache continues");LeaveCriticalSection(&d->state);SetEvent(d->wake);
}
bool da_db_refresh_remote(da_db *d,const char *from,const char *to) {
    bool ok;
    if(!d||!utc_valid(from)||!utc_valid(to)||strcmp(from,to)>=0)return false;
    EnterCriticalSection(&d->state);ok=!d->stop&&d->desired&&!d->read_pending;
    if(ok){memcpy(d->read_from,from,25);memcpy(d->read_to,to,25);d->read_offset=0;d->read_pending=true;snprintf(d->message,sizeof d->message,"Owner-scoped remote download queued");}
    LeaveCriticalSection(&d->state);if(ok)SetEvent(d->wake);return ok;
}
bool da_db_query(da_db *d,const char *from,const char *to,char *output,size_t capacity) {
    sqlite3_stmt *q=NULL;buffer b;int rc=SQL_DONE;bool ok=false;char owner[37];
    if(!output||!capacity)return false;
    output[0]=0;
    if(!d||!utc_valid(from)||!utc_valid(to)||strcmp(from,to)>0) {snprintf(output,capacity,"Invalid UTC bounds (use YYYY-MM-DDTHH:MM:SS.mmmZ)");return false;}
    b.p=output;b.n=0;b.cap=capacity;b.ok=true;
    EnterCriticalSection(&d->state);snprintf(owner,sizeof owner,"%s",d->owner);LeaveCriticalSection(&d->state);
    EnterCriticalSection(&d->storage);
    if(prepare(d,"SELECT COUNT(*),COALESCE(SUM(sht_status=1),0),COALESCE(MIN(CASE WHEN sht_status=1 THEN sht_temp END),0),COALESCE(CAST(ROUND(AVG(CASE WHEN sht_status=1 THEN sht_temp END)) AS INTEGER),0),COALESCE(MAX(CASE WHEN sht_status=1 THEN sht_temp END),0),COALESCE(SUM(rfid_status=1),0),COUNT(DISTINCT CASE WHEN rfid_status=1 THEN rfid_uid END) FROM samples WHERE received_utc>=? AND received_utc<?",&q)&&bind(d,q,1,from)&&bind(d,q,2,to)&&d->a.step(q)==SQL_ROW) {
        sqlite3_int64 tot=d->a.column_int64(q,0),sn=d->a.column_int64(q,1),rn=d->a.column_int64(q,5),ru=d->a.column_int64(q,6);
        add(&b,"Local capture summary (download cache excluded): total=%lld | HTU21D valid=%lld (T min/avg/max=%.2f/%.2f/%.2f C) | RC522 reads=%lld (unique cards=%lld)\r\n",
            tot,sn,d->a.column_int64(q,2)/100.0,d->a.column_int64(q,3)/100.0,d->a.column_int64(q,4)/100.0,rn,ru);
    }
    if(q){d->a.finalize(q);q=NULL;}
    if(!prepare(d,"SELECT received_utc,device_id,session,sequence,sht_temp,sht_rh,sht_status,rfid_status,rfid_uid,rfid_sak,flags,uptime_ms,sync_state FROM (SELECT received_utc,device_id,session,sequence,sht_temp,sht_rh,sht_status,rfid_status,rfid_uid,rfid_sak,flags,uptime_ms,sync_state FROM samples UNION ALL SELECT received_utc,device_id,session,sequence,sht_temp,sht_rh,sht_status,rfid_status,rfid_uid,rfid_sak,flags,uptime_ms,sync_state FROM remote_samples r WHERE r.owner_id=?3 AND NOT EXISTS(SELECT 1 FROM samples l WHERE l.device_id=r.device_id AND l.session=r.session AND l.sequence=r.sequence)) WHERE received_utc>=?1 AND received_utc<?2 ORDER BY received_utc,device_id,session,sequence",&q)||!bind(d,q,1,from)||!bind(d,q,2,to)||!bind(d,q,3,owner))goto done;
    add(&b,"UTC | device | session/seq | HTU T/RH | status H/R | RFID UID (SAK) | flags | uptime | sync\r\n");
    while(b.ok&&(rc=d->a.step(q))==SQL_ROW) {
        const char *u=column(d,q,8);
        add(&b,"%s | %s | %s/%s | %lld/%lld | %lld/%lld | %s (0x%02llX) | %lld | %lld | %s\r\n",
            column(d,q,0),column(d,q,1),column(d,q,2),column(d,q,3),
            d->a.column_int64(q,4),d->a.column_int64(q,5),
            d->a.column_int64(q,6),d->a.column_int64(q,7),
            u[0]?u:"-",d->a.column_int64(q,9),
            d->a.column_int64(q,10),d->a.column_int64(q,11),
            d->a.column_int64(q,12)==1?"synced":d->a.column_int64(q,12)==2?"rejected":"pending");
    }
    ok=b.ok&&rc==SQL_DONE;
done:
    if(q)d->a.finalize(q);
    LeaveCriticalSection(&d->storage);
    if(!ok) { const char *msg=b.ok?"Local query failed":"[truncated: use narrower UTC range]";size_t len=strlen(msg);if(capacity>len+1){size_t pos=b.n;if(pos+len+1>capacity)pos=capacity-len-1;memcpy(output+pos,msg,len+1);} }
    return ok;
}
void da_db_status(da_db *d,char *output,size_t capacity) {
    sqlite3_stmt *q=NULL;char message[192];unsigned count;unsigned long refused;sqlite3_int64 pending=0,synced=0,rejected=0,unbound=0;bool ok=false;
    if(!output||!capacity)return;
    if(!d){snprintf(output,capacity,"Database unavailable");return;}
    EnterCriticalSection(&d->state);snprintf(message,sizeof message,"%s",d->message);count=d->count;refused=d->refused;LeaveCriticalSection(&d->state);
    EnterCriticalSection(&d->storage);
    if(prepare(d,"SELECT COALESCE(SUM(sync_state=0),0),COALESCE(SUM(sync_state=1),0),COALESCE(SUM(sync_state=2),0),COALESCE(SUM(owner_id IS NULL),0) FROM samples",&q)&&d->a.step(q)==SQL_ROW) {pending=d->a.column_int64(q,0);synced=d->a.column_int64(q,1);rejected=d->a.column_int64(q,2);unbound=d->a.column_int64(q,3);ok=true;}
    if(q)d->a.finalize(q);
    LeaveCriticalSection(&d->storage);
    { buffer out={output,0,capacity,true};
      add(&out,"%s; volatile queue=%u/%u; refused=%lu; pending=%lld synced=%lld rejected=%lld unbound=%lld%s; temperatures/RH are x100",message,count,QMAX,refused,pending,synced,rejected,unbound,ok?"":" (cache read failed)");
    }
}

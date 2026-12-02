#ifndef DA_DB_WORKER_H
#define DA_DB_WORKER_H
#include <stdbool.h>
#include <stddef.h>
#include <wchar.h>
#include "../common/protocol.h"

typedef struct da_db da_db;
da_db *da_db_open(const wchar_t *path);
void da_db_close(da_db *db);
/* True means admitted to the bounded worker queue, not yet committed to disk.
 * False is a visible refusal: the caller must retain/retry the sample. */
bool da_db_enqueue(da_db *db, const da_sample *sample);
/* Preserve UART reception time through backpressure. canonical UTC .mmmZ. */
bool da_db_enqueue_at(da_db *db, const da_sample *sample, const char *received_utc);
/* Shutdown-only synchronous durable fallback; never performs network I/O. */
bool da_db_store_at(da_db *db, const da_sample *sample, const char *received_utc);
/* Call only after the user explicitly enables online mode. No HTTP on caller. */
bool da_db_online(da_db *db, const wchar_t *url, const char *anon_key,
                  const char *email, const char *password);
void da_db_offline(da_db *db);
/* Queued authenticated download, at most 1000 owner-scoped rows per request.
 * Call Query local DB after status completes; false means offline/busy/invalid. */
bool da_db_refresh_remote(da_db *db, const char *from_utc, const char *to_utc);
/* Local cache only. UTC bounds must be canonical YYYY-MM-DDTHH:MM:SS.mmmZ.
 * Range is [from,to); false also means insufficient output capacity. */
bool da_db_query(da_db *db, const char *from_utc, const char *to_utc,
                 char *output, size_t capacity);
void da_db_status(da_db *db, char *output, size_t capacity);
#endif

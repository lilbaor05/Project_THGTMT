#define _POSIX_C_SOURCE 200809L
#include "serial_linux.h"

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>

#define QUEUE_SIZE 16
#define UI_LIMIT 32
#define DB_RETRY_SIZE 128
#define ACK_MS 1500ULL
#define PING_MS 5000ULL
#define WATCHDOG_MS 16000ULL

static uint64_t tick_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000ULL + (uint64_t)(ts.tv_nsec / 1000000L);
}

typedef struct {
    int kind; /* 1=connect, 2=disconnect, 3=configure */
    char port[128];
    da_config config;
} command;

typedef struct {
    da_sample sample;
    char utc[25];
} received_sample;

struct da_serial {
    pthread_t thread;
    bool thread_started;
    int wake_pipe[2];
    int com_fd;
    pthread_mutex_t lock;
    da_serial_event_cb callback;
    void *user_data;
    da_db *db;
    command queue[QUEUE_SIZE];
    unsigned first, count;
    atomic_int stop;
    atomic_int outstanding;
    atomic_int config_busy;
    da_serial_state state;
    da_parser parser;
    uint16_t sequence, request_seq, ping_seq;
    uint8_t request_type, request_payload[DA_CONFIG_SIZE];
    size_t request_length;
    unsigned retries;
    bool request_active;
    uint64_t request_at, ping_at, pong_at;
    received_sample db_retry[DB_RETRY_SIZE];
    unsigned db_first, db_count;
};

static void wake_worker(da_serial *s) {
    uint8_t b = 1;
    if (s->wake_pipe[1] >= 0) {
        ssize_t r = write(s->wake_pipe[1], &b, 1);
        (void)r;
    }
}

static void drain_wake_pipe(da_serial *s) {
    uint8_t buf[64];
    while (read(s->wake_pipe[0], buf, sizeof buf) > 0) {}
}

static void post_event(da_serial *s, const da_serial_event *value) {
    da_serial_event *copy = NULL;
    da_serial_event_cb cb = NULL;
    void *ud = NULL;
    pthread_mutex_lock(&s->lock);
    if (s->callback && atomic_load(&s->outstanding) < UI_LIMIT) {
        copy = (da_serial_event *)malloc(sizeof(*copy));
        if (copy) {
            *copy = *value;
            atomic_fetch_add(&s->outstanding, 1);
            cb = s->callback;
            ud = s->user_data;
        }
    }
    if (cb && copy) cb(copy, ud);
    pthread_mutex_unlock(&s->lock);
}

static void note(da_serial *s, const char *text) {
    da_serial_event e;
    memset(&e, 0, sizeof e);
    e.kind = DA_SERIAL_NOTE;
    snprintf(e.text, sizeof e.text, "%s", text);
    pthread_mutex_lock(&s->lock);
    snprintf(s->state.status, sizeof s->state.status, "%s", text);
    pthread_mutex_unlock(&s->lock);
    post_event(s, &e);
}

static void close_port(da_serial *s, const char *why) {
    if (s->com_fd >= 0) {
        close(s->com_fd);
        s->com_fd = -1;
    }
    memset(&s->parser, 0, sizeof s->parser);
    s->request_active = false;
    atomic_store(&s->config_busy, 0);
    pthread_mutex_lock(&s->lock);
    s->state.connected = false;
    s->first = s->count = 0;
    pthread_mutex_unlock(&s->lock);
    note(s, why);
}

static bool write_all(int fd, const uint8_t *data, size_t len) {
    size_t sent = 0;
    uint64_t deadline = tick_ms() + 200ULL;
    while (sent < len) {
        ssize_t n = write(fd, data + sent, len - sent);
        if (n > 0) {
            sent += (size_t)n;
            continue;
        }
        if (n < 0 && errno == EINTR) continue;
        if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
            uint64_t now = tick_ms();
            struct pollfd pfd;
            int prc;
            if (now >= deadline) return false;
            pfd.fd = fd;
            pfd.events = POLLOUT;
            pfd.revents = 0;
            prc = poll(&pfd, 1, (int)(deadline - now));
            if (prc <= 0 || (pfd.revents & (POLLERR | POLLHUP | POLLNVAL))) return false;
            continue;
        }
        return false;
    }
    return true;
}

static bool send_frame(da_serial *s, uint8_t type, uint16_t seq, const uint8_t *data, size_t n) {
    uint8_t bytes[DA_MAX_FRAME];
    size_t length = da_encode(type, seq, data, n, bytes, sizeof bytes);
    if (!length || s->com_fd < 0 || !write_all(s->com_fd, bytes, length)) {
        close_port(s, "Serial write failed. Check the cable, then reconnect.");
        return false;
    }
    return true;
}

static void begin_request(da_serial *s, uint8_t type, const da_config *config) {
    s->request_type = type;
    s->request_seq = ++s->sequence;
    s->request_length = config ? DA_CONFIG_SIZE : 0;
    if (config) da_config_pack(config, s->request_payload);
    s->retries = 0;
    s->request_at = tick_ms();
    s->request_active = true;
    atomic_store(&s->config_busy, 1);
    if (send_frame(s, type, s->request_seq, s->request_payload, s->request_length)) {
        note(s, type == DA_GET_CONFIG
                    ? "Connected; reading device configuration..."
                    : "Waiting for configuration acknowledgement...");
    }
}

static void open_port(da_serial *s, const char *port) {
    struct termios tio;
    int fd;
    if (s->com_fd >= 0) {
        note(s, "Already connected. Disconnect before changing ports.");
        return;
    }
    fd = open(port, O_RDWR | O_NOCTTY | O_NONBLOCK);
    if (fd < 0) {
        char msg[256];
        if (errno == EACCES) {
            snprintf(msg, sizeof msg, "Permission denied opening %.64s. Add your user to the 'dialout' group.", port);
        } else {
            snprintf(msg, sizeof msg, "Cannot open %.64s (%.64s). Check device path and whether another app is using it.",
                     port, strerror(errno));
        }
        close_port(s, msg);
        return;
    }
    s->com_fd = fd;
    if (isatty(fd)) {
#ifdef TIOCEXCL
        (void)ioctl(fd, TIOCEXCL);
#endif
        if (tcgetattr(fd, &tio) != 0) {
            close_port(s, "Cannot read serial port settings.");
            return;
        }
        tio.c_iflag &= (tcflag_t)~(IGNBRK | BRKINT | PARMRK | ISTRIP | INLCR | IGNCR | ICRNL | IXON | IXOFF);
#ifdef IXANY
        tio.c_iflag &= (tcflag_t)~IXANY;
#endif
        tio.c_oflag &= (tcflag_t)~OPOST;
        tio.c_lflag &= (tcflag_t)~(ECHO | ECHONL | ICANON | ISIG | IEXTEN);
        tio.c_cflag &= (tcflag_t)~(CSIZE | PARENB | CSTOPB);
#ifdef CRTSCTS
        tio.c_cflag &= (tcflag_t)~CRTSCTS;
#endif
        tio.c_cflag |= (CS8 | CREAD | CLOCAL);
        tio.c_cc[VMIN] = 0;
        tio.c_cc[VTIME] = 0;
        cfsetispeed(&tio, B115200);
        cfsetospeed(&tio, B115200);
        if (tcsetattr(fd, TCSANOW, &tio) != 0) {
            close_port(s, "Cannot configure serial port (115200 8N1).");
            return;
        }
        tcflush(fd, TCIOFLUSH);
    }
    memset(&s->parser, 0, sizeof s->parser);
    pthread_mutex_lock(&s->lock);
    s->state.connected = true;
    pthread_mutex_unlock(&s->lock);
    s->ping_at = s->pong_at = tick_ms();
    begin_request(s, DA_GET_CONFIG, NULL);
}

static void retry_db(da_serial *s) {
    unsigned budget = 8;
    while (s->db_count && budget-- && s->db &&
           da_db_enqueue_at(s->db, &s->db_retry[s->db_first].sample, s->db_retry[s->db_first].utc)) {
        s->db_first = (s->db_first + 1) % DB_RETRY_SIZE;
        --s->db_count;
    }
    pthread_mutex_lock(&s->lock);
    s->state.db_backlog = s->db_count;
    pthread_mutex_unlock(&s->lock);
}

static void retain_sample(da_serial *s, const da_sample *sample) {
    struct timespec ts;
    struct tm tm;
    received_sample received;
    clock_gettime(CLOCK_REALTIME, &ts);
    gmtime_r(&ts.tv_sec, &tm);
    received.sample = *sample;
    snprintf(received.utc, sizeof received.utc, "%04u-%02u-%02uT%02u:%02u:%02u.%03uZ",
             (unsigned)(tm.tm_year + 1900) % 10000u, (unsigned)(tm.tm_mon + 1) % 100u,
             (unsigned)tm.tm_mday % 100u, (unsigned)tm.tm_hour % 100u,
             (unsigned)tm.tm_min % 100u, (unsigned)tm.tm_sec % 100u,
             (unsigned)(ts.tv_nsec / 1000000L) % 1000u);
    retry_db(s);
    if (!s->db_count && s->db && da_db_enqueue_at(s->db, sample, received.utc)) return;
    if (s->db && s->db_count < DB_RETRY_SIZE) {
        s->db_retry[(s->db_first + s->db_count) % DB_RETRY_SIZE] = received;
        ++s->db_count;
        pthread_mutex_lock(&s->lock);
        s->state.db_backlog = s->db_count;
        pthread_mutex_unlock(&s->lock);
    } else {
        pthread_mutex_lock(&s->lock);
        ++s->state.db_dropped;
        pthread_mutex_unlock(&s->lock);
    }
}

static void receive_message(da_serial *s, const da_message *m) {
    da_serial_event e;
    memset(&e, 0, sizeof e);
    if (m->type == DA_SAMPLE && da_sample_unpack(&e.sample, m->payload, m->length)) {
        e.kind = DA_SERIAL_SAMPLE;
        retain_sample(s, &e.sample);
        post_event(s, &e);
    } else if (m->type == DA_PONG && m->length == 0 && m->sequence == s->ping_seq) {
        s->pong_at = tick_ms();
    } else if (s->request_active && m->sequence == s->request_seq) {
        if (m->type == DA_CONFIG && da_config_unpack(&e.config, m->payload, m->length)) {
            s->request_active = false;
            atomic_store(&s->config_busy, 0);
            e.kind = DA_SERIAL_CONFIG;
            pthread_mutex_lock(&s->lock);
            s->state.config = e.config;
            ++s->state.config_revision;
            pthread_mutex_unlock(&s->lock);
            post_event(s, &e);
            note(s, "Connected; device configuration confirmed.");
        } else if (m->type == DA_NACK && m->length == 1) {
            char text[128];
            s->request_active = false;
            atomic_store(&s->config_busy, 0);
            snprintf(text, sizeof text, "Device rejected configuration request (code %u).",
                     (unsigned)m->payload[0]);
            note(s, text);
        }
    }
}

static void *serial_thread(void *arg) {
    da_serial *s = (da_serial *)arg;
    while (!atomic_load(&s->stop)) {
        command c;
        bool have = false;
        pthread_mutex_lock(&s->lock);
        if (s->count) {
            c = s->queue[s->first];
            s->first = (s->first + 1) % QUEUE_SIZE;
            --s->count;
            have = true;
        }
        pthread_mutex_unlock(&s->lock);

        if (have) {
            if (c.kind == 1) {
                open_port(s, c.port);
            } else if (c.kind == 2) {
                close_port(s, "Disconnected.");
            } else if (s->com_fd >= 0 && !s->request_active) {
                begin_request(s, DA_SET_CONFIG, &c.config);
            } else {
                atomic_store(&s->config_busy, s->request_active ? 1 : 0);
                note(s, "Configuration not sent: connect and wait for the current request.");
            }
        }

        if (s->com_fd >= 0) {
            struct pollfd pfds[2];
            int prc;
            uint64_t now;
            pfds[0].fd = s->wake_pipe[0];
            pfds[0].events = POLLIN;
            pfds[0].revents = 0;
            pfds[1].fd = s->com_fd;
            pfds[1].events = POLLIN;
            pfds[1].revents = 0;

            prc = poll(pfds, 2, 30);
            if (prc > 0) {
                if (pfds[0].revents & POLLIN) drain_wake_pipe(s);
                if (pfds[1].revents & (POLLERR | POLLHUP | POLLNVAL)) {
                    close_port(s, "Serial device removed or disconnected. Reconnect manually.");
                    continue;
                }
                if (pfds[1].revents & POLLIN) {
                    uint8_t bytes[256];
                    ssize_t n = read(s->com_fd, bytes, sizeof bytes);
                    if (n > 0) {
                        for (ssize_t i = 0; i < n; ++i) {
                            da_message m;
                            if (da_parser_push(&s->parser, bytes[i], &m)) receive_message(s, &m);
                        }
                    } else if (n == 0 || (errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR)) {
                        close_port(s, "Serial device removed or read failed. Reconnect manually.");
                        continue;
                    }
                }
            }

            now = tick_ms();
            if (s->request_active && now - s->request_at >= ACK_MS) {
                if (s->retries == 3) {
                    s->request_active = false;
                    atomic_store(&s->config_busy, 0);
                    note(s, "Configuration acknowledgement timed out after three retries; device state is unknown.");
                } else {
                    ++s->retries;
                    s->request_at = now;
                    if (!send_frame(s, s->request_type, s->request_seq, s->request_payload, s->request_length))
                        continue;
                }
            }
            if (now - s->pong_at >= WATCHDOG_MS) {
                close_port(s, "Device watchdog expired. Check the device and reconnect manually.");
                continue;
            }
            if (now - s->ping_at >= PING_MS) {
                s->ping_at = now;
                s->ping_seq = ++s->sequence;
                if (!send_frame(s, DA_PING, s->ping_seq, NULL, 0)) continue;
            }
        } else if (!have) {
            struct pollfd pfd;
            pfd.fd = s->wake_pipe[0];
            pfd.events = POLLIN;
            pfd.revents = 0;
            if (poll(&pfd, 1, s->db_count ? 100 : -1) > 0 && (pfd.revents & POLLIN)) {
                drain_wake_pipe(s);
            }
        }
        retry_db(s);
    }

    /* Durably drain the entire retry buffer on shutdown. */
    while (s->db_count && s->db) {
        received_sample *v = &s->db_retry[s->db_first];
        if (!da_db_store_at(s->db, &v->sample, v->utc)) {
            fprintf(stderr, "WARNING: Some received samples could not be saved during shutdown.\n");
            break;
        }
        s->db_first = (s->db_first + 1) % DB_RETRY_SIZE;
        --s->db_count;
    }
    close_port(s, "Stopped.");
    return NULL;
}

static bool enqueue(da_serial *s, const command *c) {
    bool accepted = false;
    if (!s) return false;
    if (pthread_mutex_trylock(&s->lock) != 0) return false;
    if (s->count < QUEUE_SIZE) {
        s->queue[(s->first + s->count) % QUEUE_SIZE] = *c;
        ++s->count;
        accepted = true;
    }
    pthread_mutex_unlock(&s->lock);
    if (accepted) wake_worker(s);
    return accepted;
}

da_serial *da_serial_create(da_serial_event_cb callback, void *user_data, da_db *db) {
    da_serial *s = (da_serial *)calloc(1, sizeof *s);
    int flags;
    if (!s) return NULL;
    pthread_mutex_init(&s->lock, NULL);
    s->com_fd = -1;
    s->wake_pipe[0] = s->wake_pipe[1] = -1;
    s->callback = callback;
    s->user_data = user_data;
    s->db = db;
    snprintf(s->state.status, sizeof s->state.status, "Disconnected.");
    if (pipe(s->wake_pipe) != 0) {
        da_serial_destroy(s);
        return NULL;
    }
    for (int i = 0; i < 2; ++i) {
        flags = fcntl(s->wake_pipe[i], F_GETFL, 0);
        if (flags >= 0) fcntl(s->wake_pipe[i], F_SETFL, flags | O_NONBLOCK);
        flags = fcntl(s->wake_pipe[i], F_GETFD, 0);
        if (flags >= 0) fcntl(s->wake_pipe[i], F_SETFD, flags | FD_CLOEXEC);
    }
    if (pthread_create(&s->thread, NULL, serial_thread, s) != 0) {
        da_serial_destroy(s);
        return NULL;
    }
    s->thread_started = true;
    return s;
}

bool da_serial_connect(da_serial *s, const char *port) {
    command c;
    size_t len;
    if (!s || !port) return false;
    len = strlen(port);
    if (len < 6 || len >= sizeof c.port || strncmp(port, "/dev/", 5) != 0) return false;
    if (strstr(port, "..") != NULL) return false;
    for (size_t i = 0; i < len; ++i) {
        unsigned char ch = (unsigned char)port[i];
        if (ch <= 32 || ch >= 127) return false;
    }
    memset(&c, 0, sizeof c);
    c.kind = 1;
    memcpy(c.port, port, len + 1);
    return enqueue(s, &c);
}

bool da_serial_disconnect(da_serial *s) {
    command c;
    memset(&c, 0, sizeof c);
    c.kind = 2;
    return enqueue(s, &c);
}

bool da_serial_configure(da_serial *s, const da_config *config) {
    command c;
    da_serial_state state;
    int expected = 0;
    if (!s || !da_config_valid(config) || !da_serial_state_get(s, &state) || !state.connected)
        return false;
    if (!atomic_compare_exchange_strong(&s->config_busy, &expected, 1))
        return false;
    memset(&c, 0, sizeof c);
    c.kind = 3;
    c.config = *config;
    if (enqueue(s, &c)) return true;
    atomic_store(&s->config_busy, 0);
    return false;
}

bool da_serial_state_get(da_serial *s, da_serial_state *state) {
    if (!s || !state) return false;
    if (pthread_mutex_trylock(&s->lock) != 0) return false;
    *state = s->state;
    state->pending = atomic_load(&s->config_busy) != 0;
    pthread_mutex_unlock(&s->lock);
    return true;
}

void da_serial_event_free(da_serial *s, da_serial_event *event) {
    free(event);
    if (s) atomic_fetch_sub(&s->outstanding, 1);
}

void da_serial_detach(da_serial *s) {
    if (!s) return;
    pthread_mutex_lock(&s->lock);
    s->callback = NULL;
    s->user_data = NULL;
    pthread_mutex_unlock(&s->lock);
    atomic_store(&s->stop, 1);
    wake_worker(s);
}

void da_serial_destroy(da_serial *s) {
    if (!s) return;
    da_serial_detach(s);
    if (s->thread_started) pthread_join(s->thread, NULL);
    if (s->wake_pipe[0] >= 0) close(s->wake_pipe[0]);
    if (s->wake_pipe[1] >= 0) close(s->wake_pipe[1]);
    pthread_mutex_destroy(&s->lock);
    free(s);
}

static int cmp_port(const void *a, const void *b) {
    return strcmp((const char *)a, (const char *)b);
}

size_t da_serial_list_ports(char ports[][64], size_t max_ports) {
    DIR *dir;
    struct dirent *ent;
    size_t count = 0;
    if (!ports || !max_ports) return 0;
    dir = opendir("/dev");
    if (!dir) return 0;
    while ((ent = readdir(dir)) != NULL && count < max_ports) {
        if (strncmp(ent->d_name, "ttyACM", 6) == 0 || strncmp(ent->d_name, "ttyUSB", 6) == 0) {
            if (snprintf(ports[count], 64, "/dev/%s", ent->d_name) < 64) {
                count++;
            }
        }
    }
    closedir(dir);
    if (count > 1) qsort(ports, count, 64, cmp_port);
    return count;
}

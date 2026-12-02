/* Original DoAn2026 application: HTU21D (I2C) + RC522 RFID (SPI) + LCD + UART + BLE. */
#include "app.h"
#include "protocol.h"
#include "sensors.h"
#include "sensor_math.h"
#include "sl_bluetooth.h"
#include "sl_iostream_init_usart_instances.h"
#include "sl_sleeptimer.h"
#include "em_system.h"
#include "sl_board_control.h"
#include "glib.h"
#include "dmd.h"
#include <stdio.h>
#include <string.h>

static da_config cfg = {1000u, 500u, 0u, 1u};
static da_parser parser;
static da_sample sample;
static GLIB_Context_t lcd;
static bool ready, measuring, lcd_ok, adv_ok, session_ok, was_valid;
static uint8_t adv_handle = 0xffu;
static uint32_t next_sample, last_lcd;
static int32_t filtered[2];
static uint8_t last_set[DA_CONFIG_SIZE];
static uint16_t last_set_seq;
static bool have_set;

static uint32_t now_ms(void) {
  uint64_t ms = 0;
  sl_sleeptimer_tick64_to_ms(sl_sleeptimer_get_tick_count64(), &ms);
  return (uint32_t)ms;
}

static void send_message(uint8_t type, uint16_t seq, const uint8_t *p, size_t n) {
  uint8_t frame[DA_MAX_FRAME];
  size_t len = da_encode(type, seq, p, n, frame, sizeof(frame));
  if (len) (void)sl_iostream_write(sl_iostream_vcom_handle, frame, len);
}

static void send_config(uint16_t seq) {
  uint8_t p[DA_CONFIG_SIZE];
  da_config_pack(&cfg, p);
  send_message(DA_CONFIG, seq, p, sizeof(p));
}

static void nack(uint16_t seq, uint8_t error) { send_message(DA_NACK, seq, &error, 1); }

static sl_status_t set_adv_interval(uint32_t ms) {
  uint32_t units = (ms * 8u) / 5u;
  return sl_bt_advertiser_set_timing(adv_handle, units, units, 0, 0);
}

static void update_adv(void) {
  /* 31-byte primary AD: flags(3), 128-bit service data(28).
   * Custom UUID 9716d472-766d-4dae-95e1-b6ac1d272026, little-endian on wire.
   * Service payload (10B): ver/filter(1), status(sht|rfid<<4)(1), T(2), RH(2),
   * rfid_uid_len(1), rfid_uid[0..2] or [0..3]:
   * Total 21 header + 10 = 31 bytes (packs HTU T, RH, statuses, uid_len, UID[0..2]). */
  uint8_t p[31] = {2, 1, 6, 27, 0x21, 0x26, 0x20, 0x27, 0x1d, 0xac, 0xb6, 0xe1, 0x95,
                   0xae, 0x4d, 0x6d, 0x76, 0x72, 0xd4, 0x16, 0x97};
  p[21] = (uint8_t)(DA_VERSION | (cfg.filter << 4));
  p[22] = (uint8_t)((sample.sht_status & 0x0Fu) | ((sample.rfid_status & 0x0Fu) << 4));
  da_put_u16(p + 23, (uint16_t)sample.sht_temp);
  da_put_u16(p + 25, sample.sht_rh);
  p[27] = sample.rfid_uid_len;
  p[28] = sample.rfid_uid[0];
  p[29] = sample.rfid_uid[1];
  p[30] = sample.rfid_uid[2];
  adv_ok = sl_bt_legacy_advertiser_set_data(adv_handle, 0, sizeof(p), p) == SL_STATUS_OK;
}

static void line(unsigned n, const char *s) {
  GLIB_drawStringOnLine(&lcd, s, n, GLIB_ALIGN_LEFT, 0, 0, true);
}

static void draw_lcd(void) {
  char b[32];
  GLIB_clear(&lcd);
  line(0, "DO AN 2026");
  snprintf(b, sizeof(b), "HTU T: %d.%02u C", sample.sht_temp / 100,
           (unsigned)(sample.sht_temp < 0 ? -sample.sht_temp : sample.sht_temp) % 100);
  line(1, b);
  snprintf(b, sizeof(b), "HTU RH: %u.%02u %%", sample.sht_rh / 100, sample.sht_rh % 100);
  line(2, b);
  snprintf(b, sizeof(b), "HTU status: %u", sample.sht_status);
  line(3, b);

  if (sample.rfid_status == DA_SENSOR_OK && sample.rfid_uid_len >= 4) {
    line(4, "RFID: CARD OK");
    if (sample.rfid_uid_len >= 7) {
      snprintf(b, sizeof(b), "UID:%02X%02X%02X%02X%02X%02X%02X",
               sample.rfid_uid[0], sample.rfid_uid[1], sample.rfid_uid[2], sample.rfid_uid[3],
               sample.rfid_uid[4], sample.rfid_uid[5], sample.rfid_uid[6]);
    } else {
      snprintf(b, sizeof(b), "UID: %02X %02X %02X %02X",
               sample.rfid_uid[0], sample.rfid_uid[1], sample.rfid_uid[2], sample.rfid_uid[3]);
    }
    line(5, b);
    snprintf(b, sizeof(b), "SAK:0x%02X Len:%u", sample.rfid_sak, sample.rfid_uid_len);
    line(6, b);
  } else {
    snprintf(b, sizeof(b), "RFID status: %u", sample.rfid_status);
    line(4, b);
    line(5, sample.rfid_status == DA_RFID_NO_CARD ? "UID: (No card)" : "UID: --");
    line(6, "Type: --");
  }

  snprintf(b, sizeof(b), "Measure %lu ms", (unsigned long)cfg.sample_ms);
  line(7, b);
  snprintf(b, sizeof(b), "BLE %lu ms %s", (unsigned long)cfg.adv_ms, adv_ok ? "OK" : "ERR");
  line(8, b);
  snprintf(b, sizeof(b), "Filter %u Seq %lu", cfg.filter, (unsigned long)sample.sequence);
  line(9, b);
  line(10, session_ok ? "1=OK 6=NOT WIRED" : "BOOT SESSION ERROR");
  DMD_updateDisplay();
}

static void handle(const da_message *m) {
  da_config candidate;
  if (m->type == DA_GET_CONFIG && !m->length) send_config(m->sequence);
  else if (m->type == DA_PING && !m->length) send_message(DA_PONG, m->sequence, NULL, 0);
  else if (m->type == DA_SET_CONFIG) {
    if (!da_config_unpack(&candidate, m->payload, m->length)) { nack(m->sequence, DA_ERROR_RANGE); return; }
    if (have_set && m->sequence == last_set_seq && !memcmp(last_set, m->payload, DA_CONFIG_SIZE)) {
      send_config(m->sequence); return;
    }
    if (!ready || set_adv_interval(candidate.adv_ms) != SL_STATUS_OK) { nack(m->sequence, DA_ERROR_HARDWARE); return; }
    if (candidate.filter != cfg.filter) was_valid = false;
    cfg = candidate;
    next_sample = now_ms() + cfg.sample_ms;
    memcpy(last_set, m->payload, DA_CONFIG_SIZE);
    last_set_seq = m->sequence;
    have_set = true;
    send_config(m->sequence);
    last_lcd = now_ms() - 500u;
    if (!cfg.display && lcd_ok) { GLIB_clear(&lcd); DMD_updateDisplay(); }
  } else {
    nack(m->sequence, DA_ERROR_COMMAND);
  }
}

void app_init(void) {
  sample.device_id = SYSTEM_GetUnique();
  sample.sht_status = sample.rfid_status = DA_SENSOR_DISABLED;
  sensors_init();
  if (sl_board_enable_display() == SL_STATUS_OK && DMD_init(0) == DMD_OK && GLIB_contextInit(&lcd) == GLIB_OK) {
    lcd.backgroundColor = White;
    lcd.foregroundColor = Black;
    GLIB_setFont(&lcd, (GLIB_Font_t *)&GLIB_FontNarrow6x8);
    lcd_ok = true;
  }
  next_sample = now_ms() + cfg.sample_ms;
}

static void apply_filter(void) {
  int32_t values[2] = {sample.sht_temp, sample.sht_rh};
  if (sample.sht_status == DA_SENSOR_OK) {
    for (unsigned i = 0; i < 2; i++) {
      if (cfg.filter && was_valid) filtered[i] = (3 * filtered[i] + values[i]) / 4;
      else filtered[i] = values[i];
    }
  }
  was_valid = (sample.sht_status == DA_SENSOR_OK);
  if (cfg.filter && was_valid) {
    sample.sht_temp = (int16_t)filtered[0];
    sample.sht_rh = (uint16_t)filtered[1];
  }
  sample.flags = cfg.filter;
}

void app_process_action(void) {
  uint8_t input[48], data[DA_SAMPLE_SIZE];
  size_t got = 0, i;
  da_message m;
  uint32_t now = now_ms();

  (void)sl_iostream_read(sl_iostream_vcom_handle, input, sizeof(input), &got);
  for (i = 0; i < got; i++) {
    if (da_parser_push(&parser, input[i], &m)) handle(&m);
  }
  sensors_process(now);
  if (ready && session_ok && !measuring && (int32_t)(now - next_sample) >= 0) {
    sensors_begin(now);
    measuring = true;
    next_sample = now + cfg.sample_ms;
  }
  if (measuring && !sensors_busy()) {
    measuring = false;
    sensors_result(&sample);
    sample.sequence++;
    sample.uptime_ms = now;
    apply_filter();
    da_sample_pack(&sample, data);
    send_message(DA_SAMPLE, (uint16_t)sample.sequence, data, sizeof(data));
    update_adv();
  }
  if (lcd_ok && cfg.display && (uint32_t)(now - last_lcd) >= 500u) {
    draw_lcd();
    last_lcd = now;
  }
}

void sl_bt_on_event(sl_bt_msg_t *evt) {
  if (SL_BT_MSG_ID(evt->header) == sl_bt_evt_system_boot_id) {
    size_t received = 0;
    uint8_t random[4];
    session_ok = sl_bt_system_get_random_data(4, sizeof(random), &received, random) == SL_STATUS_OK && received == 4;
    if (session_ok) sample.session = da_get_u32(random);
    if (sl_bt_advertiser_create_set(&adv_handle) != SL_STATUS_OK) return;
    if (set_adv_interval(cfg.adv_ms) != SL_STATUS_OK) return;
    update_adv();
    if (!adv_ok) return;
    {
      const uint8_t name[] = {7, 9, 'D', 'A', '2', '0', '2', '6'};
      if (sl_bt_legacy_advertiser_set_data(adv_handle, 1, sizeof(name), name) != SL_STATUS_OK) return;
    }
    ready = sl_bt_legacy_advertiser_start(adv_handle, sl_bt_legacy_advertiser_scannable) == SL_STATUS_OK;
    next_sample = now_ms() + cfg.sample_ms;
  }
}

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
static uint8_t last_uid[DA_RFID_MAX_UID];
static uint8_t last_uid_len;
static uint8_t last_sak;

static uint8_t dec_to_bcd(uint8_t val) {
  if (val > 99u) val = 99u;
  return (uint8_t)(((val / 10u) << 4) | (val % 10u));
}

static void encode_x100_bcd(int32_t x100, uint8_t out[2]) {
  if (x100 < 0) x100 = 0;
  if (x100 > 9999) x100 = 9999;
  out[0] = dec_to_bcd((uint8_t)(x100 / 100));
  out[1] = dec_to_bcd((uint8_t)(x100 % 100));
}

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
  /* Scan Response: Manufacturer Specific Data (0xFF), Company ID 0x02FF (Silicon Labs).
   * Payload: Temp BCD (2B: int, frac), RH BCD (2B: int, frac), latched RFID UID HEX (4B or 7B). */
  uint8_t sr[15];
  uint8_t uid_bytes = (last_uid_len >= 7u) ? 7u : 4u;
  uint8_t t_bcd[2], rh_bcd[2];
  encode_x100_bcd(sample.sht_status == DA_SENSOR_OK ? sample.sht_temp : 0, t_bcd);
  encode_x100_bcd(sample.sht_status == DA_SENSOR_OK ? sample.sht_rh : 0, rh_bcd);

  sr[0] = (uint8_t)(1u + 2u + 2u + 2u + uid_bytes);
  sr[1] = 0xFFu;
  sr[2] = 0xFFu;
  sr[3] = 0x02u;
  sr[4] = t_bcd[0];
  sr[5] = t_bcd[1];
  sr[6] = rh_bcd[0];
  sr[7] = rh_bcd[1];
  if (last_uid_len >= 4u) {
    memcpy(sr + 8, last_uid, uid_bytes);
  } else {
    memset(sr + 8, 0, uid_bytes);
  }
  adv_ok = sl_bt_legacy_advertiser_set_data(adv_handle, 1, (size_t)(sr[0] + 1u), sr) == SL_STATUS_OK;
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

  if (last_uid_len >= 4u) {
    line(4, sample.rfid_status == DA_SENSOR_OK ? "RFID: CARD OK" : "RFID: HOLD UID");
    if (last_uid_len >= 7u) {
      snprintf(b, sizeof(b), "UID:%02X%02X%02X%02X%02X%02X%02X",
               last_uid[0], last_uid[1], last_uid[2], last_uid[3],
               last_uid[4], last_uid[5], last_uid[6]);
    } else {
      snprintf(b, sizeof(b), "UID: %02X %02X %02X %02X",
               last_uid[0], last_uid[1], last_uid[2], last_uid[3]);
    }
    line(5, b);
    snprintf(b, sizeof(b), "SAK:0x%02X Len:%u", last_sak, last_uid_len);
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
    if (sample.rfid_status == DA_SENSOR_OK && sample.rfid_uid_len >= 4u) {
      memcpy(last_uid, sample.rfid_uid, DA_RFID_MAX_UID);
      last_uid_len = sample.rfid_uid_len;
      last_sak = sample.rfid_sak;
    }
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
    {
      const uint8_t adv_primary[] = {
        2, 1, 6,
        18, 9, 'A', 'i', 'm', '_', 'R', 'a', 'd', 'i', 'a', 'n', 't', '_', 'H', 'C', 'M', 'U', 'S'
      };
      if (sl_bt_legacy_advertiser_set_data(adv_handle, 0, sizeof(adv_primary), adv_primary) != SL_STATUS_OK) return;
    }
    update_adv();
    if (!adv_ok) return;
    ready = sl_bt_legacy_advertiser_start(adv_handle, sl_bt_legacy_advertiser_scannable) == SL_STATUS_OK;
    next_sample = now_ms() + cfg.sample_ms;
  }
}

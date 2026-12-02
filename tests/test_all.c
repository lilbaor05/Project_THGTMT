#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

#include "../common/protocol.h"
#include "../common/sensor_math.h"
#include "../host/db_worker.h"

static int g_pass = 0;

#define CHECK(cond, msg) do { \
    if (!(cond)) { \
        fprintf(stderr, "[FAIL] %s (line %d)\n", msg, __LINE__); \
        exit(1); \
    } \
    g_pass++; \
} while (0)

static void test_protocol(void) {
    /* 1. Standard CRC16 CCITT-FALSE test vector: "123456789" -> 0x29B1 */
    const uint8_t vec[] = "123456789";
    CHECK(da_crc16(vec, 9) == 0x29B1u, "CRC16 CCITT-FALSE standard vector");

    /* 2. HTU21D/SHT21 CRC8 vectors (poly 0x31, init 0x00) */
    const uint8_t s2[2] = {0x68, 0x3A};
    const uint8_t s3[2] = {0x4E, 0x85};
    CHECK(da_crc8_sht(s2, 2) == 0x7Cu, "HTU21D CRC8 0x683A -> 0x7C");
    CHECK(da_crc8_sht(s3, 2) == 0x6Bu, "HTU21D CRC8 0x4E85 -> 0x6B");

    /* 3. Config pack/unpack + bounds enforcement (min 500 ms) */
    da_config cfg = {1000, 500, 1, 1}, out_cfg = {0};
    uint8_t cbuf[DA_CONFIG_SIZE];
    CHECK(da_config_valid(&cfg), "Valid config accepted");
    da_config_pack(&cfg, cbuf);
    CHECK(da_config_unpack(&out_cfg, cbuf, sizeof(cbuf)), "Config unpack succeeds");
    CHECK(out_cfg.sample_ms == 1000 && out_cfg.adv_ms == 500 && out_cfg.filter == 1 && out_cfg.display == 1,
          "Config round-trip exact");

    da_config bad = {200, 500, 0, 1};
    CHECK(!da_config_valid(&bad), "<500ms sample interval rejected");

    /* 4. COBS frame encode/decode round-trip for HTU21D + RC522 sample */
    uint8_t payload[DA_SAMPLE_SIZE];
    da_sample s = {
        .device_id = 0x1122334455667788ULL,
        .session = 42u,
        .sequence = 7u,
        .uptime_ms = 123456u,
        .sht_temp = 2543,
        .sht_rh = 6120,
        .sht_status = DA_SENSOR_OK,
        .rfid_status = DA_SENSOR_OK,
        .rfid_uid_len = 4u,
        .rfid_uid = {0xDE, 0xAD, 0xBE, 0xEF, 0, 0, 0, 0, 0, 0},
        .rfid_sak = 0x08u,
        .flags = 1u
    };
    da_sample_pack(&s, payload);

    uint8_t frame[DA_MAX_FRAME];
    size_t flen = da_encode(DA_SAMPLE, 7u, payload, sizeof(payload), frame, sizeof(frame));
    CHECK(flen > 0 && frame[flen - 1] == 0u, "COBS encode produces 0-delimited frame");
    for (size_t i = 0; i + 1 < flen; ++i) {
        CHECK(frame[i] != 0u, "No internal 0x00 byte inside COBS frame");
    }

    da_parser p = {0};
    da_message m = {0};
    bool got = false;
    for (size_t i = 0; i < flen; ++i) got = da_parser_push(&p, frame[i], &m);
    CHECK(got && m.type == DA_SAMPLE && m.sequence == 7u && m.length == DA_SAMPLE_SIZE,
          "Parser decodes valid COBS sample frame");

    da_sample s_out = {0};
    CHECK(da_sample_unpack(&s_out, m.payload, m.length), "Sample unpack succeeds");
    CHECK(s_out.device_id == s.device_id && s_out.sht_temp == 2543 && s_out.sht_rh == 6120 &&
          s_out.rfid_status == DA_SENSOR_OK && s_out.rfid_uid_len == 4u &&
          memcmp(s_out.rfid_uid, s.rfid_uid, 4) == 0 && s_out.rfid_sak == 0x08u,
          "HTU21D + RC522 sample round-trip exact");

    /* 5. Corrupted byte rejection + clean recovery on next frame */
    uint8_t corrupt[DA_MAX_FRAME];
    memcpy(corrupt, frame, flen);
    corrupt[flen / 2] ^= 0x01u;
    got = false;
    for (size_t i = 0; i < flen; ++i) got = da_parser_push(&p, corrupt[i], &m);
    CHECK(!got, "Corrupted CRC frame rejected");

    got = false;
    for (size_t i = 0; i < flen; ++i) got = da_parser_push(&p, frame[i], &m);
    CHECK(got && m.type == DA_SAMPLE, "Parser recovers cleanly after bad frame");
}

static void test_sensor_math(void) {
    /* 1. HTU21D temperature (bit1=0) & humidity (bit1=1) decode */
    uint8_t sht_t_raw[3] = {0x68, 0x38, 0x00};
    sht_t_raw[2] = da_crc8_sht(sht_t_raw, 2);
    const uint8_t sht_h_raw[3] = {0x68, 0x3A, 0x7C};
    uint8_t sht_bad_crc[3] = {0x68, 0x38, (uint8_t)(sht_t_raw[2] ^ 1u)};
    int16_t t = 0;
    uint16_t rh = 0;
    CHECK(da_sht_decode(sht_t_raw, false, &t, &rh), "HTU21D temp decode succeeds");
    CHECK(t >= 2460 && t <= 2480, "HTU21D temp 0x6838 ~ 24.69 C");
    CHECK(da_sht_decode(sht_h_raw, true, &t, &rh), "HTU21D RH decode succeeds");
    CHECK(rh >= 4480 && rh <= 4500, "HTU21D RH 0x683A ~ 44.87 %");
    CHECK(!da_sht_decode(sht_bad_crc, false, &t, &rh), "HTU21D bad CRC rejected");
    CHECK(!da_sht_decode(sht_t_raw, true, &t, &rh), "HTU21D wrong status bit rejected");

    /* 2. RC522 ISO14443-A BCC & SAK card type checks */
    const uint8_t uid[4] = {0xDE, 0xAD, 0xBE, 0xEF};
    uint8_t bcc = (uint8_t)(0xDE ^ 0xAD ^ 0xBE ^ 0xEF);
    CHECK(da_rc522_bcc_valid(uid, bcc), "RC522 valid BCC accepted");
    CHECK(!da_rc522_bcc_valid(uid, (uint8_t)(bcc ^ 1u)), "RC522 bad BCC rejected");
    CHECK(strcmp(da_rc522_card_type(0x08u), "MIFARE Classic 1K") == 0, "SAK 0x08 -> MIFARE Classic 1K");
    CHECK(strcmp(da_rc522_card_type(0x00u), "MIFARE Ultralight/NTAG") == 0, "SAK 0x00 -> Ultralight/NTAG");
}

static void test_db_worker(void) {
    const wchar_t *db_path = L"D:\\simplicity\\DoAn2026\\build\\test_samples.db";
    DeleteFileW(db_path);
    DeleteFileW(L"D:\\simplicity\\DoAn2026\\build\\test_samples.db-wal");
    DeleteFileW(L"D:\\simplicity\\DoAn2026\\build\\test_samples.db-shm");

    da_db *db = da_db_open(db_path);
    CHECK(db != NULL, "da_db_open opens local winsqlite3.dll database");

    da_sample s1 = {
        .device_id = 0xAABBCCDDEEFF0011ULL, .session = 100, .sequence = 1, .uptime_ms = 5000,
        .sht_temp = 2500, .sht_rh = 6000, .sht_status = DA_SENSOR_OK,
        .rfid_status = DA_SENSOR_OK, .rfid_uid_len = 4, .rfid_uid = {0x12, 0x34, 0x56, 0x78}, .rfid_sak = 0x08,
        .flags = 0
    };
    da_sample s2 = s1;
    s2.sequence = 2; s2.uptime_ms = 6000; s2.sht_temp = 2700;
    s2.rfid_status = DA_RFID_NO_CARD; s2.rfid_uid_len = 0; memset(s2.rfid_uid, 0, sizeof(s2.rfid_uid)); s2.rfid_sak = 0;

    CHECK(da_db_enqueue(db, &s1), "Enqueue sample 1");
    CHECK(da_db_enqueue(db, &s1), "Enqueue duplicate sample 1 (deduplicated)");
    CHECK(da_db_enqueue(db, &s2), "Enqueue sample 2");

    Sleep(300);

    char st[512] = {0};
    da_db_status(db, st, sizeof(st));
    printf("DB Status: %s\n", st);
    CHECK(strstr(st, "pending=2") != NULL, "Duplicate (device,session,seq) deduplicated -> pending=2");

    char out[8192] = {0};
    CHECK(!da_db_query(db, "2020-01-01T00:00:00Z", "2030-01-01T00:00:00Z", out, sizeof(out)),
          "da_db_query rejects non-millisecond UTC");
    CHECK(da_db_query(db, "2020-01-01T00:00:00.000Z", "2035-01-01T00:00:00.999Z", out, sizeof(out)),
          "da_db_query succeeds with canonical millisecond UTC bounds");
    printf("DB Query output:\n%s", out);
    CHECK(strstr(out, "total=2") != NULL && strstr(out, "HTU21D valid=2") != NULL, "Query includes HTU21D summary");
    CHECK(strstr(out, "RC522 reads=1 (unique cards=1)") != NULL, "Query includes RC522 card count");
    CHECK(strstr(out, "25.00/26.00/27.00") != NULL && strstr(out, "12345678") != NULL, "Query includes exact stats and UID hex");

    da_db_close(db);
    DeleteFileW(db_path);
    DeleteFileW(L"D:\\simplicity\\DoAn2026\\build\\test_samples.db-wal");
    DeleteFileW(L"D:\\simplicity\\DoAn2026\\build\\test_samples.db-shm");
}

int main(void) {
    test_protocol();
    test_sensor_math();
    test_db_worker();
    printf("\nALL %d CHECKS PASSED!\n", g_pass);
    return 0;
}

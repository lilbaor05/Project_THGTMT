# HANDOFF — Đồ án 2026 (`D:\simplicity\DoAn2026`)

Tài liệu này tóm tắt toàn bộ kiến trúc, các thay đổi đã thực hiện, trạng thái kiểm thử hiện tại và các bước cần làm tiếp khi chuyển sang máy tính hoặc phiên làm việc mới.

---

## 1. Mục tiêu dự án & Yêu cầu chấm điểm
- **Mục tiêu:** Triển khai **Câu 1 (thang 10 điểm theo `Phieu_danh_gia_do_an_2026.pdf`)** trong thư mục độc lập `D:\simplicity\DoAn2026` (giữ nguyên toàn bộ thư mục `lab/` gốc).
- **Phần cứng mục tiêu:** Kit Silicon Labs **BRD4180B** (`EFR32MG21A020F1024IM32`) gắn trên **BRD4001A** WSTK Mainboard.
- **Hai cảm biến dùng hai chuẩn giao tiếp khác nhau (mục A):**
  1. **HTU21D / SHT21** (`HTU21 04027`): giao tiếp **I2C** (`I2C0`, địa chỉ `0x40`, kiểm tra CRC-8 đa thức `0x31`, `DA_SHT_VARIANT = 2`).
  2. **RFID MFRC522 / RC522**: giao tiếp **SPI** (`USART1`, Mode 0, MSB first, 2 MHz, hỗ trợ thẻ ISO14443-A UID 4-byte/7-byte, kiểm tra BCC/CRC, lấy SAK). *(Ban đầu dự án dùng DHT22, sau đó đã xóa toàn bộ mã DHT22 theo yêu cầu người dùng và thay bằng RC522).*
- **Database mục tiêu:** Mức **F4 — Online nâng cao** (SQLite WAL cục bộ làm outbox + Supabase HTTPS qua WinHTTP có xác thực user, RLS `owner_id = auth.uid()`, tự động retry khi mất mạng).

---

## 2. Môi trường & Công cụ trên máy cũ
- **Workspace:** `D:\simplicity` (dự án nằm tại `D:\simplicity\DoAn2026`).
- **Simplicity Studio 5:** SDK `simplicity_sdk` phiên bản **`2024.6.2`** (`C:\Users\Nguyen Gia Bao\SimplicityStudio\SDKs\simplicity_sdk_2`).
- **ARM GCC (kèm Simplicity Studio):** `D:\simplicity\developer\toolchains\gnu_arm\12.2.rel1_2023.7\bin\arm-none-eabi-gcc.exe`.
- **Trình biên dịch Windows PC (C Host):** Máy cũ có **MinGW GCC 6.3.0** (`C:\MinGW\bin\gcc.exe`), chưa cài Visual Studio MSVC. Script `build_host.ps1` tự ưu tiên MSVC x64 nếu có, không có sẽ fallback sang MinGW GCC.

---

## 3. Kiến trúc & Bản đồ các file trong `D:\simplicity\DoAn2026`

### A. Giao thức & Toán học dùng chung (`common/`)
- `common/protocol.h`, `common/protocol.c`:
  - Khung truyền UART hai chiều: `COBS(version, type, sequenceLE, lengthLE, payload, CRC16LE)` kết thúc bằng `0x00` (CRC16-CCITT-FALSE: poly `0x1021`, init `0xFFFF`).
  - Lệnh: `DA_GET_CONFIG (1)`, `DA_SET_CONFIG (2)`, `DA_CONFIG (3)`, `DA_NACK (4)`, `DA_SAMPLE (5)`, `DA_PING (6)`, `DA_PONG (7)`.
  - `DA_SAMPLE_SIZE = 39` byte, `DA_CONFIG_SIZE = 10` byte, `DA_RFID_MAX_UID = 10` byte.
  - Chu kỳ lấy mẫu: `DA_MIN_SAMPLE_MS = 500` .. `DA_MAX_SAMPLE_MS = 60000` (mặc định `1000 ms`). Chu kỳ quảng bá BLE: `DA_MIN_ADV_MS = 100` .. `DA_MAX_ADV_MS = 10000` (mặc định `1000 ms`).
  - Mã trạng thái cảm biến: `1=OK`, `2=Timeout`, `3=Checksum`, `4=Bus error`, `5=Pending`, `6=Disabled/Not wired`, `7=No card (DA_RFID_NO_CARD)`.
- `common/sensor_math.h`, `common/sensor_math.c`:
  - `da_sht_decode()`: giải mã byte đo nhiệt độ/độ ẩm HTU21D/SHT21 và kiểm tra CRC-8.
  - `da_rc522_bcc_valid()`, `da_rc522_card_type(sak)`: kiểm tra BCC UID 4-byte và nhận diện loại thẻ theo SAK.

### B. Firmware EFR32xG21 (`firmware/`)
- `firmware/DoAn2026.slcp`: Cấu hình project Simplicity Studio 5 (SDK `2024.6.2`), gồm `bluetooth_stack`, `bluetooth_feature_legacy_advertiser`, `iostream_usart` (`vcom`, 115200 8N1, no flow control), `i2cspm` (`inst`), `glib`, `dmd_memlcd`, `memlcd_usart`, `sleeptimer`, `emlib_usart`, `udelay`.
- `firmware/board_config.h`:
  - **Cổng an toàn phần cứng:** đang đặt `#define DA_WIRING_VERIFIED 0`. Khi bằng `0`, firmware vẫn chạy UART, LCD, BLE và báo `status = 6` để không xung đột chân nếu chưa đấu dây thật.
  - Chân kit BRD4180B đã chiếm dụng (tránh trùng):
    - `USART0` (VCOM UART): `PA05` (TX), `PA06` (RX).
    - `USART2` (Memory LCD SPI): `PC00` (MOSI/SI), `PC02` (CLK), `PC03` (CS), `PA00` (EXTCOMIN).
    - `I2C0` (HTU21D): `PB00` (SCL), `PB01` (SDA) — cần kiểm tra lại trên Pin Tool.
    - `USART1` (RC522 SPI): cần khai báo 5 cặp macro `DA_RC522_{MOSI,MISO,SCK,CS,RST}_{PORT,PIN}` trước khi bật `DA_WIRING_VERIFIED 1`.
- `firmware/rc522.h`, `firmware/rc522.c`:
  - Driver MFRC522 tự viết hoàn toàn bằng `emlib` (`USART_InitSync` trên `USART1`, `GPIO->USARTROUTE[1]`, `udelay`).
  - `rc522_init()`: reset cứng/mềm, đọc `VersionReg (0x37)`.
  - `rc522_poll_card()`: `REQA` → `Anticollision CL1/CL2` → `Select` → `HLTA`.
- `firmware/sensors.c`:
  - `sensors_init()`, `sensors_begin()`, `sensors_process()`, `sensors_busy()`, `sensors_result()`.
  - HTU21D chạy qua `I2C_TransferInit` / `I2C_Transfer` bất đồng bộ (timeout 120 ms) để không chặn BLE superloop; RC522 poll qua `rc522_poll_card()`.
- `firmware/app.c`:
  - Khởi tạo BLE Legacy Advertiser (31-byte custom service data UUID `9716d472-766d-4dae-95e1-b6ac1d272026` chứa `sht_temp`, `sht_rh`, `sht_status|rfid_status`, `rfid_uid_len`, `rfid_uid[0..2]`; Scan Response tên `DA2026`).
  - Cập nhật Memory LCD non-blocking mỗi 500 ms (hiển thị `HTU`, `RFID`, chu kỳ đo, trạng thái).
  - Nhận/trả lời lệnh UART COBS (`DA_GET_CONFIG`, `DA_SET_CONFIG`, `DA_PING`).

### C. Ứng dụng PC viết bằng C (`host/`)
- `host/main.c`: Giao diện Win32 GUI hiển thị thông số `HTU21D` và `RC522` (UID + SAK), cho phép chỉnh `Sample ms (500-60000)`, `Advertising ms (100-10000)`, `Filter`, `Display`, truy vấn lịch sử SQLite cục bộ và bật đồng bộ Supabase.
- `host/serial_win32.c`: Giao tiếp cổng COM 115200 8N1 trên Windows.
- `host/db_worker.c`:
  - Nạp động `winsqlite3.dll` và `winhttp.dll` (không cần file `.lib` ngoài khi build bằng MinGW).
  - Tự động kiểm tra schema SQLite cục bộ (`samples`, `remote_samples`): nếu phát hiện bảng cũ có cột `dht_status`, tự drop và tạo lại bảng mới có `rfid_status`, `rfid_uid_len`, `rfid_uid`, `rfid_sak`.
  - Đồng bộ lên Supabase bằng tài khoản người dùng (HTTPS `POST` Auth + REST `samples`, outbox + exponential backoff). **Không lưu key bí mật hay mật khẩu trong mã nguồn.**

### D. Database & Kiểm thử (`database/`, `tests/`)
- `database/schema.sql`: Script PostgreSQL tạo bảng `public.samples`, index và các policy RLS cho Supabase (`authenticated` chỉ đọc/ghi dữ liệu của chính `auth.uid()`).
- `tests/test_all.c`: 81 kiểm thử tự động cho COBS/CRC16, `da_sht_decode`, `da_rc522_bcc_valid`, `da_rc522_card_type`, `da_sample_pack/unpack` (39 byte) và `db_worker.c` (SQLite WAL + query).
- `build_host.ps1`, `DoAn2026.sln`, `DoAn2026.vcxproj`: Cấu hình build cho MinGW GCC và Visual Studio.

---

## 4. Trạng thái kiểm thử hiện tại

| Hạng mục | Trạng thái | Ghi chú |
|---|---|---|
| Build PC App (`build_host.ps1 -Configuration Release`) | **ĐÃ PASS** | Tạo ra `build\MinGW\Release\DoAn2026.exe` bằng MinGW GCC. |
| Bộ test `tests\test_all.c` | **ĐÃ PASS (`ALL 81 CHECKS PASSED!`)** | Đã chạy sau lần sửa code cuối cùng. |
| Cross-compile ARM (`protocol.c`, `sensor_math.c`, `rc522.c`) | **ĐÃ PASS** | `arm-none-eabi-gcc -std=c11 -Wall -Wextra -Werror -mcpu=cortex-m33 -mthumb -c` thoát mã `0`. |
| Build & Flash toàn bộ firmware trong Simplicity Studio 5 | **CHƯA CHẠY (`[NOT_VERIFIED]`)** | Cần mở trên Simplicity Studio 5 (`SDK 2024.6.2`) để Generate/Build/Flash. |
| Chạy thực tế với phần cứng HTU21D + RC522 + BRD4180B | **CHƯA CHẠY (`[NOT_VERIFIED]`)** | Đang khóa an toàn ở `DA_WIRING_VERIFIED 0`. |

---

## 5. Các bước cần làm tiếp trên máy mới

1. **Đồng bộ code sang máy mới:**
   - Copy toàn bộ thư mục `D:\simplicity\DoAn2026` (hoặc `git pull` nếu đã đẩy lên GitHub).
   - Đảm bảo máy mới đã cài **Simplicity Studio 5** với **Simplicity SDK `2024.6.2`** (và toolchain `GNU ARM 12.2`).
2. **Cập nhật bảng trên Supabase (nếu tài khoản Supabase từng chạy `schema.sql` bản DHT22 cũ):**
   - Mở **Supabase SQL Editor** → chạy `DROP TABLE IF EXISTS public.samples;`
   - Sau đó copy toàn bộ `database/schema.sql` và bấm **Run** để tạo bảng mới có các cột `rfid_*`.
3. **Đấu dây phần cứng & mở khóa `DA_WIRING_VERIFIED`:**
   - Cấp nguồn **3.3 V** và **GND** chung cho cả `HTU21D` và `RC522` (tuyệt đối không cấp `5 V` vào chân GPIO EFR32xG21 hay RC522).
   - `HTU21D` (`I2C0`): `SCL -> PB00`, `SDA -> PB01` (kiểm tra lại trên Pin Tool của BRD4180B).
   - `RC522` (`USART1` SPI): chọn 5 chân EXP trống cho `MOSI`, `MISO`, `SCK`, `CS (SDA)`, `RST` (không trùng `PA05/PA06`, `PC00/PC02/PC03/PA00`, `PB00/PB01`), khai báo `DA_RC522_*` trong `firmware/board_config.h` và đổi `#define DA_WIRING_VERIFIED 1`.
4. **Build & Nạp firmware:**
   - Mở Simplicity Studio 5 → `File → Import...` → chọn `DoAn2026\firmware` (`DoAn2026.slcp`).
   - Kiểm tra Pin Tool (`I2C0`, `USART0 vcom`, `USART2 memlcd`) → bấm **Generate** → **Build** → **Flash** xuống `BRD4180B`.
5. **Build & Chạy ứng dụng PC (`DoAn2026.exe`):**
   - Mở `DoAn2026.sln` bằng Visual Studio (`Release | x64` → Build), hoặc chạy PowerShell:
     ```powershell
     powershell -ExecutionPolicy Bypass -File .\build_host.ps1 -Configuration Release
     ```
   - Mở `DoAn2026.exe`, chọn cổng COM của kit (115200 baud), bấm **Connect**, kiểm tra đọc `HTU21D` + quét thẻ `RC522` + đổi chu kỳ `Sample ms` / `Advertising ms`, rồi nhập Supabase URL, Publishable key, Email, Password và bấm **Enable online** để kiểm chứng đồng bộ F4.

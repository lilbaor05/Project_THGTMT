# Đồ án Môn học 2026 — Hệ thống Thu nhận Dữ liệu 2 Cảm biến (EFR32xG21 + C Host + BLE + SQLite/Supabase)

Dự án triển khai **Câu 1 (thang 10 điểm theo `Phieu_danh_gia_do_an_2026.pdf`)** trong thư mục riêng `D:\simplicity\DoAn2026`, giữ nguyên toàn bộ các bài lab cũ.

## 1. Cấu trúc thư mục
- `common/protocol.h`, `common/protocol.c`: Giao thức đóng khung 2 chiều COBS + CRC16-CCITT-FALSE, mã hóa/giải mã Little-Endian cho `DA_GET_CONFIG`, `DA_SET_CONFIG`, `DA_CONFIG`, `DA_NACK`, `DA_SAMPLE`, `DA_PING`, `DA_PONG`.
- `common/sensor_math.h`, `common/sensor_math.c`: Giải mã thuần cho **SHT21/HTU21D** (CRC-8 đa thức `0x31`, kiểm tra bit trạng thái nhiệt độ/độ ẩm) và **MFRC522 / RC522** (kiểm tra BCC 4-byte UID và giải mã mã thẻ SAK).
- `firmware/`: Firmware EFR32xG21 (`BRD4180B` + `BRD4001A`, Simplicity SDK `2024.6.2`):
  - `DoAn2026.slcp`, `main.c`, `app.c`, `sensors.c`, `rc522.h`, `rc522.c`, `board_config.h`, `config/sl_i2cspm_inst_config.h`.
  - Đọc **HTU21D/SHT21** qua I2C bất đồng bộ (không chặn BLE superloop, timeout 120 ms) và **MFRC522 (RC522)** qua **SPI (`USART1`, Mode 0, 2 MHz, không chặn)**.
  - Hiển thị LCD Memory non-blocking (cập nhật mỗi 500 ms), phản ánh chu kỳ đo/lọc/trạng thái lỗi rõ ràng (`1=OK`, `2=Timeout`, `3=Checksum`, `4=Bus error`, `6=Not wired`, `7=No card`).
  - BLE Legacy Advertising 31 byte (Custom 128-bit Service Data UUID `9716d472-766d-4dae-95e1-b6ac1d272026`, Scan Response tên `DA2026`), đổi chu kỳ quảng bá trực tiếp từ PC.
- `host/`: Ứng dụng Windows GUI viết hoàn toàn bằng **C** (`main.c`, `serial_win32.c`, `db_worker.c`):
  - Kết nối COM 115200 8N1, watchdog `PING/PONG`, tự retry cấu hình 3 lần, phát hiện rút cáp/mất kết nối.
  - Lưu cục bộ bền vững bằng **SQLite WAL** (`winsqlite3.dll` có sẵn trên Windows), chống trùng theo `(device_id, session, sequence)`, truy vấn lọc theo khoảng thời gian UTC kèm thống kê `min/avg/max`.
  - Chế độ **Online nâng cao (F4)** dùng **Supabase HTTPS** (WinHTTP, xác thực người dùng, RLS `owner_id = auth.uid()`, giữ outbox cục bộ và tự động retry theo exponential backoff khi mất mạng, không truyền service-role key).
- `database/schema.sql`: Script SQL tạo bảng `public.samples` và chính sách RLS trên Supabase.
- `tests/test_all.c`: Bộ kiểm thử tự động cho giao thức COBS/CRC, giải mã cảm biến và SQLite worker.

## 2. Xác nhận phần cứng & đấu dây trước khi bật `DA_WIRING_VERIFIED`
Hiện `firmware/board_config.h` đang đặt `#define DA_WIRING_VERIFIED 0` để đảm bảo an toàn chân (khi chưa bật, firmware vẫn chạy UART, LCD, BLE và báo `status = 6 (Disabled/Not wired)`).

Trước khi nối dây và đổi sang `1`, cần kiểm tra thực tế trên kit **BRD4180B + BRD4001A** (tài liệu `UG427`) và Pin Tool của Simplicity Studio:
1. **Nguồn 3.3 V & Mass chung:** Nối `3V3` và `GND` của kit tới cả 2 module `HTU21D` (`VIN`, `GND`) và `RC522` (`3.3V`, `GND`). Không cấp 5 V vào chân GPIO EFR32xG21 hoặc module RC522.
2. **Các chân đã được kit sử dụng (tránh trùng):**
   - `USART0` (VCOM UART): `PA05` (TX), `PA06` (RX).
   - `USART2` (Memory LCD SPI): `PC00` (TX/SI), `PC02` (CLK), `PC03` (CS), `PA00` (EXTCOMIN).
3. **Cảm biến 1 — Module `HTU21 04027` (I2C0, địa chỉ `0x40`):**
   - Kiểm tra chân `I2C0 SCL` / `SDA` (mặc định tham chiếu từ bài Lab I2C là `PB00` / `PB01`; xác nhận trên Pin Tool và đồng hồ đo không xung đột phần cứng).
   - Trong `firmware/board_config.h`, đặt `#define DA_SHT_VARIANT 2` (HTU21D).
4. **Cảm biến 2 — Module RFID `MFRC522 / RC522` (SPI qua `USART1`):**
   - Chọn 5 chân GPIO trống trên EXP Header cho `MOSI`, `MISO`, `SCK`, `CS (SDA)`, `RST` (không trùng `USART0`, `USART2`, `I2C0`).
   - Khai báo `DA_RC522_{MOSI,MISO,SCK,CS,RST}_{PORT,PIN}` trong `firmware/board_config.h`, sau đó đổi `#define DA_WIRING_VERIFIED 1`.

## 3. Hướng dẫn biên dịch & chạy
### Ứng dụng PC (Windows C)
- **Cách 1 (PowerShell — tự động chọn Visual Studio MSVC x64, hoặc fallback sang MinGW GCC):**
  ```powershell
  powershell -ExecutionPolicy Bypass -File D:\simplicity\DoAn2026\build_host.ps1 -Configuration Release
  ```
- **Cách 2 (Visual Studio):** Mở trực tiếp `D:\simplicity\DoAn2026\DoAn2026.sln`, chọn `Release | x64` và bấm Build.

### Firmware EFR32xG21 (Simplicity Studio 5)
1. Mở Simplicity Studio 5 → *File → Import...* → chọn thư mục `D:\simplicity\DoAn2026\firmware` (`DoAn2026.slcp`, SDK `2024.6.2`).
2. Kiểm tra Pin Tool cho `I2C0` và `USART0 (vcom, Flow Control = None)` → bấm *Generate* → *Build* → *Flash*.

### Kích hoạt cơ sở dữ liệu Online (Supabase — tùy chọn mức F4)
1. Mở Supabase SQL Editor. Nếu đã từng chạy `schema.sql` bản cũ (có cột `dht_*`), chạy `DROP TABLE IF EXISTS public.samples;` trước rồi chạy toàn bộ `D:\simplicity\DoAn2026\database\schema.sql`.
2. Tạo 1 tài khoản user trong Supabase Auth (Email + Password).
3. Trên ứng dụng PC `DoAn2026.exe`, nhập Project HTTPS URL (`https://<ref>.supabase.co`), `sb_publishable_...` key, Email, Password rồi bấm **Enable online**.

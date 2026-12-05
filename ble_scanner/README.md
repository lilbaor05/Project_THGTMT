# BLE Scanner & Data Inspector — Native Desktop App (Linux & Windows)

Ứng dụng **Desktop native** (cửa sổ ứng dụng trực tiếp, không dùng trình duyệt web) quét và xem dữ liệu thiết bị Bluetooth Low Energy (BLE) cho cả **Linux** và **Windows**:

- **Linux:** Cửa sổ desktop **GTK 3** native (`gui_gtk.py`) + **BlueZ D-Bus** native (không cần cài thêm gói `pip` trên Ubuntu/Debian/Fedora; tự ưu tiên `bleak` nếu đã cài).
- **Windows (10/11):** Cửa sổ desktop **Tkinter/ttk** native (`gui_tk.py`, có sẵn trong Python Windows) + **Bleak WinRT** (`BluetoothLEAdvertisementWatcher`), mở bằng `pythonw.exe` không hiện cửa sổ đen.
- **Tính năng:**
  - Quét trực tiếp tất cả thiết bị BLE: RSSI (kèm min/avg/max), Tên, Địa chỉ MAC/BLE, Hãng sản xuất (Company ID), Manufacturer Data (Hex + ASCII), Service Data (Hex + ASCII), Service UUIDs, TX Power, số gói tin.
  - **Tự động giải mã gói BLE `DoAn2026`** (UUID `9716d472-766d-4dae-95e1-b6ac1d272026`): nhiệt độ/độ ẩm `HTU21D`, trạng thái & UID thẻ `RC522`, bộ lọc.
  - **Connect & Read GATT** để kết nối đọc danh sách Services / Characteristics và giá trị Hex/ASCII.
  - Lọc theo tên/MAC/UUID/RSSI/`Named only`/`DA2026 only`, sắp xếp, Copy MAC, xuất **JSON / CSV** bằng hộp thoại lưu file native.

## Cách chạy trên Linux

```bash
./ble_scanner/run_linux.sh
```

## Cách chạy trên Windows (10 / 11)

Nhấp đúp `ble_scanner\run_windows.bat` hoặc chạy PowerShell:

```powershell
.\ble_scanner\run_windows.ps1
```

*(Lần đầu chạy trên Windows, script tự tạo `.venv` và cài `bleak`, sau đó mở thẳng cửa sổ desktop app.)*

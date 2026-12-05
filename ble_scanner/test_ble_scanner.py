#!/usr/bin/env python3
"""Automated tests for Native Desktop BLE Scanner (Linux GTK3 & Windows Tk)."""

from __future__ import annotations

import py_compile
import struct
import sys
from pathlib import Path

APP_DIR = Path(__file__).resolve().parent
sys.path.insert(0, str(APP_DIR))

from backends import BaseBleBackend
from ble_scanner import DeviceStore
from decoder import (
    DOAN2026_SERVICE_UUID,
    company_name,
    decode_doan2026_payload,
    describe_uuid,
)


class FakeBackend(BaseBleBackend):
    name = "MockBackend"

    def start(self, on_adv, on_error) -> None:
        pass

    def stop(self) -> None:
        pass

    def inspect_gatt(self, address: str, timeout: float = 12.0):
        return {
            "address": address,
            "connected": True,
            "services": [
                {
                    "uuid": "0000180f-0000-1000-8000-00805f9b34fb",
                    "description": "Battery Service",
                    "characteristics": [
                        {
                            "uuid": "00002a19-0000-1000-8000-00805f9b34fb",
                            "description": "",
                            "properties": ["read"],
                            "value_hex": "64",
                            "value_ascii": "d",
                            "read_error": None,
                        }
                    ],
                }
            ],
        }


def test_syntax_all_modules() -> None:
    for fname in ("decoder.py", "backends.py", "ble_scanner.py", "gui_gtk.py", "gui_tk.py"):
        py_compile.compile(str(APP_DIR / fname), doraise=True)


def test_decoder() -> None:
    payload = struct.pack("<BBhHBBBB", 0x11, 0x11, 2543, 6120, 4, 0xDE, 0xAD, 0xBE)
    d = decode_doan2026_payload(payload)
    assert d is not None
    assert d["version"] == 1 and d["filter"] is True
    assert d["sht_temp_c"] == 25.43 and d["sht_rh_pct"] == 61.2
    assert d["rfid_uid_prefix"] == "DE:AD:BE:..."

    payload_neg = struct.pack("<BBhHBBBB", 0x01, 0x71, -125, 4500, 0, 0, 0, 0)
    d2 = decode_doan2026_payload(payload_neg)
    assert d2 is not None and d2["sht_temp_c"] == -1.25 and d2["rfid_status"] == 7

    assert decode_doan2026_payload(b"\x01") is None
    assert company_name(0x004C) == "Apple"
    assert company_name(0x02FF) == "Silicon Labs"
    assert describe_uuid(DOAN2026_SERVICE_UUID) == "DoAn2026 Sensor Service"


def test_store_and_gtk_window() -> None:
    backend = FakeBackend()
    store = DeviceStore(backend)
    payload = struct.pack("<BBhHBBBB", 0x01, 0x11, 2610, 5840, 4, 0x12, 0x34, 0x56)
    store.record_advertisement({
        "address": "AA:BB:CC:DD:EE:FF",
        "name": "DA2026",
        "rssi": -54,
        "tx_power": 0,
        "service_uuids": [DOAN2026_SERVICE_UUID],
        "manufacturer_data": {0x02FF: b"\x01\x02"},
        "service_data": {DOAN2026_SERVICE_UUID: payload},
    })
    store.record_advertisement({
        "address": "AA:BB:CC:DD:EE:FF",
        "name": "DA2026",
        "rssi": -60,
        "tx_power": 0,
        "service_uuids": [DOAN2026_SERVICE_UUID],
        "manufacturer_data": {0x02FF: b"\x01\x02"},
        "service_data": {DOAN2026_SERVICE_UUID: payload},
    })

    snap = store.snapshot()
    assert snap["count"] == 1
    dev = snap["devices"][0]
    assert dev["packets"] == 2 and dev["rssi_avg"] == -57.0
    csv_txt = store.export_csv()
    assert "AA:BB:CC:DD:EE:FF" in csv_txt and "26.1" in csv_txt

    from gui_gtk import BleScannerGtkWindow, format_device_report

    report = format_device_report(dev, backend.inspect_gatt(dev["address"]), False)
    assert "DoAn2026 DECODED SENSOR DATA" in report
    assert "26.10 C" in report and "12:34:56:..." in report and "Battery Service" in report

    # Real GTK3 desktop window instantiation & row population check
    win = BleScannerGtkWindow(store, autostart=False)
    assert len(win.liststore) == 1
    assert win.liststore[0][2] == "AA:BB:CC:DD:EE:FF"
    assert "DA2026" in win.liststore[0][1]
    win.destroy()


if __name__ == "__main__":
    test_syntax_all_modules()
    test_decoder()
    test_store_and_gtk_window()
    print("ALL NATIVE DESKTOP BLE SCANNER TESTS PASSED!")

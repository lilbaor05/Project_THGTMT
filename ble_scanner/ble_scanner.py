#!/usr/bin/env python3
"""Cross-platform Native Desktop BLE Scanner & Data Inspector (Linux & Windows).

Desktop GUI:
  - Linux  : Native GTK 3 desktop window (gi.repository.Gtk) — zero pip installs.
  - Windows: Native Tkinter/ttk desktop window (bundled with Python) + Bleak WinRT.
  - Terminal fallback: --cli mode.
"""

from __future__ import annotations

import argparse
import csv
import io
import os
import platform
import signal
import sys
import threading
import time
from pathlib import Path
from typing import Any

APP_DIR = Path(__file__).resolve().parent
if str(APP_DIR) not in sys.path:
    sys.path.insert(0, str(APP_DIR))

from backends import BaseBleBackend, create_backend
from decoder import (
    describe_uuid,
    extract_doan2026_from_mfg,
    format_manufacturer_data,
    format_service_data,
    is_doan2026_name,
)


class DeviceStore:
    """Thread-safe live store of discovered BLE devices and scan state."""

    def __init__(self, backend: BaseBleBackend) -> None:
        self.backend = backend
        self.os_name = f"{platform.system()} {platform.release()}"
        self._lock = threading.Lock()
        self._devices: dict[str, dict[str, Any]] = {}
        self._scanning = False
        self._error: str | None = None
        self._version = 0

    def start_scan(self) -> None:
        with self._lock:
            self._error = None
            self._scanning = True
            self._version += 1
        try:
            self.backend.start(self.record_advertisement, self.record_error)
        except Exception as exc:
            self.record_error(str(exc))

    def stop_scan(self) -> None:
        self.backend.stop()
        with self._lock:
            self._scanning = False
            self._version += 1

    def clear(self) -> None:
        with self._lock:
            self._devices.clear()
            self._version += 1

    def record_error(self, message: str) -> None:
        with self._lock:
            self._error = message
            self._scanning = False
            self._version += 1

    def record_advertisement(self, adv: dict[str, Any]) -> None:
        addr = str(adv.get("address", "")).strip()
        if not addr:
            return
        now = time.time()
        name = str(adv.get("name", "") or "").strip()
        rssi = adv.get("rssi")
        tx_power = adv.get("tx_power")
        uuids_raw = sorted({str(u).lower() for u in (adv.get("service_uuids") or [])})
        mfg_raw = adv.get("manufacturer_data") or {}
        svc_raw = adv.get("service_data") or {}

        mfg_fmt = format_manufacturer_data(mfg_raw)
        svc_fmt, doan = format_service_data(svc_raw)
        if doan is None:
            doan = extract_doan2026_from_mfg(mfg_raw)
        uuids_fmt = [{"uuid": u, "label": describe_uuid(u)} for u in uuids_raw]

        with self._lock:
            rec = self._devices.get(addr)
            if rec is None:
                rec = {
                    "address": addr,
                    "name": name,
                    "rssi": rssi,
                    "rssi_min": rssi,
                    "rssi_max": rssi,
                    "rssi_sum": rssi if rssi is not None else 0,
                    "rssi_cnt": 1 if rssi is not None else 0,
                    "rssi_avg": rssi,
                    "tx_power": tx_power,
                    "service_uuids": uuids_fmt,
                    "manufacturer_data": mfg_fmt,
                    "service_data": svc_fmt,
                    "doan2026": doan,
                    "packets": 1,
                    "first_seen": now,
                    "last_seen": now,
                }
                self._devices[addr] = rec
            else:
                if name:
                    rec["name"] = name
                if rssi is not None:
                    rec["rssi"] = rssi
                    rec["rssi_min"] = rssi if rec["rssi_min"] is None else min(rec["rssi_min"], rssi)
                    rec["rssi_max"] = rssi if rec["rssi_max"] is None else max(rec["rssi_max"], rssi)
                    rec["rssi_sum"] += rssi
                    rec["rssi_cnt"] += 1
                    rec["rssi_avg"] = round(rec["rssi_sum"] / rec["rssi_cnt"], 1)
                if tx_power is not None:
                    rec["tx_power"] = tx_power
                if uuids_fmt:
                    rec["service_uuids"] = uuids_fmt
                if mfg_fmt:
                    rec["manufacturer_data"] = mfg_fmt
                if svc_fmt:
                    rec["service_data"] = svc_fmt
                if doan is not None:
                    rec["doan2026"] = doan
                rec["packets"] += 1
                rec["last_seen"] = now
            self._version += 1

    def snapshot(self) -> dict[str, Any]:
        with self._lock:
            devices = []
            for d in self._devices.values():
                item = dict(d)
                item.pop("rssi_sum", None)
                item.pop("rssi_cnt", None)
                devices.append(item)
            devices.sort(key=lambda x: (x["rssi"] is not None, x["rssi"] or -999), reverse=True)
            return {
                "os": self.os_name,
                "backend": self.backend.name,
                "scanning": self._scanning,
                "error": self._error,
                "version": self._version,
                "count": len(devices),
                "devices": devices,
            }

    def export_csv(self) -> str:
        snap = self.snapshot()
        buf = io.StringIO()
        writer = csv.writer(buf)
        writer.writerow([
            "address", "name", "rssi_dbm", "rssi_avg", "tx_power", "packets",
            "vendors", "service_uuids", "manufacturer_hex", "service_data_hex",
            "doan2026_temp_c", "doan2026_rh_pct", "doan2026_rfid_uid", "last_seen_epoch",
        ])
        for d in snap["devices"]:
            doan = d.get("doan2026") or {}
            writer.writerow([
                d["address"],
                d["name"],
                d["rssi"],
                d["rssi_avg"],
                d["tx_power"],
                d["packets"],
                "; ".join(m["company_name"] for m in d["manufacturer_data"]),
                "; ".join(u["uuid"] for u in d["service_uuids"]),
                "; ".join(f"{m['company_id']}:{m['hex']}" for m in d["manufacturer_data"]),
                "; ".join(f"{s['uuid']}:{s['hex']}" for s in d["service_data"]),
                doan.get("sht_temp_c", ""),
                doan.get("sht_rh_pct", ""),
                doan.get("rfid_uid_prefix", ""),
                round(d["last_seen"], 3),
            ])
        return buf.getvalue()


def run_cli(store: DeviceStore, duration: float, filter_text: str, da2026_only: bool) -> int:
    store.start_scan()
    start_t = time.monotonic()
    q = filter_text.lower().strip()
    try:
        while True:
            time.sleep(1.0)
            snap = store.snapshot()
            if snap["error"]:
                print(f"[ERROR] {snap['error']}", file=sys.stderr)
                return 1
            devices = snap["devices"]
            if q:
                devices = [
                    d for d in devices
                    if q in (d["name"] or "").lower() or q in d["address"].lower()
                ]
            if da2026_only:
                devices = [
                    d for d in devices
                    if d.get("doan2026") or is_doan2026_name(d["name"])
                ]
            if sys.stdout.isatty():
                os.system("cls" if platform.system() == "Windows" else "clear")
            print(f"BLE Scanner CLI ({snap['backend']}) | Devices: {len(devices)} | Ctrl+C to stop")
            print(f"{'RSSI':>6}  {'ADDRESS':<18}  {'NAME':<22}  {'PKTS':>5}  DATA")
            print("-" * 92)
            for d in devices[:30]:
                rssi = f"{d['rssi']}dB" if d["rssi"] is not None else "--"
                name = (d["name"] or "(unnamed)")[:22]
                if d.get("doan2026"):
                    x = d["doan2026"]
                    data_str = f"DA2026 T={x['sht_temp_c']}C RH={x['sht_rh_pct']}% RFID={x['rfid_uid_prefix']} ({x['rfid_status_text']})"
                elif d["service_data"]:
                    s = d["service_data"][0]
                    data_str = f"SVC {s['uuid'][:8]}: {s['hex'][:35]}"
                elif d["manufacturer_data"]:
                    m = d["manufacturer_data"][0]
                    data_str = f"{m['company_name']} ({m['company_id']}): {m['hex'][:35]}"
                else:
                    data_str = "--"
                print(f"{rssi:>6}  {d['address']:<18}  {name:<22}  {d['packets']:>5}  {data_str}")
            if duration > 0 and (time.monotonic() - start_t) >= duration:
                break
    except KeyboardInterrupt:
        pass
    finally:
        store.stop_scan()
    return 0


def launch_desktop_gui(store: DeviceStore, preferred: str, autostart: bool) -> int:
    order = (
        ["gtk", "tk"] if platform.system() == "Linux" else ["tk", "gtk"]
    ) if preferred == "auto" else [preferred]

    errors: list[str] = []
    for kind in order:
        if kind == "gtk":
            try:
                from gui_gtk import run_gtk_app

                return run_gtk_app(store, autostart=autostart)
            except Exception as exc:
                errors.append(f"GTK3: {exc}")
        elif kind == "tk":
            try:
                from gui_tk import run_tk_app

                return run_tk_app(store, autostart=autostart)
            except Exception as exc:
                errors.append(f"Tkinter: {exc}")

    print("Error: No desktop GUI toolkit available (" + "; ".join(errors) + ").", file=sys.stderr)
    print("Tip: Run with --cli for terminal mode.", file=sys.stderr)
    return 1


def _show_startup_error(message: str) -> None:
    if sys.stderr is not None:
        print(f"Error: {message}", file=sys.stderr)
    if platform.system() == "Windows":
        try:
            import tkinter as tk
            from tkinter import messagebox

            r = tk.Tk()
            r.withdraw()
            messagebox.showerror("BLE Scanner", message)
            r.destroy()
        except Exception:
            pass


def main() -> int:
    parser = argparse.ArgumentParser(description="Native Desktop BLE Scanner & Data Inspector (Linux & Windows)")
    parser.add_argument("--backend", choices=("auto", "bleak", "bluez"), default="auto", help="BLE backend")
    parser.add_argument("--gui", choices=("auto", "gtk", "tk"), default="auto", help="Desktop GUI toolkit")
    parser.add_argument("--no-autostart", action="store_true", help="Wait for user click before scanning")
    parser.add_argument("--cli", action="store_true", help="Run in terminal CLI mode instead of desktop GUI")
    parser.add_argument("--duration", type=float, default=0.0, help="CLI mode: stop after N seconds (0=forever)")
    parser.add_argument("--filter", default="", help="CLI mode: filter by name/address substring")
    parser.add_argument("--da2026", action="store_true", help="CLI mode: show only DA2026 devices")
    args = parser.parse_args()

    try:
        backend = create_backend(args.backend)
    except RuntimeError as exc:
        _show_startup_error(str(exc))
        return 1

    store = DeviceStore(backend)
    try:
        signal.signal(signal.SIGINT, signal.SIG_DFL)
    except Exception:
        pass

    if args.cli:
        return run_cli(store, args.duration, args.filter, args.da2026)

    return launch_desktop_gui(store, preferred=args.gui, autostart=not args.no_autostart)


if __name__ == "__main__":
    raise SystemExit(main())

"""Native Windows / cross-platform Desktop GUI for BLE Scanner (Tkinter/ttk)."""

from __future__ import annotations

import json
import os
import platform
import threading
import time
import tkinter as tk
from tkinter import filedialog, ttk
from typing import Any

from decoder import is_doan2026_name


def _age_text(epoch: float | None) -> str:
    if not epoch:
        return "--"
    sec = max(0, int(round(time.time() - epoch)))
    if sec < 2:
        return "now"
    if sec < 60:
        return f"{sec}s"
    return f"{sec // 60}m {sec % 60}s"


def _device_preview(d: dict[str, Any]) -> str:
    if d.get("doan2026"):
        x = d["doan2026"]
        t = f"{x['sht_temp_c']:.2f}C" if x["sht_temp_c"] is not None else x["sht_status_text"]
        rh = f"{x['sht_rh_pct']:.1f}%" if x["sht_rh_pct"] is not None else "--"
        return f"DA2026 HTU:{t} {rh} | RFID:{x['rfid_uid_prefix']}"
    if d.get("service_data"):
        s = d["service_data"][0]
        return f"SVC {s['uuid'][:8]}: {s['hex']}"
    if d.get("manufacturer_data"):
        m = d["manufacturer_data"][0]
        return f"MFG {m['company_id']}: {m['hex']}"
    if d.get("service_uuids"):
        return f"UUID: {d['service_uuids'][0]['uuid']}"
    return "--"


def format_device_report(
    d: dict[str, Any], gatt: dict[str, Any] | None, gatt_loading: bool
) -> str:
    lines: list[str] = []
    lines.append(f"Name      : {d.get('name') or '(Unnamed)'}")
    lines.append(f"Address   : {d['address']}")
    lines.append(
        f"RSSI      : {d['rssi']} dBm  (min {d['rssi_min']} / avg {d['rssi_avg']} / max {d['rssi_max']})"
    )
    tx = f"{d['tx_power']} dBm" if d.get("tx_power") is not None else "--"
    lines.append(f"TX Power  : {tx}    Packets: {d['packets']}    Seen: {_age_text(d['last_seen'])}")

    if d.get("doan2026"):
        s = d["doan2026"]
        lines.append("")
        lines.append("=== DoAn2026 DECODED SENSOR DATA ===")
        t_str = f"{s['sht_temp_c']:.2f} C" if s["sht_temp_c"] is not None else "--"
        rh_str = f"{s['sht_rh_pct']:.2f} %" if s["sht_rh_pct"] is not None else "--"
        if s.get("format") == "mfg_02ff_bcd":
            lines.append("  Packet Format    : Silicon Labs 0x02FF Manufacturer Data (BCD + RFID UID)")
        else:
            lines.append(f"  Version / Filter : v{s['version']} / {'ON' if s['filter'] else 'OFF'}")
        lines.append(f"  HTU21D Temp / RH : {t_str}   |   {rh_str}")
        lines.append(f"  HTU21D Status    : {s['sht_status_text']} ({s['sht_status']})")
        lines.append(
            f"  RC522 RFID       : UID {s['rfid_uid_prefix']} (len {s['rfid_uid_len']}) | {s['rfid_status_text']} ({s['rfid_status']})"
        )
        lines.append(f"  Raw Payload      : {s['raw_hex']}")

    lines.append("")
    mfg = d.get("manufacturer_data") or []
    lines.append(f"=== MANUFACTURER DATA ({len(mfg)}) ===")
    if mfg:
        for m in mfg:
            lines.append(f"  {m['company_name']} ({m['company_id']}) [{m['length']} B]")
            lines.append(f"    HEX  : {m['hex'] or '(empty)'}")
            lines.append(f"    ASCII: {m['ascii']}")
    else:
        lines.append("  (none)")

    lines.append("")
    svc = d.get("service_data") or []
    lines.append(f"=== SERVICE DATA ({len(svc)}) ===")
    if svc:
        for s in svc:
            lbl = f" ({s['label']})" if s.get("label") else ""
            lines.append(f"  {s['uuid']}{lbl} [{s['length']} B]")
            lines.append(f"    HEX  : {s['hex'] or '(empty)'}")
            lines.append(f"    ASCII: {s['ascii']}")
    else:
        lines.append("  (none)")

    lines.append("")
    uuids = d.get("service_uuids") or []
    lines.append(f"=== ADVERTISED SERVICE UUIDs ({len(uuids)}) ===")
    if uuids:
        for u in uuids:
            lbl = f"  [{u['label']}]" if u.get("label") else ""
            lines.append(f"  - {u['uuid']}{lbl}")
    else:
        lines.append("  (none)")

    lines.append("")
    lines.append("=== GATT SERVICES & CHARACTERISTICS ===")
    if gatt_loading:
        lines.append(f"  Connecting to {d['address']} and reading GATT services (up to 12s)...")
    elif gatt is None:
        lines.append("  Click 'Connect & Read GATT' above to connect and read device services.")
    elif gatt.get("error"):
        lines.append(f"  ERROR: {gatt['error']}")
    else:
        svcs = gatt.get("services") or []
        if not svcs:
            lines.append("  Connected, but no GATT services were exposed.")
        for svc_item in svcs:
            desc = f" ({svc_item['description']})" if svc_item.get("description") else ""
            lines.append(f"  Service {svc_item['uuid']}{desc}")
            for ch in svc_item.get("characteristics") or []:
                props = ", ".join(ch.get("properties") or [])
                ch_desc = f" ({ch['description']})" if ch.get("description") else ""
                lines.append(f"    Char {ch['uuid']}{ch_desc} [{props}]")
                if ch.get("value_hex") is not None:
                    lines.append(f"      HEX  : {ch['value_hex'] or '(empty)'}")
                    lines.append(f"      ASCII: {ch['value_ascii']}")
                if ch.get("read_error"):
                    lines.append(f"      Read blocked: {ch['read_error']}")

    return "\n".join(lines)


class BleScannerTkApp:
    def __init__(self, store: Any, autostart: bool = True) -> None:
        self.store = store
        self.selected_addr: str | None = None
        self.gatt_cache: dict[str, dict[str, Any]] = {}
        self.gatt_loading_addr: str | None = None
        self._devices_by_addr: dict[str, dict[str, Any]] = {}
        self._after_id: str | None = None

        self.root = tk.Tk()
        self.root.title("BLE Scanner & Data Inspector")
        self.root.geometry("1260x760")
        self.root.minsize(920, 560)
        self.root.protocol("WM_DELETE_WINDOW", self._on_close)

        style = ttk.Style(self.root)
        for theme in ("vista", "clam", "default"):
            if theme in style.theme_names():
                style.theme_use(theme)
                break

        container = ttk.Frame(self.root, padding=12)
        container.pack(fill=tk.BOTH, expand=True)

        # 1. Action bar
        top = ttk.Frame(container)
        top.pack(fill=tk.X, pady=(0, 8))

        self.btn_start = ttk.Button(top, text="Start Scan", command=self.store.start_scan)
        self.btn_stop = ttk.Button(top, text="Stop", command=self.store.stop_scan)
        self.btn_clear = ttk.Button(top, text="Clear", command=self._on_clear)
        self.btn_json = ttk.Button(top, text="Export JSON", command=lambda: self._export_file("json"))
        self.btn_csv = ttk.Button(top, text="Export CSV", command=lambda: self._export_file("csv"))
        for b in (self.btn_start, self.btn_stop, self.btn_clear, self.btn_json, self.btn_csv):
            b.pack(side=tk.LEFT, padx=(0, 6))

        self.var_status = tk.StringVar(value="Ready")
        ttk.Label(top, textvariable=self.var_status).pack(side=tk.RIGHT)

        self.var_error = tk.StringVar(value="")
        self.err_frame = ttk.Frame(container)
        self.lbl_error = ttk.Label(self.err_frame, textvariable=self.var_error, foreground="#b91c1c")
        self.lbl_error.pack(side=tk.LEFT, fill=tk.X, expand=True)
        self.btn_bt_settings = ttk.Button(
            self.err_frame, text="Open Bluetooth Settings", command=self._open_bt_settings
        )

        # 2. Filter bar
        self.flt_bar = ttk.Frame(container)
        flt = self.flt_bar
        flt.pack(fill=tk.X, pady=(0, 8))

        ttk.Label(flt, text="Filter:").pack(side=tk.LEFT, padx=(0, 4))
        self.var_search = tk.StringVar()
        self.var_search.trace_add("write", lambda *_: self._refresh_ui())
        ttk.Entry(flt, textvariable=self.var_search, width=32).pack(side=tk.LEFT, fill=tk.X, expand=True, padx=(0, 10))

        self.var_named = tk.BooleanVar(value=False)
        ttk.Checkbutton(flt, text="Named only", variable=self.var_named, command=self._refresh_ui).pack(side=tk.LEFT, padx=(0, 8))

        self.var_doan = tk.BooleanVar(value=False)
        ttk.Checkbutton(flt, text="DA2026 only", variable=self.var_doan, command=self._refresh_ui).pack(side=tk.LEFT, padx=(0, 10))

        ttk.Label(flt, text="Min RSSI:").pack(side=tk.LEFT)
        self.var_rssi = tk.IntVar(value=-105)
        self.var_rssi_txt = tk.StringVar(value="-105 dBm")
        ttk.Scale(
            flt, from_=-105, to=-30, variable=self.var_rssi, orient=tk.HORIZONTAL, length=110,
            command=self._on_rssi_slide,
        ).pack(side=tk.LEFT, padx=4)
        ttk.Label(flt, textvariable=self.var_rssi_txt, width=9).pack(side=tk.LEFT, padx=(0, 8))

        self.var_sort = tk.StringVar(value="Strongest RSSI")
        sort_box = ttk.Combobox(
            flt, textvariable=self.var_sort, state="readonly", width=18,
            values=("Strongest RSSI", "Most Recent", "Most Packets", "Name A-Z"),
        )
        sort_box.bind("<<ComboboxSelected>>", lambda *_: self._refresh_ui())
        sort_box.pack(side=tk.LEFT)

        # 3. Main split pane
        paned = ttk.PanedWindow(container, orient=tk.HORIZONTAL)
        paned.pack(fill=tk.BOTH, expand=True)

        # Left: Device table
        left = ttk.Frame(paned)
        cols = ("rssi", "name", "address", "vendor", "preview", "pkts", "seen")
        self.tree = ttk.Treeview(left, columns=cols, show="headings", selectmode="browse")
        col_defs = [
            ("rssi", "RSSI", 76),
            ("name", "Device Name", 160),
            ("address", "Address", 140),
            ("vendor", "Vendor", 120),
            ("preview", "Data Preview", 210),
            ("pkts", "Pkts", 48),
            ("seen", "Seen", 54),
        ]
        for key, heading, w in col_defs:
            self.tree.heading(key, text=heading)
            self.tree.column(key, width=w, minwidth=44, anchor=tk.W)

        yscroll = ttk.Scrollbar(left, orient=tk.VERTICAL, command=self.tree.yview)
        xscroll = ttk.Scrollbar(left, orient=tk.HORIZONTAL, command=self.tree.xview)
        self.tree.configure(yscrollcommand=yscroll.set, xscrollcommand=xscroll.set)
        self.tree.grid(row=0, column=0, sticky="nsew")
        yscroll.grid(row=0, column=1, sticky="ns")
        xscroll.grid(row=1, column=0, sticky="ew")
        left.rowconfigure(0, weight=1)
        left.columnconfigure(0, weight=1)
        self.tree.bind("<<TreeviewSelect>>", self._on_select)
        paned.add(left, weight=3)

        # Right: Device Data Inspector
        right = ttk.Frame(paned, padding=(8, 0, 0, 0))
        insp_head = ttk.Frame(right)
        insp_head.pack(fill=tk.X, pady=(0, 6))
        ttk.Label(insp_head, text="Device Data Inspector", font=("Segoe UI", 10, "bold")).pack(side=tk.LEFT)
        self.btn_gatt = ttk.Button(insp_head, text="Connect & Read GATT", command=self._on_read_gatt, state=tk.DISABLED)
        self.btn_gatt.pack(side=tk.RIGHT)
        self.btn_copy = ttk.Button(insp_head, text="Copy MAC", command=self._on_copy_mac, state=tk.DISABLED)
        self.btn_copy.pack(side=tk.RIGHT, padx=(0, 6))

        txt_wrap = ttk.Frame(right)
        txt_wrap.pack(fill=tk.BOTH, expand=True)
        self.txt = tk.Text(txt_wrap, wrap=tk.WORD, font=("Consolas", 10), padx=8, pady=8, state=tk.DISABLED)
        ty = ttk.Scrollbar(txt_wrap, orient=tk.VERTICAL, command=self.txt.yview)
        self.txt.configure(yscrollcommand=ty.set)
        self.txt.pack(side=tk.LEFT, fill=tk.BOTH, expand=True)
        ty.pack(side=tk.RIGHT, fill=tk.Y)
        self._set_text(
            "Select any BLE device on the left to inspect its Manufacturer Data,\n"
            "Service Data, Advertised UUIDs, decoded DoAn2026 sensors, and GATT services."
        )
        paned.add(right, weight=2)

        if autostart:
            self.store.start_scan()
        self._schedule_tick()

    def _set_text(self, content: str) -> None:
        self.txt.configure(state=tk.NORMAL)
        self.txt.delete("1.0", tk.END)
        self.txt.insert("1.0", content)
        self.txt.configure(state=tk.DISABLED)

    def _on_rssi_slide(self, val: str) -> None:
        v = int(round(float(val) / 5.0) * 5)
        self.var_rssi_txt.set(f"{v} dBm")
        self._refresh_ui()

    def _open_bt_settings(self) -> None:
        if platform.system() == "Windows":
            try:
                os.startfile("ms-settings:bluetooth")
            except Exception:
                pass

    def _on_clear(self) -> None:
        self.selected_addr = None
        self.gatt_cache.clear()
        self.store.clear()
        self._refresh_ui()

    def _on_copy_mac(self) -> None:
        if not self.selected_addr:
            return
        self.root.clipboard_clear()
        self.root.clipboard_append(self.selected_addr)

    def _on_select(self, *_: Any) -> None:
        sel = self.tree.selection()
        self.selected_addr = sel[0] if sel else None
        self._render_inspector()

    def _on_read_gatt(self) -> None:
        addr = self.selected_addr
        if not addr or self.gatt_loading_addr:
            return
        self.gatt_loading_addr = addr
        self._render_inspector()

        def worker() -> None:
            try:
                res = self.store.backend.inspect_gatt(addr, timeout=12.0)
            except Exception as exc:
                res = {"address": addr, "error": str(exc)}
            self.root.after(0, lambda: self._on_gatt_done(addr, res))

        threading.Thread(target=worker, daemon=True).start()

    def _on_gatt_done(self, addr: str, result: dict[str, Any]) -> None:
        self.gatt_cache[addr] = result
        if self.gatt_loading_addr == addr:
            self.gatt_loading_addr = None
        self._render_inspector()

    def _export_file(self, kind: str) -> None:
        ext = f".{kind}"
        path = filedialog.asksaveasfilename(
            parent=self.root,
            title=f"Export BLE devices ({kind.upper()})",
            defaultextension=ext,
            initialfile=f"ble_devices{ext}",
            filetypes=[(f"{kind.upper()} files", f"*{ext}"), ("All files", "*.*")],
        )
        if not path:
            return
        if kind == "json":
            data = json.dumps(self.store.snapshot(), indent=2, ensure_ascii=False)
        else:
            data = self.store.export_csv()
        with open(path, "w", encoding="utf-8") as fh:
            fh.write(data)

    def _filtered_devices(self, devices: list[dict[str, Any]]) -> list[dict[str, Any]]:
        q = self.var_search.get().strip().lower()
        named_only = self.var_named.get()
        doan_only = self.var_doan.get()
        min_rssi = int(self.var_rssi.get())
        sort_label = self.var_sort.get()

        result = []
        for d in devices:
            if named_only and not d.get("name"):
                continue
            if doan_only and not d.get("doan2026") and not is_doan2026_name(d.get("name")):
                continue
            if d.get("rssi") is not None and d["rssi"] < min_rssi:
                continue
            if q:
                hay = " ".join(
                    [d.get("name") or "", d["address"]]
                    + [f"{m['company_name']} {m['company_id']} {m['hex']}" for m in d.get("manufacturer_data") or []]
                    + [f"{s['uuid']} {s['label']} {s['hex']}" for s in d.get("service_data") or []]
                    + [u["uuid"] for u in d.get("service_uuids") or []]
                ).lower()
                if q not in hay:
                    continue
            result.append(d)

        if sort_label == "Strongest RSSI":
            result.sort(key=lambda x: x["rssi"] if x["rssi"] is not None else -999, reverse=True)
        elif sort_label == "Most Recent":
            result.sort(key=lambda x: x["last_seen"], reverse=True)
        elif sort_label == "Most Packets":
            result.sort(key=lambda x: x["packets"], reverse=True)
        else:
            result.sort(key=lambda x: (x.get("name") or "zzz").lower())
        return result

    def _schedule_tick(self) -> None:
        self._refresh_ui()
        self._after_id = self.root.after(500, self._schedule_tick)

    def _refresh_ui(self) -> None:
        snap = self.store.snapshot()
        all_devs = snap["devices"]
        self._devices_by_addr = {d["address"]: d for d in all_devs}
        shown = self._filtered_devices(all_devs)

        scanning = bool(snap["scanning"])
        self.btn_start.configure(state=tk.DISABLED if scanning else tk.NORMAL)
        self.btn_stop.configure(state=tk.NORMAL if scanning else tk.DISABLED)
        state_txt = "SCANNING" if scanning else "STOPPED"
        self.var_status.set(f"{state_txt}  |  {len(shown)} / {len(all_devs)} devices  |  {snap['backend']}")

        err = snap.get("error")
        if err:
            self.var_error.set(f"Error: {err}")
            if not self.err_frame.winfo_ismapped():
                self.err_frame.pack(fill=tk.X, pady=(0, 6), before=self.flt_bar)
            if platform.system() == "Windows" and "bluetooth" in err.lower():
                if not self.btn_bt_settings.winfo_ismapped():
                    self.btn_bt_settings.pack(side=tk.RIGHT, padx=(8, 0))
            elif self.btn_bt_settings.winfo_ismapped():
                self.btn_bt_settings.pack_forget()
        elif self.err_frame.winfo_ismapped():
            self.err_frame.pack_forget()

        existing = set(self.tree.get_children())
        wanted_ids: list[str] = []
        for idx, d in enumerate(shown):
            iid = d["address"]
            wanted_ids.append(iid)
            rssi_s = f"{d['rssi']} dBm" if d["rssi"] is not None else "--"
            name_s = d.get("name") or "(Unnamed)"
            if d.get("doan2026"):
                name_s = f"[DA2026] {name_s}"
            vendor_s = (
                ", ".join(m["company_name"] for m in d["manufacturer_data"])
                if d.get("manufacturer_data")
                else "--"
            )
            vals = (rssi_s, name_s, d["address"], vendor_s, _device_preview(d), str(d["packets"]), _age_text(d["last_seen"]))
            if iid in existing:
                self.tree.item(iid, values=vals)
                self.tree.move(iid, "", idx)
            else:
                self.tree.insert("", idx, iid=iid, values=vals)
        for stale in existing - set(wanted_ids):
            self.tree.delete(stale)
        if self.selected_addr and self.selected_addr in wanted_ids:
            if self.tree.selection() != (self.selected_addr,):
                self.tree.selection_set(self.selected_addr)

        self._render_inspector()

    def _render_inspector(self) -> None:
        d = self._devices_by_addr.get(self.selected_addr or "")
        if not d:
            self.btn_copy.configure(state=tk.DISABLED)
            self.btn_gatt.configure(state=tk.DISABLED, text="Connect & Read GATT")
            return
        loading = self.gatt_loading_addr == d["address"]
        self.btn_copy.configure(state=tk.NORMAL)
        self.btn_gatt.configure(
            state=tk.DISABLED if loading else tk.NORMAL,
            text="Reading GATT..." if loading else "Connect & Read GATT",
        )
        self._set_text(format_device_report(d, self.gatt_cache.get(d["address"]), loading))

    def _on_close(self) -> None:
        if self._after_id:
            try:
                self.root.after_cancel(self._after_id)
            except Exception:
                pass
        self.store.stop_scan()
        self.root.destroy()

    def run(self) -> int:
        self.root.mainloop()
        return 0


def run_tk_app(store: Any, autostart: bool = True) -> int:
    return BleScannerTkApp(store, autostart=autostart).run()

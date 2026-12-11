"""Native Linux Desktop GUI for BLE Scanner & Data Inspector (GTK 3)."""

from __future__ import annotations

import json
import threading
import time
from typing import Any

from decoder import is_doan2026_name

import gi

gi.require_version("Gdk", "3.0")
gi.require_version("Gtk", "3.0")
from gi.repository import Gdk, GLib, Gtk, Pango  # noqa: E402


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


class BleScannerGtkWindow(Gtk.Window):
    def __init__(self, store: Any, autostart: bool = True) -> None:
        super().__init__(title="BLE Scanner & Data Inspector (Linux)")
        self.store = store
        self.selected_addr: str | None = None
        self.gatt_cache: dict[str, dict[str, Any]] = {}
        self.gatt_loading_addr: str | None = None
        self._devices_by_addr: dict[str, dict[str, Any]] = {}
        self._updating_tree = False

        self.set_default_size(1260, 760)
        self.set_border_width(12)
        self.connect("delete-event", self._on_close)

        root = Gtk.Box(orientation=Gtk.Orientation.VERTICAL, spacing=10)
        self.add(root)

        # 1. Top action bar
        top = Gtk.Box(orientation=Gtk.Orientation.HORIZONTAL, spacing=8)
        root.pack_start(top, False, False, 0)

        self.btn_start = Gtk.Button(label="Start Scan")
        self.btn_start.get_style_context().add_class("suggested-action")
        self.btn_start.connect("clicked", lambda *_: self.store.start_scan())

        self.btn_stop = Gtk.Button(label="Stop")
        self.btn_stop.get_style_context().add_class("destructive-action")
        self.btn_stop.connect("clicked", lambda *_: self.store.stop_scan())

        self.btn_clear = Gtk.Button(label="Clear")
        self.btn_clear.connect("clicked", self._on_clear)

        self.btn_export_json = Gtk.Button(label="Export JSON")
        self.btn_export_json.connect("clicked", lambda *_: self._export_file("json"))

        self.btn_export_csv = Gtk.Button(label="Export CSV")
        self.btn_export_csv.connect("clicked", lambda *_: self._export_file("csv"))

        self.lbl_status = Gtk.Label(label="Ready")
        self.lbl_status.set_xalign(1.0)
        self.lbl_status.set_ellipsize(Pango.EllipsizeMode.END)

        for w in (self.btn_start, self.btn_stop, self.btn_clear, self.btn_export_json, self.btn_export_csv):
            top.pack_start(w, False, False, 0)
        top.pack_end(self.lbl_status, True, True, 4)

        # Error bar
        self.lbl_error = Gtk.Label()
        self.lbl_error.set_xalign(0.0)
        self.lbl_error.set_line_wrap(True)
        self.lbl_error.set_no_show_all(True)
        root.pack_start(self.lbl_error, False, False, 0)

        # 2. Filter bar
        flt = Gtk.Box(orientation=Gtk.Orientation.HORIZONTAL, spacing=10)
        root.pack_start(flt, False, False, 0)

        self.ent_search = Gtk.SearchEntry()
        self.ent_search.set_placeholder_text("Filter by Name, MAC, Company, UUID...")
        self.ent_search.connect("search-changed", lambda *_: self._refresh_ui())
        flt.pack_start(self.ent_search, True, True, 0)

        self.chk_named = Gtk.CheckButton(label="Named only")
        self.chk_named.connect("toggled", lambda *_: self._refresh_ui())
        flt.pack_start(self.chk_named, False, False, 0)

        self.chk_doan = Gtk.CheckButton(label="DA2026 only")
        self.chk_doan.connect("toggled", lambda *_: self._refresh_ui())
        flt.pack_start(self.chk_doan, False, False, 0)

        flt.pack_start(Gtk.Label(label="Min RSSI:"), False, False, 0)
        self.scale_rssi = Gtk.Scale.new_with_range(Gtk.Orientation.HORIZONTAL, -105, -30, 5)
        self.scale_rssi.set_value(-105)
        self.scale_rssi.set_draw_value(False)
        self.scale_rssi.set_size_request(110, -1)
        self.scale_rssi.connect("value-changed", self._on_rssi_changed)
        flt.pack_start(self.scale_rssi, False, False, 0)

        self.lbl_rssi = Gtk.Label(label="-105 dBm")
        self.lbl_rssi.set_width_chars(8)
        flt.pack_start(self.lbl_rssi, False, False, 0)

        self.cmb_sort = Gtk.ComboBoxText()
        for key, title in (
            ("rssi", "Sort: Strongest RSSI"),
            ("last_seen", "Sort: Most Recent"),
            ("packets", "Sort: Most Packets"),
            ("name", "Sort: Name A-Z"),
        ):
            self.cmb_sort.append(key, title)
        self.cmb_sort.set_active_id("rssi")
        self.cmb_sort.connect("changed", lambda *_: self._refresh_ui())
        flt.pack_start(self.cmb_sort, False, False, 0)

        # 3. Main split pane: Left device table | Right data inspector
        paned = Gtk.Paned(orientation=Gtk.Orientation.HORIZONTAL)
        paned.set_position(740)
        root.pack_start(paned, True, True, 0)

        # Left: Device TreeView
        # Columns: rssi_str, name, address, vendor, preview, pkts_str, age_str
        self.liststore = Gtk.ListStore(str, str, str, str, str, str, str)
        self.treeview = Gtk.TreeView(model=self.liststore)
        self.treeview.set_headers_visible(True)
        self.treeview.set_enable_search(False)

        col_specs = [
            ("RSSI", 0, 82),
            ("Device Name", 1, 165),
            ("Address", 2, 145),
            ("Vendor", 3, 125),
            ("Data Preview", 4, 210),
            ("Pkts", 5, 52),
            ("Seen", 6, 55),
        ]
        for title, idx, width in col_specs:
            renderer = Gtk.CellRendererText()
            renderer.set_property("ellipsize", Pango.EllipsizeMode.END)
            if idx in (0, 2, 4, 5, 6):
                renderer.set_property("family", "Monospace")
            col = Gtk.TreeViewColumn(title, renderer, text=idx)
            col.set_resizable(True)
            col.set_min_width(width)
            col.set_sizing(Gtk.TreeViewColumnSizing.FIXED)
            col.set_fixed_width(width)
            self.treeview.append_column(col)

        sel = self.treeview.get_selection()
        sel.set_mode(Gtk.SelectionMode.SINGLE)
        sel.connect("changed", self._on_selection_changed)

        left_scroll = Gtk.ScrolledWindow()
        left_scroll.set_policy(Gtk.PolicyType.AUTOMATIC, Gtk.PolicyType.AUTOMATIC)
        left_scroll.set_shadow_type(Gtk.ShadowType.IN)
        left_scroll.add(self.treeview)
        paned.pack1(left_scroll, True, False)

        # Right: Device Data Inspector
        right_box = Gtk.Box(orientation=Gtk.Orientation.VERTICAL, spacing=8)
        right_box.set_margin_start(8)

        insp_head = Gtk.Box(orientation=Gtk.Orientation.HORIZONTAL, spacing=8)
        lbl_insp = Gtk.Label()
        lbl_insp.set_markup("<b>Device Data Inspector</b>")
        lbl_insp.set_xalign(0.0)
        insp_head.pack_start(lbl_insp, True, True, 0)

        self.btn_copy_mac = Gtk.Button(label="Copy MAC")
        self.btn_copy_mac.set_sensitive(False)
        self.btn_copy_mac.connect("clicked", self._on_copy_mac)
        insp_head.pack_start(self.btn_copy_mac, False, False, 0)

        self.btn_gatt = Gtk.Button(label="Connect & Read GATT")
        self.btn_gatt.set_sensitive(False)
        self.btn_gatt.connect("clicked", self._on_read_gatt)
        insp_head.pack_start(self.btn_gatt, False, False, 0)
        right_box.pack_start(insp_head, False, False, 0)

        self.txt_inspector = Gtk.TextView()
        self.txt_inspector.set_editable(False)
        self.txt_inspector.set_cursor_visible(False)
        self.txt_inspector.set_monospace(True)
        self.txt_inspector.set_wrap_mode(Gtk.WrapMode.WORD_CHAR)
        self.txt_inspector.set_left_margin(10)
        self.txt_inspector.set_right_margin(10)
        self.txt_inspector.set_top_margin(8)
        self.txt_inspector.set_bottom_margin(8)
        self.txt_inspector.get_buffer().set_text(
            "Select any BLE device on the left to inspect its Manufacturer Data,\n"
            "Service Data, Advertised UUIDs, decoded DoAn2026 sensors, and GATT services."
        )

        right_scroll = Gtk.ScrolledWindow()
        right_scroll.set_policy(Gtk.PolicyType.AUTOMATIC, Gtk.PolicyType.AUTOMATIC)
        right_scroll.set_shadow_type(Gtk.ShadowType.IN)
        right_scroll.add(self.txt_inspector)
        right_box.pack_start(right_scroll, True, True, 0)
        paned.pack2(right_box, True, False)

        if autostart:
            self.store.start_scan()

        self._timer_id = GLib.timeout_add(500, self._on_tick)
        self._refresh_ui()

    def _on_rssi_changed(self, scale: Gtk.Scale) -> None:
        self.lbl_rssi.set_text(f"{int(scale.get_value())} dBm")
        self._refresh_ui()

    def _on_clear(self, *_: Any) -> None:
        self.selected_addr = None
        self.gatt_cache.clear()
        self.store.clear()
        self._refresh_ui()

    def _on_copy_mac(self, *_: Any) -> None:
        if not self.selected_addr:
            return
        cb = Gtk.Clipboard.get(Gdk.SELECTION_CLIPBOARD)
        cb.set_text(self.selected_addr, -1)

    def _on_selection_changed(self, selection: Gtk.TreeSelection) -> None:
        if self._updating_tree:
            return
        model, tree_iter = selection.get_selected()
        if tree_iter is not None:
            self.selected_addr = model.get_value(tree_iter, 2)
        else:
            self.selected_addr = None
        self._render_inspector()

    def _on_read_gatt(self, *_: Any) -> None:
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
            GLib.idle_add(self._on_gatt_done, addr, res)

        threading.Thread(target=worker, daemon=True).start()

    def _on_gatt_done(self, addr: str, result: dict[str, Any]) -> bool:
        self.gatt_cache[addr] = result
        if self.gatt_loading_addr == addr:
            self.gatt_loading_addr = None
        self._render_inspector()
        return False

    def _export_file(self, kind: str) -> None:
        dlg = Gtk.FileChooserDialog(
            title=f"Export BLE devices as {kind.upper()}",
            parent=self,
            action=Gtk.FileChooserAction.SAVE,
        )
        dlg.add_buttons(Gtk.STOCK_CANCEL, Gtk.ResponseType.CANCEL, Gtk.STOCK_SAVE, Gtk.ResponseType.OK)
        dlg.set_do_overwrite_confirmation(True)
        dlg.set_current_name(f"ble_devices.{kind}")
        if dlg.run() == Gtk.ResponseType.OK:
            out_path = dlg.get_filename()
            if out_path:
                if kind == "json":
                    data = json.dumps(self.store.snapshot(), indent=2, ensure_ascii=False)
                else:
                    data = self.store.export_csv()
                with open(out_path, "w", encoding="utf-8") as fh:
                    fh.write(data)
        dlg.destroy()

    def _filtered_devices(self, devices: list[dict[str, Any]]) -> list[dict[str, Any]]:
        q = self.ent_search.get_text().strip().lower()
        named_only = self.chk_named.get_active()
        doan_only = self.chk_doan.get_active()
        min_rssi = int(self.scale_rssi.get_value())
        sort_by = self.cmb_sort.get_active_id() or "rssi"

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

        if sort_by == "rssi":
            result.sort(key=lambda x: x["rssi"] if x["rssi"] is not None else -999, reverse=True)
        elif sort_by == "last_seen":
            result.sort(key=lambda x: x["last_seen"], reverse=True)
        elif sort_by == "packets":
            result.sort(key=lambda x: x["packets"], reverse=True)
        else:
            result.sort(key=lambda x: (x.get("name") or "zzz").lower())
        return result

    def _on_tick(self) -> bool:
        self._refresh_ui()
        return True

    def _refresh_ui(self) -> None:
        snap = self.store.snapshot()
        all_devs = snap["devices"]
        self._devices_by_addr = {d["address"]: d for d in all_devs}
        shown = self._filtered_devices(all_devs)

        scanning = bool(snap["scanning"])
        self.btn_start.set_sensitive(not scanning)
        self.btn_stop.set_sensitive(scanning)
        state_txt = "SCANNING" if scanning else "STOPPED"
        self.lbl_status.set_text(
            f"{state_txt}  |  {len(shown)} / {len(all_devs)} devices  |  {snap['backend']}"
        )

        if snap.get("error"):
            self.lbl_error.set_markup(f"<span foreground='#ef4444'><b>Error:</b> {GLib.markup_escape_text(snap['error'])}</span>")
            self.lbl_error.show()
        else:
            self.lbl_error.hide()

        self._updating_tree = True
        try:
            self.liststore.clear()
            selected_iter = None
            for d in shown:
                rssi_s = f"{d['rssi']} dBm" if d["rssi"] is not None else "--"
                name_s = d.get("name") or "(Unnamed)"
                if d.get("doan2026"):
                    name_s = f"[DA2026] {name_s}"
                vendor_s = (
                    ", ".join(m["company_name"] for m in d["manufacturer_data"])
                    if d.get("manufacturer_data")
                    else "--"
                )
                it = self.liststore.append([
                    rssi_s,
                    name_s,
                    d["address"],
                    vendor_s,
                    _device_preview(d),
                    str(d["packets"]),
                    _age_text(d["last_seen"]),
                ])
                if d["address"] == self.selected_addr:
                    selected_iter = it
            if selected_iter is not None:
                self.treeview.get_selection().select_iter(selected_iter)
        finally:
            self._updating_tree = False

        self._render_inspector()

    def _render_inspector(self) -> None:
        d = self._devices_by_addr.get(self.selected_addr or "")
        if not d:
            self.btn_copy_mac.set_sensitive(False)
            self.btn_gatt.set_sensitive(False)
            self.btn_gatt.set_label("Connect & Read GATT")
            return
        loading = self.gatt_loading_addr == d["address"]
        self.btn_copy_mac.set_sensitive(True)
        self.btn_gatt.set_sensitive(not loading)
        self.btn_gatt.set_label("Reading GATT..." if loading else "Connect & Read GATT")
        report = format_device_report(d, self.gatt_cache.get(d["address"]), loading)
        self.txt_inspector.get_buffer().set_text(report)

    def _on_close(self, *_: Any) -> bool:
        if self._timer_id:
            GLib.source_remove(self._timer_id)
            self._timer_id = 0
        self.store.stop_scan()
        Gtk.main_quit()
        return False


def run_gtk_app(store: Any, autostart: bool = True) -> int:
    win = BleScannerGtkWindow(store, autostart=autostart)
    win.show_all()
    Gtk.main()
    return 0

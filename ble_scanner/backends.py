"""Cross-platform BLE scanning & GATT inspection backends (Windows + Linux).

Selection priority:
  1. BleakBackend     - Uses `bleak` (Windows WinRT / Linux BlueZ / macOS CoreBluetooth).
  2. BluezDbusBackend - Pure Linux fallback using system `python3-dbus` + `org.bluez`
                        (zero pip packages required on Ubuntu/Debian/Fedora).
"""

from __future__ import annotations

import asyncio
import platform
import threading
import time
from typing import Any, Callable

from decoder import bytes_to_ascii, bytes_to_hex, describe_uuid

AdvCallback = Callable[[dict[str, Any]], None]
ErrorCallback = Callable[[str], None]


class BaseBleBackend:
    name: str = "Unknown"

    def start(self, on_adv: AdvCallback, on_error: ErrorCallback) -> None:
        raise NotImplementedError

    def stop(self) -> None:
        raise NotImplementedError

    def inspect_gatt(self, address: str, timeout: float = 12.0) -> dict[str, Any]:
        raise NotImplementedError


class BleakBackend(BaseBleBackend):
    """Cross-platform BLE backend powered by Bleak (Windows WinRT + Linux BlueZ)."""

    def __init__(self) -> None:
        import bleak  # noqa: F401

        sys_name = platform.system()
        driver = "WinRT" if sys_name == "Windows" else ("BlueZ" if sys_name == "Linux" else sys_name)
        self.name = f"Bleak ({driver})"
        self._thread: threading.Thread | None = None
        self._loop: asyncio.AbstractEventLoop | None = None
        self._stop_evt: asyncio.Event | None = None
        self._lock = threading.Lock()
        self._running = False

    def start(self, on_adv: AdvCallback, on_error: ErrorCallback) -> None:
        with self._lock:
            if self._running:
                return
            self._running = True
            self._thread = threading.Thread(
                target=self._run_loop, args=(on_adv, on_error), name="bleak-scanner", daemon=True
            )
            self._thread.start()

    def _run_loop(self, on_adv: AdvCallback, on_error: ErrorCallback) -> None:
        loop = asyncio.new_event_loop()
        asyncio.set_event_loop(loop)
        stop_evt = asyncio.Event()
        with self._lock:
            self._loop = loop
            self._stop_evt = stop_evt
        try:
            loop.run_until_complete(self._scan_async(on_adv, on_error, stop_evt))
        except Exception as exc:
            on_error(f"BLE scan error: {exc}")
        finally:
            with self._lock:
                self._running = False
                self._loop = None
                self._stop_evt = None
            loop.close()

    async def _scan_async(
        self, on_adv: AdvCallback, on_error: ErrorCallback, stop_evt: asyncio.Event
    ) -> None:
        from bleak import BleakScanner

        def detection_callback(device: Any, adv: Any) -> None:
            name = (adv.local_name or device.name or "").strip()
            mfg = {int(k): bytes(v) for k, v in (adv.manufacturer_data or {}).items()}
            svc = {str(k).lower(): bytes(v) for k, v in (adv.service_data or {}).items()}
            uuids = [str(u).lower() for u in (adv.service_uuids or [])]
            on_adv({
                "address": str(device.address),
                "name": name,
                "rssi": int(adv.rssi) if adv.rssi is not None else None,
                "tx_power": int(adv.tx_power) if adv.tx_power is not None else None,
                "service_uuids": uuids,
                "manufacturer_data": mfg,
                "service_data": svc,
                "connectable": True,
            })

        try:
            scanner = BleakScanner(detection_callback=detection_callback, scanning_mode="active")
        except TypeError:
            scanner = BleakScanner(detection_callback=detection_callback)
        try:
            await scanner.start()
        except Exception as exc:
            msg = str(exc)
            if "POWERED_OFF" in msg or "not powered on" in msg.lower():
                on_error("Bluetooth is turned OFF on this PC. Turn on Bluetooth in Windows Settings, then click 'Start Scan'.")
            else:
                on_error(f"Cannot start Bleak scanner: {msg}")
            return
        try:
            await stop_evt.wait()
        finally:
            try:
                await scanner.stop()
            except Exception:
                pass

    def stop(self) -> None:
        with self._lock:
            loop = self._loop
            stop_evt = self._stop_evt
            thread = self._thread
        if loop and stop_evt and not loop.is_closed():
            loop.call_soon_threadsafe(stop_evt.set)
        if thread and thread.is_alive():
            thread.join(timeout=4.0)

    def inspect_gatt(self, address: str, timeout: float = 12.0) -> dict[str, Any]:
        return asyncio.run(self._inspect_gatt_async(address, timeout))

    async def _inspect_gatt_async(self, address: str, timeout: float) -> dict[str, Any]:
        from bleak import BleakClient

        services_out: list[dict[str, Any]] = []
        async with BleakClient(address, timeout=timeout) as client:
            for svc in client.services:
                chars_out: list[dict[str, Any]] = []
                for ch in svc.characteristics:
                    props = list(ch.properties or [])
                    val_hex = None
                    val_ascii = None
                    read_err = None
                    if "read" in props:
                        try:
                            raw = bytes(await client.read_gatt_char(ch.uuid))
                            val_hex = bytes_to_hex(raw)
                            val_ascii = bytes_to_ascii(raw)
                        except Exception as exc:
                            read_err = str(exc)
                    chars_out.append({
                        "uuid": str(ch.uuid).lower(),
                        "description": ch.description or describe_uuid(str(ch.uuid)),
                        "properties": props,
                        "value_hex": val_hex,
                        "value_ascii": val_ascii,
                        "read_error": read_err,
                    })
                services_out.append({
                    "uuid": str(svc.uuid).lower(),
                    "description": svc.description or describe_uuid(str(svc.uuid)),
                    "characteristics": chars_out,
                })
        return {"address": address, "connected": True, "services": services_out}


class BluezDbusBackend(BaseBleBackend):
    """Zero-pip Linux BLE backend using system python3-dbus + BlueZ org.bluez."""

    def __init__(self) -> None:
        import dbus  # noqa: F401

        self.name = "BlueZ D-Bus (Linux native)"
        self._stop_flag = threading.Event()
        self._thread: threading.Thread | None = None
        self._lock = threading.Lock()
        self._adapter_path: str | None = None

    @staticmethod
    def _find_adapter(bus: Any) -> str | None:
        import dbus

        om = dbus.Interface(bus.get_object("org.bluez", "/"), "org.freedesktop.DBus.ObjectManager")
        objs = om.GetManagedObjects()
        for path, ifaces in sorted(objs.items()):
            if "org.bluez.Adapter1" in ifaces:
                return str(path)
        return None

    def start(self, on_adv: AdvCallback, on_error: ErrorCallback) -> None:
        with self._lock:
            if self._thread and self._thread.is_alive():
                return
            self._stop_flag.clear()
            self._thread = threading.Thread(
                target=self._run, args=(on_adv, on_error), name="bluez-scanner", daemon=True
            )
            self._thread.start()

    def _run(self, on_adv: AdvCallback, on_error: ErrorCallback) -> None:
        import dbus

        bus = dbus.SystemBus(private=True)
        adapter_path = self._find_adapter(bus)
        if not adapter_path:
            on_error("No Bluetooth adapter found via BlueZ (check `bluetoothctl show`).")
            bus.close()
            return
        self._adapter_path = adapter_path

        adapter_obj = bus.get_object("org.bluez", adapter_path)
        adapter = dbus.Interface(adapter_obj, "org.bluez.Adapter1")
        adapter_props = dbus.Interface(adapter_obj, "org.freedesktop.DBus.Properties")
        om = dbus.Interface(bus.get_object("org.bluez", "/"), "org.freedesktop.DBus.ObjectManager")

        try:
            if not bool(adapter_props.Get("org.bluez.Adapter1", "Powered")):
                adapter_props.Set("org.bluez.Adapter1", "Powered", dbus.Boolean(True))
        except Exception:
            pass

        started_by_us = False
        try:
            try:
                adapter.SetDiscoveryFilter({
                    "Transport": dbus.String("le"),
                    "DuplicateData": dbus.Boolean(True),
                })
            except Exception:
                pass
            try:
                adapter.StartDiscovery()
                started_by_us = True
            except dbus.DBusException as exc:
                if "InProgress" not in str(exc):
                    on_error(f"BlueZ StartDiscovery failed: {exc}")
                    return

            last_sig: dict[str, tuple[Any, float]] = {}
            while not self._stop_flag.is_set():
                try:
                    objs = om.GetManagedObjects()
                except Exception as exc:
                    on_error(f"BlueZ poll failed: {exc}")
                    break

                now = time.monotonic()
                prefix = adapter_path + "/dev_"
                for path, ifaces in objs.items():
                    spath = str(path)
                    if not spath.startswith(prefix) or "org.bluez.Device1" not in ifaces:
                        continue
                    dev = ifaces["org.bluez.Device1"]
                    if "RSSI" not in dev:
                        continue
                    addr = str(dev.get("Address", ""))
                    if not addr:
                        continue
                    name = str(dev.get("Name", "") or dev.get("Alias", "") or "").strip()
                    if name.replace("-", ":").upper() == addr.upper():
                        name = ""
                    rssi = int(dev["RSSI"])
                    tx_power = int(dev["TxPower"]) if "TxPower" in dev else None
                    uuids = sorted(str(u).lower() for u in dev.get("UUIDs", []))
                    mfg = {
                        int(k): bytes(bytearray(v))
                        for k, v in dev.get("ManufacturerData", {}).items()
                    }
                    svc = {
                        str(k).lower(): bytes(bytearray(v))
                        for k, v in dev.get("ServiceData", {}).items()
                    }
                    sig = (
                        name,
                        rssi,
                        tx_power,
                        tuple(uuids),
                        tuple(sorted(mfg.items())),
                        tuple(sorted(svc.items())),
                    )
                    prev = last_sig.get(addr)
                    if prev is None or prev[0] != sig or (now - prev[1]) >= 2.0:
                        last_sig[addr] = (sig, now)
                        on_adv({
                            "address": addr,
                            "name": name,
                            "rssi": rssi,
                            "tx_power": tx_power,
                            "service_uuids": uuids,
                            "manufacturer_data": mfg,
                            "service_data": svc,
                            "connectable": True,
                        })

                self._stop_flag.wait(0.35)
        finally:
            if started_by_us:
                try:
                    adapter.StopDiscovery()
                except Exception:
                    pass
            bus.close()

    def stop(self) -> None:
        self._stop_flag.set()
        with self._lock:
            thread = self._thread
        if thread and thread.is_alive():
            thread.join(timeout=4.0)

    def inspect_gatt(self, address: str, timeout: float = 12.0) -> dict[str, Any]:
        import dbus

        bus = dbus.SystemBus(private=True)
        try:
            om = dbus.Interface(
                bus.get_object("org.bluez", "/"), "org.freedesktop.DBus.ObjectManager"
            )
            objs = om.GetManagedObjects()
            dev_path = None
            target = address.upper()
            for path, ifaces in objs.items():
                dev = ifaces.get("org.bluez.Device1")
                if dev and str(dev.get("Address", "")).upper() == target:
                    dev_path = str(path)
                    break
            if not dev_path:
                raise RuntimeError(f"Device {address} not found in BlueZ cache. Scan first.")

            dev_obj = bus.get_object("org.bluez", dev_path)
            dev_iface = dbus.Interface(dev_obj, "org.bluez.Device1")
            dev_props = dbus.Interface(dev_obj, "org.freedesktop.DBus.Properties")

            was_connected = bool(dev_props.Get("org.bluez.Device1", "Connected"))
            if not was_connected:
                dev_iface.Connect(timeout=timeout)
            try:
                deadline = time.monotonic() + timeout
                while time.monotonic() < deadline:
                    if bool(dev_props.Get("org.bluez.Device1", "ServicesResolved")):
                        break
                    time.sleep(0.15)

                objs = om.GetManagedObjects()
                svc_map: dict[str, dict[str, Any]] = {}
                for path, ifaces in sorted(objs.items()):
                    spath = str(path)
                    if not spath.startswith(dev_path + "/"):
                        continue
                    if "org.bluez.GattService1" in ifaces:
                        s = ifaces["org.bluez.GattService1"]
                        u = str(s.get("UUID", "")).lower()
                        svc_map[spath] = {
                            "uuid": u,
                            "description": describe_uuid(u),
                            "characteristics": [],
                        }

                for path, ifaces in sorted(objs.items()):
                    spath = str(path)
                    if not spath.startswith(dev_path + "/") or "org.bluez.GattCharacteristic1" not in ifaces:
                        continue
                    ch = ifaces["org.bluez.GattCharacteristic1"]
                    svc_path = str(ch.get("Service", ""))
                    if svc_path not in svc_map:
                        continue
                    u = str(ch.get("UUID", "")).lower()
                    props = [str(f) for f in ch.get("Flags", [])]
                    val_hex = None
                    val_ascii = None
                    read_err = None
                    if "read" in props:
                        try:
                            ch_iface = dbus.Interface(
                                bus.get_object("org.bluez", spath),
                                "org.bluez.GattCharacteristic1",
                            )
                            raw = bytes(bytearray(ch_iface.ReadValue({}, timeout=5.0)))
                            val_hex = bytes_to_hex(raw)
                            val_ascii = bytes_to_ascii(raw)
                        except Exception as exc:
                            read_err = str(exc)
                    svc_map[svc_path]["characteristics"].append({
                        "uuid": u,
                        "description": describe_uuid(u),
                        "properties": props,
                        "value_hex": val_hex,
                        "value_ascii": val_ascii,
                        "read_error": read_err,
                    })

                return {
                    "address": address,
                    "connected": True,
                    "services": list(svc_map.values()),
                }
            finally:
                if not was_connected:
                    try:
                        dev_iface.Disconnect()
                    except Exception:
                        pass
        finally:
            bus.close()


def create_backend(preferred: str = "auto") -> BaseBleBackend:
    """Instantiate the best available BLE backend for the current OS."""
    if preferred in ("auto", "bleak"):
        try:
            return BleakBackend()
        except ImportError:
            if preferred == "bleak":
                raise RuntimeError(
                    "Python package 'bleak' is not installed. Run: pip install bleak"
                )
    if platform.system() == "Linux" and preferred in ("auto", "bluez"):
        try:
            return BluezDbusBackend()
        except ImportError as exc:
            raise RuntimeError(
                "Neither 'bleak' nor 'python3-dbus' is available on Linux. "
                "Install bleak (`pip install bleak`) or python3-dbus."
            ) from exc
    raise RuntimeError(
        "BLE backend unavailable on this OS. Install bleak (`pip install bleak`) "
        "or run run_windows.bat / run_linux.sh."
    )

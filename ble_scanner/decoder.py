"""Pure BLE advertisement payload decoders (including DoAn2026 sensor packet)."""

from __future__ import annotations

import struct
from typing import Any

DOAN2026_SERVICE_UUID = "9716d472-766d-4dae-95e1-b6ac1d272026"
DOAN2026_COMPANY_ID = 0x02FF
DOAN2026_NAME_TOKENS = ("DA2026", "AIM_RADIANT")

SENSOR_STATUS_NAMES = {
    1: "OK",
    2: "Timeout",
    3: "Checksum error",
    4: "Bus error",
    5: "Pending",
    6: "Disabled / Not wired",
    7: "No card",
}

# Common Bluetooth SIG Assigned Company Identifiers (16-bit LE)
COMPANY_IDS = {
    0x0006: "Microsoft",
    0x000A: "Qualcomm",
    0x000D: "Texas Instruments",
    0x000F: "Broadcom",
    0x004C: "Apple",
    0x0059: "Nordic Semiconductor",
    0x0075: "Samsung Electronics",
    0x0087: "Garmin",
    0x009E: "Bose",
    0x00D2: "Dialog Semiconductor",
    0x00E0: "Google",
    0x010F: "HiSilicon",
    0x012D: "Sony",
    0x0131: "Cypress / Infineon",
    0x0157: "Anhui Huami (Amazfit)",
    0x0171: "Amazon",
    0x01A8: "Tuya",
    0x022B: "Tesla",
    0x02E5: "Espressif",
    0x02FF: "Silicon Labs",
    0x038F: "Xiaomi",
    0x0590: "Pursuit / Anker",
    0x060F: "Signify (Philips Hue)",
    0x0822: "Shenzhen Goodix",
}

# Common 16-bit GATT / AD Service UUID names
KNOWN_UUIDS_16 = {
    "1800": "Generic Access",
    "1801": "Generic Attribute",
    "180a": "Device Information",
    "180d": "Heart Rate",
    "180f": "Battery Service",
    "1812": "Human Interface Device (HID)",
    "181a": "Environmental Sensing",
    "181c": "User Data",
    "fe9f": "Google Fast Pair",
    "feaa": "Eddystone",
    "febe": "Bose",
    "fd6f": "Exposure Notification",
    "fcf1": "Google Nearby",
}


def bytes_to_hex(data: bytes) -> str:
    return " ".join(f"{b:02X}" for b in data)


def bytes_to_ascii(data: bytes) -> str:
    return "".join(chr(b) if 32 <= b <= 126 else "." for b in data)


def company_name(company_id: int) -> str:
    return COMPANY_IDS.get(company_id, f"Company 0x{company_id:04X}")


def describe_uuid(uuid_str: str) -> str:
    u = uuid_str.lower().strip()
    if u == DOAN2026_SERVICE_UUID:
        return "DoAn2026 Sensor Service"
    if len(u) == 4:
        return KNOWN_UUIDS_16.get(u, "")
    if len(u) == 36 and u.startswith("0000") and u.endswith("-0000-1000-8000-00805f9b34fb"):
        short = u[4:8]
        return KNOWN_UUIDS_16.get(short, "")
    return ""


def is_doan2026_name(name: str | None) -> bool:
    upper = (name or "").upper()
    return any(tok in upper for tok in DOAN2026_NAME_TOKENS)


def _bcd_byte(b: int) -> int | None:
    hi, lo = (b >> 4) & 0x0F, b & 0x0F
    if hi > 9 or lo > 9:
        return None
    return hi * 10 + lo


def decode_doan2026_mfg_payload(payload: bytes) -> dict[str, Any] | None:
    """Decode current firmware/app.c Scan Response Manufacturer Data (Company ID 0x02FF).

    Layout (8 bytes for 4B UID, or 11 bytes for 7B UID):
      [0..1] Temp BCD (int, frac) -> e.g. 0x32 0x31 = 32.31 C
      [2..3] RH   BCD (int, frac) -> e.g. 0x31 0x06 = 31.06 %
      [4..]  Latched RFID UID (4 or 7 raw bytes; all zeros if no card scanned yet)
    """
    if not isinstance(payload, (bytes, bytearray)) or len(payload) not in (8, 11):
        return None
    t_int = _bcd_byte(payload[0])
    t_frac = _bcd_byte(payload[1])
    rh_int = _bcd_byte(payload[2])
    rh_frac = _bcd_byte(payload[3])
    if None in (t_int, t_frac, rh_int, rh_frac):
        return None

    temp_c = round(t_int + t_frac / 100.0, 2)
    rh_pct = round(rh_int + rh_frac / 100.0, 2)
    sht_ok = not (t_int == 0 and t_frac == 0 and rh_int == 0 and rh_frac == 0)

    uid_bytes = bytes(payload[4:])
    has_uid = any(b != 0 for b in uid_bytes)
    uid_text = ":".join(f"{b:02X}" for b in uid_bytes) if has_uid else "--"

    return {
        "format": "mfg_02ff_bcd",
        "version": 2,
        "filter": False,
        "sht_status": 1 if sht_ok else 5,
        "sht_status_text": "OK" if sht_ok else "Pending / Zero",
        "sht_temp_c": temp_c if sht_ok else None,
        "sht_rh_pct": rh_pct if sht_ok else None,
        "rfid_status": 1 if has_uid else 7,
        "rfid_status_text": "OK (Latched)" if has_uid else "No card",
        "rfid_uid_len": len(uid_bytes) if has_uid else 0,
        "rfid_uid_prefix": uid_text,
        "raw_hex": bytes_to_hex(bytes(payload)),
    }


def extract_doan2026_from_mfg(mfg: dict[int, bytes]) -> dict[str, Any] | None:
    raw = mfg.get(DOAN2026_COMPANY_ID)
    if raw is None:
        return None
    return decode_doan2026_mfg_payload(bytes(raw))


def decode_doan2026_payload(payload: bytes) -> dict[str, Any] | None:
    """Decode the 10-byte DoAn2026 BLE Service Data payload (firmware/app.c:53-70).

    Layout (10 bytes):
      [0]    (version & 0x0F) | ((filter & 0x0F) << 4)
      [1]    (sht_status & 0x0F) | ((rfid_status & 0x0F) << 4)
      [2..3] int16 LE  sht_temp (Celsius x100)
      [4..5] uint16 LE sht_rh   (% RH x100)
      [6]    uint8     rfid_uid_len
      [7..9] uint8[3]  rfid_uid[0..2]
    """
    if not isinstance(payload, (bytes, bytearray)) or len(payload) < 10:
        return None

    b0, b1 = payload[0], payload[1]
    version = b0 & 0x0F
    filt = (b0 >> 4) & 0x0F
    sht_status = b1 & 0x0F
    rfid_status = (b1 >> 4) & 0x0F
    sht_temp_raw, sht_rh_raw = struct.unpack_from("<hH", payload, 2)
    uid_len = payload[6]
    uid_prefix_len = min(uid_len, 3)
    uid_prefix = ":".join(f"{b:02X}" for b in payload[7 : 7 + uid_prefix_len]) if uid_prefix_len else "--"
    if uid_len > 3 and uid_prefix_len == 3:
        uid_prefix += ":..."

    return {
        "format": "svc_10b",
        "version": version,
        "filter": bool(filt),
        "sht_status": sht_status,
        "sht_status_text": SENSOR_STATUS_NAMES.get(sht_status, f"Code {sht_status}"),
        "sht_temp_c": round(sht_temp_raw / 100.0, 2) if sht_status == 1 else None,
        "sht_rh_pct": round(sht_rh_raw / 100.0, 2) if sht_status == 1 else None,
        "rfid_status": rfid_status,
        "rfid_status_text": SENSOR_STATUS_NAMES.get(rfid_status, f"Code {rfid_status}"),
        "rfid_uid_len": uid_len,
        "rfid_uid_prefix": uid_prefix,
        "raw_hex": bytes_to_hex(bytes(payload)),
    }


def format_manufacturer_data(mfg: dict[int, bytes]) -> list[dict[str, Any]]:
    out = []
    for cid, raw in sorted(mfg.items()):
        raw_b = bytes(raw)
        out.append({
            "company_id": f"0x{cid:04X}",
            "company_id_int": int(cid),
            "company_name": company_name(int(cid)),
            "length": len(raw_b),
            "hex": bytes_to_hex(raw_b),
            "ascii": bytes_to_ascii(raw_b),
        })
    return out


def format_service_data(svc: dict[str, bytes]) -> tuple[list[dict[str, Any]], dict[str, Any] | None]:
    out = []
    doan = None
    for uuid_str, raw in sorted(svc.items(), key=lambda kv: kv[0].lower()):
        u_low = uuid_str.lower()
        raw_b = bytes(raw)
        if u_low == DOAN2026_SERVICE_UUID:
            doan = decode_doan2026_payload(raw_b)
        out.append({
            "uuid": u_low,
            "label": describe_uuid(u_low),
            "length": len(raw_b),
            "hex": bytes_to_hex(raw_b),
            "ascii": bytes_to_ascii(raw_b),
        })
    return out, doan

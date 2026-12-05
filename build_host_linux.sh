#!/usr/bin/env bash
set -euo pipefail

CONFIG="${1:-Release}"
case "$CONFIG" in
    Release) OPT="-O2" ;;
    Debug)   OPT="-g -O0" ;;
    *)
        echo "Usage: $0 [Release|Debug]" >&2
        exit 1
        ;;
esac

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
OUT_DIR="$ROOT/build/Linux/$CONFIG"
OUT_BIN="$OUT_DIR/DoAn2026"

mkdir -p "$OUT_DIR"

echo "Building Linux host ($CONFIG) -> $OUT_BIN"
gcc -std=c11 -Wall -Wextra -Werror $OPT \
    -I"$ROOT/common" -I"$ROOT/host" \
    "$ROOT/host/main_linux.c" \
    "$ROOT/host/serial_linux.c" \
    "$ROOT/host/db_worker_linux.c" \
    "$ROOT/common/protocol.c" \
    "$ROOT/common/sensor_math.c" \
    -pthread -ldl -o "$OUT_BIN"

echo "Built: $OUT_BIN"

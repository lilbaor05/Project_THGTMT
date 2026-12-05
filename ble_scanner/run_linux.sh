#!/usr/bin/env bash
set -euo pipefail
DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

if [[ -x "$DIR/.venv/bin/python3" ]]; then
    exec "$DIR/.venv/bin/python3" "$DIR/ble_scanner.py" "$@"
fi
exec python3 "$DIR/ble_scanner.py" "$@"

#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
python3 -m venv "$ROOT/controller/.venv"
"$ROOT/controller/.venv/bin/pip" install -r "$ROOT/controller/requirements.txt"
echo "Python environment ready. Edit controller/devices.json before starting."

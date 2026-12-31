#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
: "${CONTIKI_NG:=$HOME/contiki-ng}"
if [[ ! -f "$CONTIKI_NG/Makefile.include" ]]; then
  echo "Contiki-NG checkout not found at $CONTIKI_NG (set CONTIKI_NG to its path)." >&2
  exit 1
fi
for role in temperature lamp door fan pir; do
  echo "== Building $role =="
  make -C "$ROOT/motes/$role" TARGET=cooja clean
  make -C "$ROOT/motes/$role" TARGET=cooja
 done

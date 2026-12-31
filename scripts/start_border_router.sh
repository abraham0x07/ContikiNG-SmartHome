#!/usr/bin/env bash
set -euo pipefail
: "${CONTIKI_NG:=$HOME/contiki-ng}"
cd "$CONTIKI_NG"
# In Cooja, start the Border Router mote and its Serial Socket (SERVER) plugin first.
if [[ -x ./tools/serial-io/tunslip6 ]]; then TUNSLIP=./tools/serial-io/tunslip6; elif [[ -x ./tools/tunslip6 ]]; then TUNSLIP=./tools/tunslip6; else echo "Cannot find tunslip6 under $CONTIKI_NG/tools" >&2; exit 1; fi
exec sudo "$TUNSLIP" -a 127.0.0.1 -p 60001 fd00::1/64

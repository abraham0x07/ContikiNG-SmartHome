#!/bin/bash

CONTIKI_DIR="$HOME/contiki-ng"
COOJA_DIR="$CONTIKI_DIR/tools/cooja"
CSC_FILE="$CONTIKI_DIR/examples/smart-home/cooja/smart-home.csc"

if [ ! -f "$CSC_FILE" ]; then
    echo "Error: CSC file not found: $CSC_FILE"
    exit 1
fi

cd "$COOJA_DIR" || exit 1

./gradlew run --args="$CSC_FILE"
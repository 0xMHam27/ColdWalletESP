#!/usr/bin/env bash

set -e

# Resolve repository root (where this script's grandparent lives)
SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
REPO_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"

PROJECT="$REPO_ROOT/ESP32-S3-Touch-LCD-4.3/examples/ESP-IDF/08_lvgl_Porting"

# ESP-IDF: use IDF_PATH if set, otherwise fall back to ~/esp/esp-idf
if [ -z "$IDF_PATH" ]; then
    IDF_PATH="$HOME/esp/esp-idf"
fi

IDF="$IDF_PATH/export.sh"

# Serial port: use CWF_PORT if set, otherwise default
PORT="${CWF_PORT:-/dev/ttyACM0}"

echo "Repository root: $REPO_ROOT"
echo "ESP-IDF path:    $IDF_PATH"
echo "Serial port:     $PORT"
echo ""

echo "Loading ESP-IDF..."
source "$IDF"

echo "Entering project..."
cd "$PROJECT"

echo "Building..."
idf.py build

echo "Flashing..."
idf.py -p "$PORT" flash

echo "Opening monitor..."
idf.py -p "$PORT" monitor --no-reset

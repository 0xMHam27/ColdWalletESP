#!/bin/bash
set -e

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
cd "$SCRIPT_DIR"

BUILD_DIR="build"
BINARY="bin/coldwallet_sim"

echo "=========================================="
echo "  ColdWalletESP Simulator"
echo "=========================================="
echo ""

# Detect build directory
if [ ! -d "$BUILD_DIR" ]; then
    echo "[INFO] Build directory not found. Creating..."
    mkdir -p "$BUILD_DIR"
fi

# Configure
echo "[INFO] Configuring CMake..."
cd "$BUILD_DIR"
cmake .. > /dev/null 2>&1
echo "[OK]   CMake configured."

# Build
echo "[INFO] Building ($(nproc) threads)..."
make -j"$(nproc)" 2>&1 | tail -3
echo "[OK]   Build successful."

# Check binary
cd "$SCRIPT_DIR"
if [ ! -f "$BINARY" ]; then
    echo "[ERROR] Binary not found: $BINARY"
    exit 1
fi

# Launch
echo "[INFO] Launching simulator..."
echo ""
./"$BINARY"

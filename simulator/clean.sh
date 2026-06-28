#!/bin/bash
set -e

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
cd "$SCRIPT_DIR"

echo "=========================================="
echo "  ColdWalletESP Simulator — Clean"
echo "=========================================="
echo ""

echo "[INFO] Cleaning project..."

# Remove build directory
if [ -d "build" ]; then
    rm -rf build
    echo "[OK]   Build folder removed."
else
    echo "[SKIP] Build folder not found."
fi

# Remove generated binaries
if [ -d "bin" ]; then
    rm -rf bin
    echo "[OK]   Binaries removed."
else
    echo "[SKIP] Binaries not found."
fi

# Remove CMake cache files (if any outside build/)
if [ -f "CMakeCache.txt" ]; then
    rm -f CMakeCache.txt
    echo "[OK]   CMake cache removed."
fi

if [ -d "CMakeFiles" ]; then
    rm -rf CMakeFiles
    echo "[OK]   CMake files removed."
fi

# Remove compile_commands.json if present
if [ -f "compile_commands.json" ]; then
    rm -f compile_commands.json
    echo "[OK]   compile_commands.json removed."
fi

echo ""
echo "[OK]   Project clean."

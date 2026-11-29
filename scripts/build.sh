#!/bin/bash

# RAZR Launcher Build Script
# This script builds the RAZR Launcher for PS4 using OpenOrbis toolchain

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(dirname "$SCRIPT_DIR")"
BUILD_DIR="$PROJECT_ROOT/build"

echo "========================================"
echo "RAZR Launcher Build Script"
echo "========================================"

# Check for OpenOrbis toolchain
if [ -z "$OPENORBIS_TOOLCHAIN" ]; then
    echo "ERROR: OPENORBIS_TOOLCHAIN environment variable not set"
    echo "Please set it to the path of your OpenOrbis toolchain installation"
    echo "Example: export OPENORBIS_TOOLCHAIN=/opt/openorbis"
    exit 1
fi

if [ ! -d "$OPENORBIS_TOOLCHAIN" ]; then
    echo "ERROR: OpenOrbis toolchain not found at $OPENORBIS_TOOLCHAIN"
    exit 1
fi

echo "Using OpenOrbis toolchain: $OPENORBIS_TOOLCHAIN"

# Create build directory
mkdir -p "$BUILD_DIR"
cd "$BUILD_DIR"

# Configure with CMake
echo "Configuring with CMake..."
cmake -DCMAKE_TOOLCHAIN_FILE="$OPENORBIS_TOOLCHAIN/share/cmake/toolchain.cmake" \
      -DCMAKE_BUILD_TYPE=Release \
      -DOPENORBIS_SDK="$OPENORBIS_TOOLCHAIN" \
      "$PROJECT_ROOT"

# Build
echo "Building..."
make -j$(nproc)

echo "========================================"
echo "Build completed successfully!"
echo "Output: $BUILD_DIR/razr_launcher.elf"
echo "========================================"

# If pkg tool is available, create PKG
if command -v orbis-pub-gen &> /dev/null; then
    echo "Creating PKG..."
    # PKG creation would go here
    echo "PKG creation not yet implemented"
fi
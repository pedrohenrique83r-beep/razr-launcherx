#!/bin/bash

# RAZR Launcher Host Build Script
# This script builds the RAZR Launcher for the host system (Linux) for testing

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(dirname "$SCRIPT_DIR")"
BUILD_DIR="$PROJECT_ROOT/build_host"

echo "========================================"
echo "RAZR Launcher Host Build Script"
echo "========================================"

# Create build directory
mkdir -p "$BUILD_DIR"
cd "$BUILD_DIR"

# Configure with CMake
echo "Configuring with CMake..."
cmake -DCMAKE_BUILD_TYPE=Debug \
      -DBUILD_HOST=ON \
      "$PROJECT_ROOT"

# Build
echo "Building..."
make -j$(nproc)

echo "========================================"
echo "Host build completed successfully!"
echo "Output: $BUILD_DIR/razr_launcher"
echo "========================================"
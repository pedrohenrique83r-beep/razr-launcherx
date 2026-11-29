#!/bin/bash

# RAZR Launcher PS4 Build Script
# This script builds the RAZR Launcher for PlayStation 4 using OpenOrbis PS4 Toolchain
# and packages it into an installable .PKG file.

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(dirname "$SCRIPT_DIR")"
PS4_DIR="$PROJECT_ROOT/ps4_project"
BUILD_DIR="$PS4_DIR/build"
OUTPUT_DIR="$PS4_DIR/output"

echo "========================================"
echo "RAZR Launcher PS4 Build Script"
echo "========================================"

# Check if OpenOrbis PS4 Toolchain is available
if [ -z "$OO_PS4_TOOLCHAIN" ]; then
    echo "ERROR: OO_PS4_TOOLCHAIN environment variable is not set."
    echo "Please install OpenOrbis PS4 Toolchain and set OO_PS4_TOOLCHAIN to the installation directory."
    echo "See: https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain"
    exit 1
fi

# Check for clang and lld
if ! command -v clang &> /dev/null; then
    echo "ERROR: clang is not installed. Please install clang."
    exit 1
fi

if ! command -v lld &> /dev/null; then
    echo "ERROR: lld is not installed. Please install lld."
    exit 1
fi

# Create build and output directories
mkdir -p "$BUILD_DIR"
mkdir -p "$OUTPUT_DIR"

# Source files for PS4 build
PS4_SRC_DIR="$PROJECT_ROOT/src"

# Compiler flags for PS4 (Orbis ELF)
CFLAGS="-target x86_64-scei-ps4 \
    -mcmodel=large \
    -mno-red-zone \
    -ffreestanding \
    -nostdinc \
    -I\"$OO_PS4_TOOLCHAIN/include\" \
    -I\"$PS4_SRC_DIR\" \
    -DPS4=1 \
    -D__PS4__ \
    -O2 \
    -Wall \
    -Wextra"

# Linker flags for PS4
LDFLAGS="-target x86_64-scei-ps4 \
    -nostdlib \
    -static \
    -L\"$OO_PS4_TOOLCHAIN/lib\" \
    -lmusl \
    -lc \
    -lkernel \
    -lsceLibcInternal \
    -lsceSysmodule \
    -lsceLibcKernel \
    -fuse-ld=lld"

echo "Building PS4 object files..."

# Compile main.c
clang $CFLAGS -c "$PS4_SRC_DIR/main.c" -o "$BUILD_DIR/main.o"

# Compile core modules
clang $CFLAGS -c "$PS4_SRC_DIR/core/application.c" -o "$BUILD_DIR/application.o"
clang $CFLAGS -c "$PS4_SRC_DIR/core/logger.c" -o "$BUILD_DIR/logger.o"
clang $CFLAGS -c "$PS4_SRC_DIR/core/memory.c" -o "$BUILD_DIR/memory.o"
clang $CFLAGS -c "$PS4_SRC_DIR/core/time.c" -o "$BUILD_DIR/time.o"
clang $CFLAGS -c "$PS4_SRC_DIR/core/razr_time.c" -o "$BUILD_DIR/razr_time.o"

# Compile compatibility modules
clang $CFLAGS -c "$PS4_SRC_DIR/compatibility/firmware.c" -o "$BUILD_DIR/firmware.o"

# Compile UI modules
clang $CFLAGS -c "$PS4_SRC_DIR/ui/window.c" -o "$BUILD_DIR/window.o"
clang $CFLAGS -c "$PS4_SRC_DIR/ui/renderer.c" -o "$BUILD_DIR/renderer.o"

# Compile input modules
clang $CFLAGS -c "$PS4_SRC_DIR/input/input_manager.c" -o "$BUILD_DIR/input_manager.o"

# Compile storage modules
clang $CFLAGS -c "$PS4_SRC_DIR/storage/storage_manager.c" -o "$BUILD_DIR/storage_manager.o"

# Compile library modules
clang $CFLAGS -c "$PS4_SRC_DIR/library/library_manager.c" -o "$BUILD_DIR/library_manager.o"

# Compile identification modules
clang $CFLAGS -c "$PS4_SRC_DIR/identification/identification_manager.c" -o "$BUILD_DIR/identification_manager.o"

# Compile manual_manager modules
clang $CFLAGS -c "$PS4_SRC_DIR/manual_manager/manual_manager.c" -o "$BUILD_DIR/manual_manager.o"

# Compile launch_manager modules
clang $CFLAGS -c "$PS4_SRC_DIR/launcher/launch_manager.c" -o "$BUILD_DIR/launch_manager.o"

# Compile theme_manager modules
clang $CFLAGS -c "$PS4_SRC_DIR/themes/theme_manager.c" -o "$BUILD_DIR/theme_manager.o"

# Compile settings_manager modules
clang $CFLAGS -c "$PS4_SRC_DIR/settings/settings_manager.c" -o "$BUILD_DIR/settings_manager.o"

# Compile search_manager modules
clang $CFLAGS -c "$PS4_SRC_DIR/search/search_manager.c" -o "$BUILD_DIR/search_manager.o"

# Compile utils modules
clang $CFLAGS -c "$PS4_SRC_DIR/utils/utils.c" -o "$BUILD_DIR/utils.o"

echo "Linking PS4 ELF..."

# Link all object files into ELF
clang $LDFLAGS \
    "$BUILD_DIR/main.o" \
    "$BUILD_DIR/application.o" \
    "$BUILD_DIR/logger.o" \
    "$BUILD_DIR/memory.o" \
    "$BUILD_DIR/time.o" \
    "$BUILD_DIR/razr_time.o" \
    "$BUILD_DIR/firmware.o" \
    "$BUILD_DIR/window.o" \
    "$BUILD_DIR/renderer.o" \
    "$BUILD_DIR/input_manager.o" \
    "$BUILD_DIR/storage_manager.o" \
    "$BUILD_DIR/library_manager.o" \
    "$BUILD_DIR/identification_manager.o" \
    "$BUILD_DIR/manual_manager.o" \
    "$BUILD_DIR/launch_manager.o" \
    "$BUILD_DIR/theme_manager.o" \
    "$BUILD_DIR/settings_manager.o" \
    "$BUILD_DIR/search_manager.o" \
    "$BUILD_DIR/utils.o" \
    -o "$BUILD_DIR/razr_launcher.elf"

echo "ELF generated: $BUILD_DIR/razr_launcher.elf"

# Generate eboot.bin using create-fself if available
if command -v create-fself &> /dev/null; then
    echo "Generating eboot.bin with create-fself..."
    create-fself "$BUILD_DIR/razr_launcher.elf" "$PS4_DIR/eboot/eboot.bin"
else
    echo "WARNING: create-fself not found in PATH."
    echo "Please install OpenOrbis tools or run create-fself manually:"
    echo "  create-fself $BUILD_DIR/razr_launcher.elf $PS4_DIR/eboot/eboot.bin"
fi

# Generate GP4 project file for LibOrbisPkg
echo "Generating GP4 project file..."
cat > "$PS4_DIR/build/razr_launcher.gp4" << GP4EOF
TitleID=RAZR00001
ContentID=EP0000-RAZR00001_00-RAZRLAUNCHER00001
Title=RAZR Launcher
Version=1.00
AppVer=01.00
PackageType=APPLICATION
ContentType=GAMEDATA
Bootable=true
Category=HOMEBREW
ParamSFO=$PS4_DIR/sce_sys/param.sfo
EbootBin=$PS4_DIR/eboot/eboot.bin
BootBin=$PS4_DIR/boot/boot.bin
SystemDir=$PS4_DIR/sce_sys
ContentDir=$PS4_DIR
GP4EOF

echo "GP4 project generated: $PS4_DIR/build/razr_launcher.gp4"

echo "========================================"
echo "PS4 Build completed!"
echo "ELF: $BUILD_DIR/razr_launcher.elf"
echo "Eboot: $PS4_DIR/eboot/eboot.bin"
echo "GP4: $PS4_DIR/build/razr_launcher.gp4"
echo ""
echo "To create the PKG, use LibOrbisPkg PkgTool:"
echo "  PkgTool pkg_build $PS4_DIR/build/razr_launcher.gp4 $OUTPUT_DIR/razr_launcher.pkg"
echo "========================================"
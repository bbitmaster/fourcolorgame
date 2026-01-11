#!/bin/bash
# Cross-compile Four Color Game for ROCKNIX (RG353PS)

set -e

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
cd "$SCRIPT_DIR"

# ROCKNIX toolchain paths
TOOLCHAIN="/home/ben/claude_code_dir/rocknix_stuff/distribution/build.ROCKNIX-RK3566.aarch64/toolchain"
SYSROOT="$TOOLCHAIN/aarch64-rocknix-linux-gnu/sysroot"

# Check toolchain exists
if [ ! -d "$TOOLCHAIN" ]; then
    echo "ERROR: Toolchain not found at $TOOLCHAIN"
    echo "Make sure you have built ROCKNIX first (make docker-RK3566)"
    exit 1
fi

# Compiler
CC="$TOOLCHAIN/bin/aarch64-rocknix-linux-gnu-gcc"

# Set up pkg-config for cross-compilation
export PKG_CONFIG_DIR=
export PKG_CONFIG_LIBDIR="$SYSROOT/usr/lib/pkgconfig"
export PKG_CONFIG_SYSROOT_DIR="$SYSROOT"

# Get SDL2 flags
PKG_CFLAGS=$(pkg-config --cflags sdl2)
PKG_LIBS=$(pkg-config --libs sdl2)

echo "Building fourcolorgame..."
echo "  CC: $CC"
echo "  SYSROOT: $SYSROOT"
echo "  SDL2 CFLAGS: $PKG_CFLAGS"
echo "  SDL2 LIBS: $PKG_LIBS"

# Compile
$CC --sysroot="$SYSROOT" \
    -O2 -Wall \
    $PKG_CFLAGS \
    fourcolorgame.c \
    -o fourcolorgame \
    $PKG_LIBS -lm

# Verify output
file fourcolorgame

echo ""
echo "Build complete: fourcolorgame"
echo ""
echo "To deploy to device:"
echo "  ssh root@192.168.50.101 'mkdir -p /storage/fourcolorgame'"
echo "  scp fourcolorgame root@192.168.50.101:/storage/fourcolorgame/"
echo ""
echo "To run on device:"
echo "  XDG_RUNTIME_DIR=/run/0-runtime-dir WAYLAND_DISPLAY=wayland-1 SDL_VIDEODRIVER=wayland /storage/fourcolorgame/fourcolorgame"

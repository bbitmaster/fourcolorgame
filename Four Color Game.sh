#!/bin/bash
# Port script for Four Color Game
# Place this in /storage/roms/ports/ on the device

export XDG_RUNTIME_DIR=/run/0-runtime-dir
export WAYLAND_DISPLAY=wayland-1
export SDL_VIDEODRIVER=wayland

exec /storage/fourcolorgame/fourcolorgame

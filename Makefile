# Four Color Game - Makefile
# Builds for desktop (native) or ROCKNIX (cross-compile)

TARGET = fourcolorgame
SRC = fourcolorgame.c

# Desktop build (default)
CC = gcc
CFLAGS = -O2 -Wall
PKG_CFLAGS = $(shell pkg-config --cflags sdl2)
PKG_LIBS = $(shell pkg-config --libs sdl2)
LDFLAGS = -lm

# ROCKNIX cross-compile settings
ROCKNIX_TOOLCHAIN = /home/ben/claude_code_dir/rocknix_stuff/distribution/build.ROCKNIX-RK3566.aarch64/toolchain
ROCKNIX_SYSROOT = $(ROCKNIX_TOOLCHAIN)/aarch64-rocknix-linux-gnu/sysroot
ROCKNIX_CC = $(ROCKNIX_TOOLCHAIN)/bin/aarch64-rocknix-linux-gnu-gcc

# Device deployment settings
DEVICE_IP = 192.168.50.101
DEVICE_PATH = /storage/fourcolorgame
DEVICE_PORT_PATH = /storage/roms/ports

.PHONY: all clean desktop rocknix deploy run help

all: desktop

help:
	@echo "Four Color Game - Build Targets"
	@echo ""
	@echo "  make              - Build for desktop (native)"
	@echo "  make desktop      - Build for desktop (native)"
	@echo "  make rocknix      - Cross-compile for ROCKNIX/RG353PS"
	@echo "  make deploy       - Build and deploy to device"
	@echo "  make run          - Run on device via SSH"
	@echo "  make clean        - Remove built files"
	@echo ""
	@echo "Desktop build requires: libsdl2-dev"
	@echo "ROCKNIX build requires: ROCKNIX toolchain at $(ROCKNIX_TOOLCHAIN)"

desktop: $(SRC)
	$(CC) $(CFLAGS) $(PKG_CFLAGS) $(SRC) -o $(TARGET) $(PKG_LIBS) $(LDFLAGS)
	@echo "Built: $(TARGET) (desktop)"

rocknix: $(SRC)
	@if [ ! -d "$(ROCKNIX_TOOLCHAIN)" ]; then \
		echo "ERROR: ROCKNIX toolchain not found at $(ROCKNIX_TOOLCHAIN)"; \
		echo "Build ROCKNIX first with: make docker-RK3566"; \
		exit 1; \
	fi
	PKG_CONFIG_DIR= \
	PKG_CONFIG_LIBDIR="$(ROCKNIX_SYSROOT)/usr/lib/pkgconfig" \
	PKG_CONFIG_SYSROOT_DIR="$(ROCKNIX_SYSROOT)" \
	$(ROCKNIX_CC) --sysroot="$(ROCKNIX_SYSROOT)" \
		$(CFLAGS) \
		$$(pkg-config --cflags sdl2) \
		$(SRC) -o $(TARGET) \
		$$(pkg-config --libs sdl2) $(LDFLAGS)
	@echo "Built: $(TARGET) (ROCKNIX/aarch64)"
	@file $(TARGET)

deploy: rocknix
	ssh root@$(DEVICE_IP) 'pkill -f $(TARGET) 2>/dev/null; sleep 0.5; mkdir -p $(DEVICE_PATH)'
	scp $(TARGET) root@$(DEVICE_IP):$(DEVICE_PATH)/
	scp "Four Color Game.sh" root@$(DEVICE_IP):"$(DEVICE_PORT_PATH)/Four Color Game.sh"
	ssh root@$(DEVICE_IP) 'chmod +x "$(DEVICE_PORT_PATH)/Four Color Game.sh"'
	@echo "Deployed to $(DEVICE_IP):$(DEVICE_PATH)"

run:
	ssh root@$(DEVICE_IP) 'XDG_RUNTIME_DIR=/run/0-runtime-dir WAYLAND_DISPLAY=wayland-1 SDL_VIDEODRIVER=wayland $(DEVICE_PATH)/$(TARGET)'

clean:
	rm -f $(TARGET)

# Four Color Game

A puzzle game where you try to color an NxN grid with 4 colors such that no axis-aligned rectangle has all four corners the same color.

![Gameplay concept](https://img.shields.io/badge/puzzle-combinatorics-blue)
![Platform](https://img.shields.io/badge/platform-Linux%20|%20ROCKNIX-green)

## The Problem

Given an NxN grid, color each cell with one of 4 colors (red, blue, green, yellow). The challenge: avoid creating any "monochromatic rectangle" - a set of 4 cells forming the corners of an axis-aligned rectangle where all 4 cells share the same color.

This is based on a classic combinatorics problem related to Ramsey theory. For any number of colors c, there exists a grid size where avoiding monochromatic rectangles becomes impossible. With 4 colors, small grids are solvable but larger grids (around 17x17) become extremely difficult or impossible.

## Two Versions

### Browser Version (`fourcolorgame.html`)

A single-file HTML5/JavaScript implementation that runs in any modern browser. Just open the file - no server required.

- Click cells to cycle colors
- Works on desktop and mobile
- Visual overlay shows all conflicts

### Native SDL2 Version (`fourcolorgame.c`)

A C implementation using SDL2, designed for Linux desktop and ROCKNIX handheld gaming devices (RG353PS, RG353M, etc.).

- Gamepad and keyboard support
- Optimized for 640x480 displays
- Runs fullscreen on handhelds

## Controls (Native Version)

### Gamepad
| Input | Action |
|-------|--------|
| D-pad / Left Stick | Move cursor |
| A | Cycle color forward |
| B | Cycle color backward |
| X | Clear grid (all red) |
| Y | Randomize grid |
| L / R | Change grid size (5-17) |
| Start | Exit game |

### Keyboard
| Key | Action |
|-----|--------|
| Arrow keys | Move cursor |
| Space / Enter | Cycle color forward |
| Backspace | Cycle color backward |
| C | Clear grid |
| R | Randomize grid |
| [ / ] | Change grid size |
| 1-4 | Set specific color |
| Escape / Q | Exit |

## Display

- **Top-left**: Status indicator
  - Green square = Valid coloring (no conflicts)
  - Red square + number = Number of monochromatic rectangles found
- **Top-right**: Current grid size (e.g., "12x12")
- **Grid**: White rectangle overlays show detected conflicts

## Building

### Browser Version

No build required. Open `fourcolorgame.html` in any browser.

### Desktop (Linux)

Requires SDL2 development libraries:

```bash
# Debian/Ubuntu
sudo apt install libsdl2-dev

# Arch
sudo pacman -S sdl2

# Fedora
sudo dnf install SDL2-devel

# Build and run
make
./fourcolorgame
```

### ROCKNIX (RG353PS and similar handhelds)

Requires the ROCKNIX toolchain. First build ROCKNIX to get the toolchain:

```bash
# In the ROCKNIX distribution directory
make docker-RK3566
```

Then cross-compile:

```bash
# Cross-compile for device
make rocknix

# Or deploy directly (requires SSH access to device)
make deploy
```

## Installation on ROCKNIX

1. Cross-compile: `make rocknix`
2. Copy files to device:
   ```bash
   scp fourcolorgame root@<device-ip>:/storage/fourcolorgame/
   scp "Four Color Game.sh" root@<device-ip>:"/storage/roms/ports/"
   ```
3. Make launcher executable:
   ```bash
   ssh root@<device-ip> 'chmod +x "/storage/roms/ports/Four Color Game.sh"'
   ```
4. (Optional) Add to Custom Applications collection:
   ```bash
   ssh root@<device-ip> 'echo "/storage/roms/ports/Four Color Game.sh" >> \
     "/storage/.config/emulationstation/collections/custom-Custom Applications.cfg"'
   ```
5. Restart EmulationStation

## Files

| File | Description |
|------|-------------|
| `fourcolorgame.c` | Native SDL2 source code |
| `fourcolorgame.html` | Browser version (standalone) |
| `Makefile` | Build system for desktop and ROCKNIX |
| `build.sh` | Standalone cross-compile script |
| `Four Color Game.sh` | EmulationStation port launcher |

## Technical Details

- **Graphics**: SDL2 (native) / HTML5 Canvas (browser)
- **Resolution**: 640x480 native, responsive in browser
- **Conflict detection**: O(n² × k²) where k is average colors per row per color
- **Font rendering**: Custom 3x5 pixel font (no external dependencies)

## License

MIT License - See source files for details.

## Related

- [Ramsey Theory](https://en.wikipedia.org/wiki/Ramsey_theory)
- [ROCKNIX](https://github.com/ROCKNIX/distribution) - Linux distribution for handheld gaming devices

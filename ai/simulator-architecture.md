# Simulator Architecture

## Overview

Desktop LVGL Simulator untuk ColdWalletESP.
Berjalan di Linux (CachyOS), menggunakan SDL2 sebagai backend.
Fondasi untuk seluruh Phase 1 development.

## Specifications

- LVGL v9.2 (git submodule)
- SDL2 backend
- Resolution: 800x480
- Color depth: 32-bit (desktop)
- Language: C++17
- Build system: CMake >= 3.12

## Folder Structure

```
simulator/
├── external/
│   └── lvgl/                   # LVGL v9 (git submodule)
├── app/
│   ├── ui/
│   │   ├── screens/            # One file per screen
│   │   ├── components/         # Reusable widgets
│   │   ├── theme/              # Theme & styles
│   │   └── assets/             # Fonts, icons
│   ├── navigation/             # Screen navigation stack
│   ├── services/               # Future: business logic
│   └── models/                 # Future: data models
├── hal/
│   ├── hal.h                   # HAL interface
│   └── hal_sdl.cpp             # SDL2 implementation
├── main.cpp                    # Entry point
├── lv_conf.h                   # LVGL configuration
└── CMakeLists.txt              # Build configuration
```

## Architecture Layers

### HAL Layer (hal/)
- Inisialisasi SDL2 window 800x480
- Registrasi display driver ke LVGL
- Registrasi input devices (mouse, keyboard)
- Hanya ini yang tahu tentang SDL2

### UI Layer (app/ui/)
- Screen definitions (satu file per screen)
- Reusable components
- Theme & style definitions
- TIDAK ADA crypto logic
- TIDAK ADA storage logic
- TIDAK ADA hardware-specific code

### Navigation Layer (app/navigation/)
- Manual screen stack (push/pop)
- Screen transitions (slide left/right, fade)
- Stack size: 8 max

### Services Layer (app/services/)
- Future: wallet service
- Future: crypto service
- Future: storage service
- Kosong untuk Phase 1

### Models Layer (app/models/)
- Future: wallet model
- Future: transaction model
- Kosong untuk Phase 1

## Navigation Strategy

Manual Screen Stack (bukan Fragment Manager):
- nav_push(screen, transition) — push current, load new
- nav_pop(transition) — pop current, load prev
- nav_reset(screen) — clear stack, load screen

Transitions:
- Forward: LV_SCR_LOAD_ANIM_MOVE_LEFT (300ms)
- Back: LV_SCR_LOAD_ANIM_MOVE_RIGHT (300ms)
- Reset: LV_SCR_LOAD_ANIM_FADE_IN (200ms)

## Theme Strategy

Custom theme chain ke lv_theme_default:
- Dark mode
- Primary: #1A73E8 (blue)
- Secondary: #34A853 (green)
- Error: #EA4335 (red)
- Background: #121212
- Surface: #1E1E1E
- Font: Montserrat (built-in)

## Build Dependencies

Required:
- SDL2 (libsdl2)
- CMake >= 3.12
- GCC/G++ (C++17)
- pthread, libm

Install (CachyOS):
```
sudo pacman -S sdl2 cmake base-devel
```

## Build Commands

```
cd simulator/
mkdir build && cd build
cmake ..
make -j$(nproc)
./coldwallet_sim
```

## ESP32 Integration Path

Di Phase 6:
- Hal_sdl.cpp → hal_esp32.cpp (LVGL ESP32 driver)
- lv_conf.h → sdkconfig (ESP-IDF config)
- app/ui/ → shared code (copy ke firmware)
- app/navigation/ → shared code
- CMakeLists.txt → ESP-IDF CMake

## Decisions

1. C++17 (bukan C) — lebih mudah manage complexity nanti
2. external/lvgl/ (bukan lvgl/) — clean separation third-party
3. app/ prefix — clear boundary app vs build
4. Navigation terpisah dari UI — navigation bisa dipakai non-UI
5. Services/models kosong — siap untuk Phase 2+
6. Manual stack (bukan Fragment) — lebih ringan, lebih mudah debug

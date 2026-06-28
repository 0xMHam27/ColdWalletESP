cmake_minimum_required(VERSION 3.12)
project(ColdWalletSim C CXX)

set(CMAKE_C_STANDARD 99)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Output binary to bin/
set(EXECUTABLE_OUTPUT_PATH ${PROJECT_SOURCE_DIR}/bin)

# Find SDL2
find_package(PkgConfig REQUIRED)
pkg_check_modules(SDL2 REQUIRED sdl2)

# Build LVGL as subdirectory
# lv_conf.h is in project root
set(LV_BUILD_CONF_PATH ${PROJECT_SOURCE_DIR}/lv_conf.h CACHE PATH "" FORCE)
add_subdirectory(external/lvgl)

# LVGL needs SDL2 include paths
target_include_directories(lvgl PUBLIC ${SDL2_INCLUDE_DIRS} ${PROJECT_SOURCE_DIR})

# Application sources
set(APP_SOURCES
    main.cpp
    hal/hal_sdl.cpp
    app/models/wallet_state.cpp
    app/navigation/nav.cpp
    app/ui/services/auto_lock.cpp
    app/ui/theme/theme_wallet.cpp
    app/ui/screens/scr_splash.cpp
    app/ui/screens/scr_lock.cpp
    app/ui/screens/scr_dashboard.cpp
    app/ui/screens/scr_assets.cpp
    app/ui/screens/scr_device.cpp
    app/ui/screens/scr_send.cpp
    app/ui/screens/scr_receive.cpp
    app/ui/screens/scr_settings.cpp
    app/ui/screens/scr_security.cpp
    app/ui/screens/scr_display.cpp
    app/ui/screens/scr_reset_wallet.cpp
    app/ui/screens/scr_welcome.cpp
    app/ui/screens/scr_mnemonic_loader.cpp
    app/ui/screens/scr_onboarding_pin.cpp
    app/ui/screens/scr_seed_confirm.cpp
    ../ESP32-S3-Touch-LCD-4.3/examples/ESP-IDF/08_lvgl_Porting/components/trezor_crypto/src/bip39.c
    ../ESP32-S3-Touch-LCD-4.3/examples/ESP-IDF/08_lvgl_Porting/components/trezor_crypto/src/bip39_english.c
    ../ESP32-S3-Touch-LCD-4.3/examples/ESP-IDF/08_lvgl_Porting/components/trezor_crypto/src/hmac.c
    ../ESP32-S3-Touch-LCD-4.3/examples/ESP-IDF/08_lvgl_Porting/components/trezor_crypto/src/pbkdf2.c
    ../ESP32-S3-Touch-LCD-4.3/examples/ESP-IDF/08_lvgl_Porting/components/trezor_crypto/src/sha2.c
    ../ESP32-S3-Touch-LCD-4.3/examples/ESP-IDF/08_lvgl_Porting/components/trezor_crypto/src/memzero.c
    app/ui/components/comp_boot_arc.cpp
    app/ui/components/comp_step_indicator.cpp
    app/ui/components/comp_progress_bar.cpp
    app/ui/components/comp_pin_indicator.cpp
    app/ui/components/comp_keypad.cpp
    app/ui/screens/scr_pin.cpp
)

# Application include dirs
set(APP_INCLUDES
    ${PROJECT_SOURCE_DIR}
    ${PROJECT_SOURCE_DIR}/app
    ${PROJECT_SOURCE_DIR}/app/ui
    ${PROJECT_SOURCE_DIR}/hal
)

# Build simulator executable
add_executable(coldwallet_sim ${APP_SOURCES})

target_include_directories(coldwallet_sim PRIVATE
    ${APP_INCLUDES}
    ${SDL2_INCLUDE_DIRS}
    ${PROJECT_SOURCE_DIR}/external
    ${PROJECT_SOURCE_DIR}/external/lvgl
    ${PROJECT_SOURCE_DIR}/../ESP32-S3-Touch-LCD-4.3/examples/ESP-IDF/08_lvgl_Porting/components/trezor_crypto/src
)

target_compile_definitions(coldwallet_sim PRIVATE
    LV_CONF_INCLUDE_SIMPLE
)

target_link_libraries(coldwallet_sim
    lvgl
    ${SDL2_LIBRARIES}
    m
    pthread
)

# Print build info
message(STATUS "ColdWalletESP Desktop Simulator")
message(STATUS "  Resolution: 800x480")
message(STATUS "  Backend:    SDL2")
message(STATUS "  LVGL:       v9.2.2")

# ColdWalletESP

## Overview

ColdWalletESP adalah hardware cryptocurrency cold wallet berbasis ESP32-S3 yang berjalan secara offline.

## Hardware

- Waveshare ESP32-S3 Touch LCD 4.3
- ESP32-S3 N16R8
- 16MB Flash
- 8MB PSRAM
- GT911 Touch Controller
- MicroSD Card

## MVP Scope

- Bitcoin
- BNB Smart Chain

## Architecture

- Air-gapped
- Offline First
- QR Based Transfer
- LVGL Interface

## Development Flow

Desktop Simulator
→ UI Logic
→ Crypto Core
→ Secure Storage
→ QR Display
→ Real Device

# ColdWalletESP

<!-- Badges -->
[![License: Apache 2.0](https://img.shields.io/badge/License-Apache_2.0-blue.svg)](LICENSE)
[![Phase 5.6](https://img.shields.io/badge/Phase-5.6-green.svg)](PROJECT_STATUS.md)
[![Status: Active](https://img.shields.io/badge/Status-Active-brightgreen.svg)](PROJECT_STATUS.md)
[![ESP-IDF 5.3](https://img.shields.io/badge/ESP--IDF-5.3-blue.svg)](https://docs.espressif.com/projects/esp-idf/en/latest/esp32s3/)
[![LVGL](https://img.shields.io/badge/LVGL-8.4_/_9.2-orange.svg)](https://lvgl.io)
[![Platform: ESP32-S3](https://img.shields.io/badge/Platform-ESP32_S3-lightgrey.svg)](https://www.espressif.com/en/products/socs/esp32-s3)

Air-gapped hardware cryptocurrency cold wallet built on ESP32-S3.
Private keys never touch an online device. Transactions move via QR codes only.

<p align="center">
  <img src="docs/images/screenshots/dashboard.jpg" alt="ColdWalletESP Dashboard" width="800">
</p>

---

## What Is ColdWalletESP?

ColdWalletESP is a physical cold wallet device that stores your cryptocurrency
private keys completely offline. It runs on a $25 Waveshare ESP32-S3 Touch LCD
4.3 board — no Wi-Fi, no Bluetooth, no USB data. Just you, your device, and a
camera.

To send cryptocurrency, a companion app on your phone or PC builds an unsigned
transaction as a QR code. The device scans it, you confirm the details on the
touchscreen, and the device signs the transaction offline. The signed transaction
is displayed as a new QR code for the companion app to broadcast. No step in
this process ever exposes your private key to an online device.

## Project Goals

- Build a fully open-source hardware wallet that anyone can audit, build, and modify
- Keep private keys permanently offline through hardware-enforced air-gap
- Use only audited, well-established cryptographic libraries — no custom crypto
- Provide a professional touchscreen UI with the same polish as commercial wallets
- Enable the community to extend support for additional chains and features

## Project Philosophy

**Security First.** Every design decision starts with the question: "Does this
increase or decrease the attack surface?" If the answer is unclear, the safer
option wins.

**Air-gapped by Design.** Network stacks (Wi-Fi, Bluetooth, USB data) are
compiled out of the firmware at build time. This is not a software toggle —
the code does not exist in the binary. The only way data enters or leaves the
device is through the touchscreen (QR codes).

**No Custom Cryptography.** All cryptographic operations use audited libraries:
trezor-crypto for BIP39/BIP32, mbedTLS for secp256k1, and Espressif's hardware
RNG for random number generation. The project does not implement, modify, or
wrap cryptographic primitives.

**Simulator Before Hardware.** Every screen and interaction is developed and
tested in a desktop LVGL simulator before being flashed to the ESP32. This
catches layout bugs, navigation issues, and logic errors without touching
hardware.

**Incremental Development.** The project follows a strict phase-based roadmap.
Each phase builds on the validated output of the previous one.

**Every Phase Must Be Validated Before Progressing.** Phases are locked after
hardware validation. Locked phases cannot be modified — no feature additions,
no UI changes, no crypto changes — without explicit unlock approval. This
prevents regressions and ensures every shipped feature is proven working.

## How It Works

```
 ┌─────────────┐         ┌─────────────┐         ┌─────────────┐
 │  Companion   │  QR #1  │  ColdWallet  │  QR #2  │  Companion   │
 │  App (PC/    │────────>│  ESP (offline)│────────>│  App (PC/    │
 │  Phone)      │         │              │         │  Phone)      │
 └─────────────┘         └─────────────┘         └─────────────┘
   Build unsigned TX        User confirms &         Broadcast signed
   as QR code               device signs TX         TX to network
```

1. **Build** — Companion app constructs an unsigned transaction and displays it as a QR code
2. **Scan** — ColdWalletESP reads the QR code from the touchscreen
3. **Confirm** — User reviews recipient, amount, and fee on the device display
4. **Sign** — Device signs the transaction with the private key (never leaves the device)
5. **Broadcast** — Device displays the signed transaction as a QR code; companion app broadcasts it

No step in this process ever exposes your private key to an online device.

<p align="center">
  <img src="docs/images/screenshots/receive-qr.jpg" alt="ColdWalletESP Receive Screen — QR Code and Address" width="800">
  <br>
  <em>Receive screen: wallet address and QR code displayed on the 4.3" touchscreen</em>
</p>

## Hardware

| Component       | Specification                          |
|-----------------|----------------------------------------|
| Board           | Waveshare ESP32-S3 Touch LCD 4.3       |
| MCU             | ESP32-S3 N16R8                         |
| Flash           | 16 MB                                  |
| PSRAM           | 8 MB (Octal SPI)                       |
| Display         | 4.3" 800x480 RGB TFT (ST7701 controller) |
| Touch           | GT911 capacitive touch controller      |
| Storage         | MicroSD card slot                      |
| Connectivity    | USB-C (power + flash only, no data)    |
| Power           | USB-C or battery                       |
| Purchase        | [Waveshare Product Page](https://www.waveshare.com/esp32-s3-touch-lcd-4.3.htm) |

Hardware schematics and mechanical drawings are available in
`ESP32-S3-Touch-LCD-4.3/hardware/`.

## Security Model

<p align="center">
  <img src="docs/images/screenshots/pin-screen.jpg" alt="ColdWalletESP PIN Entry Screen" width="800">
  <br>
  <em>PIN entry: 6-digit keypad with brute-force wipe protection</em>
</p>

| Property                | Implementation                              |
|-------------------------|---------------------------------------------|
| Air-gapped              | No Wi-Fi, Bluetooth, or USB data stacks     |
| Communication           | QR codes only (touchscreen in/out)          |
| Key encryption          | AES-256-GCM at rest in NVS                  |
| Access control          | 6-digit PIN with timed lockout              |
| Brute-force protection  | Wallet wipe after max retry count           |
| Memory safety           | `secure_memzero()` on all sensitive buffers |
| RNG                     | Espressif hardware RNG (`esp_fill_random`)  |
| Crypto libraries        | trezor-crypto + mbedTLS (no custom crypto)  |

**This project has not undergone an independent security audit.**
The cryptographic implementation relies on audited third-party libraries
(trezor-crypto, mbedTLS), but the integration layer — seed storage, PIN
management, memory zeroization, and transaction signing — has not been
independently reviewed. Treat this software as experimental until a formal
audit is completed.

<p align="center">
  <img src="docs/images/screenshots/security-screen.jpg" alt="ColdWalletESP Security Settings" width="800">
  <br>
  <em>Security settings: PIN lock, auto-lock, wipe protection, seed phrase management</em>
</p>

See [SECURITY.md](SECURITY.md) for the full threat model, vulnerability
disclosure process, and cryptographic restrictions.

## Supported Chains

| Chain             | Status            | Address Type      | Capabilities             |
|-------------------|-------------------|-------------------|--------------------------|
| BNB Smart Chain   | Phase 5.6 (locked)| EVM (0x...)       | Send, Receive, Sign, QR  |
| Bitcoin (BTC)     | In development    | P2WPKH (SegWit)   | Receive (address + QR)   |

BNB Smart Chain transaction signing is fully implemented on hardware. Bitcoin
address derivation and receive screen are working; transaction signing is
planned for a future phase.

## Features

### Implemented (Hardware Validated)

- [x] Wallet creation — BIP39 12-word mnemonic generation
- [x] Wallet restore — recover from existing seed phrase
- [x] PIN protection — 6-digit PIN with brute-force wipe
- [x] Dashboard — portfolio view with wallet balance and graph
- [x] Send screen — BNB transaction form (recipient, amount, nonce, fee)
- [x] Transaction review — confirm details before signing
- [x] Transaction signing — EVM/BNB with secp256k1 (mbedTLS)
- [x] Signed TX QR — display signed transaction as QR code
- [x] Raw TX view — inspect raw transaction hex
- [x] Receive screen — wallet address with QR code display
- [x] Address copy — copy address to internal buffer
- [x] Address book — save and manage recipient addresses
- [x] Multi-account — switch between BNB and BTC accounts
- [x] Wallet profile — customizable wallet name
- [x] Settings screen — device configuration
- [x] Security screen — security settings and session wipe
- [x] Display screen — brightness and display settings
- [x] Session wipe — factory reset with confirmation
- [x] Auto-lock — automatic lock after inactivity
- [x] Entropy engine — hardware RNG for key generation
- [x] Encrypted seed storage — AES-256-GCM in NVS
- [x] Keccak-256 — Ethereum address derivation
- [x] BIP32/BIP44 — hierarchical deterministic key derivation

### Implemented (Simulator Only)

- [x] Desktop simulator — full UI reproduction on Linux (LVGL v9.2 + SDL2)
- [x] Mnemonic loader — load and display seed phrases
- [x] Onboarding PIN — create PIN during wallet setup
- [x] Seed confirmation — verify mnemonic words during onboarding
- [x] Welcome screen — first-run onboarding flow

### In Development

- [ ] QR scanner input — camera-based QR code reading
- [ ] QR polish — improved QR rendering and scanning reliability
- [ ] Phase 5.7 — QR Polish (next phase)

### Planned

- [ ] USDT BEP20 — Tether token transactions
- [ ] USDC BEP20 — USD Coin token transactions
- [ ] Bitcoin native signing — BTC transaction signing
- [ ] Secure firmware updates — signed OTA updates
- [ ] Companion web app — browser-based unsigned TX builder

## Project Architecture

```
ColdWalletESP/
├── ESP32-S3-Touch-LCD-4.3/     Waveshare board package
│   ├── hardware/                Schematics (PDF) and dimensions (STEP)
│   └── examples/ESP-IDF/08_lvgl_Porting/
│       ├── main/                Firmware source (C, ESP-IDF)
│       │   ├── main.c           Entry point (app_main)
│       │   ├── wallet/          Crypto core (21 modules)
│       │   ├── *_screen.c       UI screens (26 files)
│       │   └── icon_*.h         Embedded icon data
│       ├── components/          Vendored dependencies
│       ├── sdkconfig            ESP-IDF configuration
│       └── partitions.csv       Flash partition table
├── simulator/                   Desktop LVGL simulator
│   ├── main.cpp                 Entry point
│   ├── app/ui/screens/          Screen implementations (C++17)
│   ├── app/ui/components/       Reusable UI widgets
│   ├── app/navigation/          Screen stack navigation
│   ├── app/models/              Data models
│   ├── hal/                     SDL2 hardware abstraction
│   └── external/lvgl/           LVGL v9.2 (git submodule)
├── shared/                      Code shared between firmware and simulator
│   └── pin_layout.h             PIN screen layout constants
├── tools/                       Build and utility scripts
│   ├── cwflash.sh               ESP32 build + flash + monitor
│   └── convert_png_to_lvgl.py   PNG to LVGL C array converter
├── tests/                       Test files
├── ai/                          Development context and rules
├── docs/                        Architecture decisions and verification
├── LICENSE                      Apache License 2.0
├── NOTICE                       Third-party attributions
├── SECURITY.md                  Security policy and disclosure process
└── README.md                    This file
```

**Note:** The firmware source lives deep inside the Waveshare BSP directory
structure (`ESP32-S3-Touch-LCD-4.3/examples/ESP-IDF/08_lvgl_Porting/main/`).
This path is inherited from the original Waveshare board demo. The simulator
(`simulator/`) has a clean, flat structure.

## Building

### Prerequisites

- **OS:** Linux (tested on Arch/CachyOS)
- **CMake:** >= 3.12
- **Compiler:** GCC/G++ with C++17 support
- **SDL2:** libsdl2 (for the simulator)
- **Git:** with submodule support

Install on Arch-based systems:
```bash
sudo pacman -S sdl2 cmake base-devel git
```

Install on Debian/Ubuntu:
```bash
sudo apt install libsdl2-dev cmake build-essential git pkg-config
```

### Simulator

The simulator runs the full UI on your desktop using LVGL v9.2 and SDL2.
No hardware required.

```bash
git clone --recursive <repo-url>
cd ColdWalletESP-OSS/simulator
./run.sh
```

Or manually:
```bash
cd simulator
mkdir build && cd build
cmake ..
make -j$(nproc)
./bin/coldwallet_sim
```

The simulator renders at 800x480 (same as the hardware display) and responds
to mouse clicks as touch input.

### Firmware

Requires [ESP-IDF 5.3+](https://docs.espressif.com/projects/esp-idf/en/latest/esp32s3/get-started/).

```bash
# Set up ESP-IDF environment
source ~/esp/esp-idf/export.sh

# Navigate to firmware project
cd ESP32-S3-Touch-LCD-4.3/examples/ESP-IDF/08_lvgl_Porting

# Set target chip
idf.py set-target esp32s3

# Build
idf.py build

# Flash (replace /dev/ttyACM0 with your port)
idf.py -p /dev/ttyACM0 flash monitor
```

Or use the automated script:
```bash
# Edit tools/cwflash.sh to set your IDF_PATH and serial port
./tools/cwflash.sh
```

**After flashing:** the board may require a physical RST button press to
exit download mode. If the board appears stuck (boot:0x0), unplug USB for
10 seconds, reconnect, and press RST.

## Development Workflow

```
Desktop Simulator → UI Logic → Crypto Core → Hardware Validation → Lock
```

1. All UI work starts in the **simulator** (fast iteration, no hardware needed)
2. Crypto core is developed and tested independently
3. Integration is validated on **real hardware** (Waveshare board)
4. Each phase is **locked** after hardware validation passes
5. Locked phases are frozen — no modifications without explicit approval

## Contributing

Contributions are welcome. Please follow this workflow:

1. Fork the repository
2. Create a feature branch from `master`
3. Make your changes
4. Test in the simulator first
5. Submit a pull request with a clear description

**Security vulnerabilities:** Do NOT open public issues. See [SECURITY.md](SECURITY.md)
for the responsible disclosure process.

**Code style:** C99 (firmware), C++17 (simulator). Match the existing style
in each file.

**Crypto changes:** All modifications to cryptographic code require review
before merging. See [SECURITY.md](SECURITY.md) for allowed algorithms and
libraries.

## Third-Party Acknowledgments

This project builds on the work of several open-source projects:

| Component | License | Source |
|-----------|---------|--------|
| [LVGL](https://lvgl.io) | MIT | UI framework (v8.4 firmware, v9.2 simulator) |
| [trezor-crypto](https://github.com/trezor/trezor-crypto) | MIT / BSD-3-Clause | BIP39/BIP32 cryptographic primitives |
| [Espressif ESP-IDF](https://docs.espressif.com/projects/esp-idf/) | Apache-2.0 | Build system, drivers, mbedTLS |
| [Espressif ESP LCD Touch](https://github.com/espressif/esp-bsp) | Apache-2.0 | GT911 touch driver |
| [Waveshare BSP](https://www.waveshare.com/esp32-s3-touch-lcd-4.3.htm) | Apache-2.0 | Board support package and schematics |
| [SDL2](https://www.libsdl.org/) | zlib | Simulator display backend |
| [Arm mbedTLS](https://www.trustedfirmware.org/projects/mbed-tls/) | Apache-2.0 | secp256k1 elliptic curve operations |

Full license texts and copyright notices are in [NOTICE](NOTICE).

## License

Copyright 2025-2026 ColdWalletESP Contributors

Licensed under the [Apache License, Version 2.0](LICENSE).

Third-party components are licensed under their own terms.
See [NOTICE](NOTICE) for details.

## Roadmap

| Phase | Name | Status |
|-------|------|--------|
| 4.x   | Wallet Onboarding | **LOCKED** |
| 5.0   | Seed Storage | **LOCKED** |
| 5.1   | BIP39 Integration | **LOCKED** |
| 5.2   | Dashboard | **LOCKED** |
| 5.3   | Send Screen | **LOCKED** |
| 5.4   | Transaction Signing | **LOCKED** |
| 5.5   | Signed TX QR | **LOCKED** |
| 5.6   | Receive Screen | **LOCKED** |
| 5.7   | QR Polish | Next |
| 6     | Transaction Signing Polish | Planned |
| 7     | USDT / USDC BEP20 | Planned |
| 8     | Bitcoin Native Signing | Planned |

See [PROJECT_STATUS.md](PROJECT_STATUS.md) for detailed validation results.

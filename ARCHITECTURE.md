# ColdWalletESP Architecture

This document describes the internal architecture of ColdWalletESP.
It targets embedded developers, firmware engineers, security researchers,
and contributors who need to understand how the system works before
modifying or extending it.

For user-facing documentation, see [README.md](README.md).
For security policies and disclosure, see [SECURITY.md](SECURITY.md).

---

## 1. System Overview

ColdWalletESP is an air-gapped hardware wallet built on the ESP32-S3
microcontroller. It has two build targets that share UI logic:

- **Firmware** — runs on the Waveshare ESP32-S3 Touch LCD 4.3 board
  (ESP-IDF 5.3, LVGL v8.4, C99)
- **Simulator** — runs on Linux desktop
  (CMake, LVGL v9.2, SDL2, C++17)

The simulator is the primary development environment. All UI work is
validated on desktop before being ported to hardware. The firmware
adds hardware-specific layers (NVS storage, mbedTLS crypto, LCD/touch
drivers) beneath the shared UI and wallet logic.

```
┌─────────────────────────────────────────────────────────┐
│                    Application Layer                     │
│  ┌─────────────┐  ┌─────────────┐  ┌─────────────────┐ │
│  │   Screens    │  │  Navigation  │  │    Auto-lock    │ │
│  │  (26 files)  │  │   (stack)    │  │                 │ │
│  └─────────────┘  └─────────────┘  └─────────────────┘ │
├─────────────────────────────────────────────────────────┤
│                    Wallet Core Layer                     │
│  ┌────────┐ ┌────────┐ ┌────────┐ ┌────────┐ ┌──────┐ │
│  │wallet_ │ │account_│ │address_│ │  seed_ │ │ pin_ │ │
│  │core    │ │manager │ │book    │ │storage │ │mgr   │ │
│  └────────┘ └────────┘ └────────┘ └────────┘ └──────┘ │
│  ┌────────┐ ┌────────┐ ┌────────┐ ┌────────┐ ┌──────┐ │
│  │wallet_ │ │wallet_ │ │  tx_   │ │  rlp   │ │  sig │ │
│  │state   │ │profile │ │context │ │        │ │ ner  │ │
│  └────────┘ └────────┘ └────────┘ └────────┘ └──────┘ │
├─────────────────────────────────────────────────────────┤
│                    Crypto Layer                          │
│  ┌────────┐ ┌────────┐ ┌────────┐ ┌────────┐ ┌──────┐ │
│  │bip39   │ │bip32   │ │entropy │ │eth_    │ │secu- │ │
│  │        │ │        │ │        │ │address │ │rity  │ │
│  └────────┘ └────────┘ └────────┘ └────────┘ └──────┘ │
├─────────────────────────────────────────────────────────┤
│         trezor-crypto (BIP39/BIP32/SHA2/HMAC/PBKDF2)   │
│         mbedTLS (secp256k1 via ESP-IDF)                 │
│         ESP RNG (esp_fill_random)                       │
├─────────────────────────────────────────────────────────┤
│                    Storage Layer                         │
│  ┌─────────────────────────────────────────────────┐    │
│  │  NVS (Non-Volatile Storage) — ESP-IDF           │    │
│  │  Keys: wallet/state, wallet/pin_hash,            │    │
│  │        wallet/enc_mnemonic, wallet/contacts,     │    │
│  │        wallet/retry_count, wallet/lock_until,    │    │
│  │        wallet/profile_name, wallet/assets        │    │
│  └─────────────────────────────────────────────────┘    │
├─────────────────────────────────────────────────────────┤
│                    HAL / Platform                        │
│  ┌──────────────────────┐  ┌──────────────────────────┐ │
│  │  ESP32-S3 Firmware   │  │  Desktop Simulator       │ │
│  │  waveshare_rgb_lcd   │  │  hal_sdl.cpp             │ │
│  │  lvgl_port.c         │  │  SDL2 window + input     │ │
│  │  GT911 touch driver  │  │  Mouse → touch           │ │
│  │  ESP-IDF 5.3         │  │  LVGL v9.2 + SDL2        │ │
│  └──────────────────────┘  └──────────────────────────┘ │
└─────────────────────────────────────────────────────────┘
```

The air-gap boundary is enforced at compile time: the firmware binary
contains no Wi-Fi, Bluetooth, or USB data stack code. The simulator
has no network calls. Data enters and leaves the device exclusively
through QR codes on the touchscreen.


## 2. Firmware Architecture

The firmware runs on ESP-IDF 5.3 and is structured in layers. Each
layer depends only on the layer below it.

### 2.1 Application Layer

UI screens implemented in LVGL v8. Each screen is a single `.c` file
that creates its widget tree, registers callbacks, and handles layout.
Screens do not contain business logic — they call into the Wallet Core
layer for all state changes.

| Screen | File | Purpose |
|--------|------|---------|
| Splash | `splash.c` | Boot animation with progress arc |
| PIN Entry | `pin.c` | 6-digit keypad, SHA-256 hash verification |
| Welcome | `welcome_screen.c` | First-run: create or restore wallet |
| Dashboard | `dashboard.c` | Portfolio view, action buttons, nav bar |
| Send | `send_screen.c` | Transaction form (recipient, amount, fee) |
| Review TX | `review_transaction_screen.c` | Confirm transaction details |
| Confirmation | `confirmation_screen.c` | Final sign confirmation |
| Signing | `signing_screen.c` | Signing animation (delegates to signed_tx_qr) |
| Signed TX QR | `signed_tx_qr_screen.c` | Display signed transaction as QR |
| Raw TX | `raw_tx_screen.c` | Inspect raw transaction hex |
| Receive | `receive_screen.c` | Wallet address + QR code display |
| Assets | `assets_screen.c` | Token list with balances |
| Device | `device_screen.c` | Firmware version, board info |
| Settings | `settings_screen.c` | Security, Display, Device, Reset |
| Security | `security_screen.c` | PIN lock, auto-lock, wipe protection |
| Display | `display_screen.c` | Brightness and display settings |
| Address Book | `address_book_screen.c` | Manage saved addresses |
| History | `history_screen.c` | Transaction history view |
| Lock | `lock_screen.c` | Auto-lock idle screen |
| Session Wipe | `session_wipe_settings_screen.c` | Wipe mode configuration |
| Reset Wallet | `reset_wallet_screen.c` | Factory reset confirmation |
| Mnemonic Loader | `loader_screen.c` | Seed generation progress |
| Seed Confirm | `seed_confirm_screen.c` | Verify mnemonic words |
| Restore Wallet | `restore_wallet_screen.c` | Enter existing seed phrase |
| Edit Wallet Name | `edit_wallet_name_screen.c` | Change wallet label |
| Select Account | `select_account_modal.c` | Switch BNB/BTC account |

Navigation is managed by `splash.c` and `pin.c` at boot. After
authentication, screens push/pop via direct `lv_scr_load()` calls.
There is no centralized navigation stack in the firmware (unlike
the simulator).

### 2.2 Wallet Core Layer

The `wallet/` directory contains 21 modules that implement all
wallet logic. This layer has no LVGL dependency — it is pure C
with ESP-IDF and mbedTLS dependencies.

| Module | File | Responsibility |
|--------|------|----------------|
| Wallet Core | `wallet_core.c` | High-level wallet lifecycle (generate, lock, unlock, reset) |
| Wallet State | `wallet_state.c` | Persist wallet state (EMPTY/READY) in NVS |
| Wallet Profile | `wallet_profile.c` | Wallet name/label management |
| Account Manager | `account_manager.c` | Multi-account: BNB and BTC account switching |
| Seed | `seed.c` | BIP39 seed derivation from mnemonic |
| Seed Storage | `seed_storage.c` | Encrypt/decrypt mnemonic with AES-256-GCM |
| BIP39 | `bip39.c` | 12-word mnemonic generation (wraps trezor-crypto) |
| BIP32 | `bip32.c` | HD key derivation (wraps trezor-crypto) |
| Entropy | `entropy.c` | Hardware RNG via `esp_fill_random()` |
| PIN Manager | `pin_manager.c` | PIN set/verify/clear operations |
| Passphrase | `passphrase.c` | BIP39 passphrase (25th word) support |
| Signer | `signer.c` | Transaction signing: Keccak-256 hash, secp256k1 ECDSA |
| Transaction | `transaction.c` | Transaction struct builder (to, amount, nonce, gas, chain) |
| Signed TX | `signed_tx.c` | Build signed transaction hex, recover sender address |
| TX Context | `tx_context.c` | Current transaction state for UI screens |
| RLP | `rlp.c` | RLP encoding for Ethereum transactions |
| ETH Address | `eth_address.c` | Keccak-256 based Ethereum address derivation |
| Address Context | `address_context.c` | Current address state for UI screens |
| Address Book | `address_book.c` | Contact storage (names + addresses) in NVS |
| Asset Cache | `asset_cache.c` | Cached balance data (public, non-secret) |
| Security Utils | `security_utils.c` | `secure_memzero()` — volatile memset that cannot be optimized out |

### 2.3 Crypto Layer

ColdWalletESP does not implement custom cryptography. All
primitives are provided by audited libraries:

**trezor-crypto** (vendored in `components/trezor_crypto/`):
- BIP39 mnemonic generation and validation
- BIP32 hierarchical deterministic key derivation
- HMAC-SHA512
- PBKDF2-SHA512
- SHA-256 / SHA-512

**mbedTLS** (via ESP-IDF):
- secp256k1 elliptic curve operations
- ECDSA signing and public key recovery
- SHA-256 (for PIN hashing in `pin.c`)

**Espressif hardware RNG**:
- `esp_fill_random()` for entropy generation
- Used by `entropy.c` to seed mnemonic generation

**ColdWalletESP crypto integration** (`wallet/` modules):
- `bip39.c` wraps trezor-crypto's `mnemonic_generate()` for 12-word generation
- `bip32.c` wraps trezor-crypto's `hdnode_from_seed()` for key derivation
- `signer.c` implements Keccak-256 (for Ethereum tx hashing) and calls
  mbedTLS for secp256k1 ECDSA signing
- `eth_address.c` implements Keccak-256 for Ethereum address derivation
- `seed_storage.c` uses ESP-IDF's mbedTLS for AES-256-GCM encryption

### 2.4 Storage Layer

All persistent data uses ESP-IDF's NVS (Non-Volatile Storage) under
the `"wallet"` namespace. NVS is backed by flash partition.

| NVS Key | Type | Content | Secret? |
|---------|------|---------|---------|
| `wallet/state` | u8 | Wallet lifecycle (EMPTY=0, READY=1) | No |
| `wallet/pin_hash` | blob[32] | SHA-256 hash of 6-digit PIN | No (hashed) |
| `wallet/enc_mnemonic` | blob | AES-256-GCM encrypted 12-word mnemonic | Yes (encrypted) |
| `wallet/contacts` | blob | Address book entries | No |
| `wallet/retry_count` | u8 | PIN attempt counter | No |
| `wallet/lock_until` | u64 | PIN lockout timestamp (ms) | No |
| `wallet/profile_name` | string | User-visible wallet label | No |
| `wallet/assets` | blob | Cached balance data | No |

**Forbidden in NVS** (enforced by code review):
plaintext mnemonic, seed, master_node, private_key, chain_code,
signed_tx, PIN in plaintext.

### 2.5 HAL / Platform Layer

| Component | Firmware | Simulator |
|-----------|----------|-----------|
| Display | `waveshare_rgb_lcd_port.c` (ST7701 RGB LCD) | `hal_sdl.cpp` (SDL2 window) |
| Touch | GT911 via `espressif__esp_lcd_touch_gt911` | Mouse events via SDL2 |
| LVGL Port | `lvgl_port.c` (FreeRTOS mutex, task) | Direct LVGL init in `main.cpp` |
| NVS | ESP-IDF `nvs_flash` | Stub (returns defaults) |
| RNG | `esp_fill_random()` | `std::random_device` |
| Timer | ESP-IDF `esp_timer` | LVGL tick via SDL2 |

### 2.6 ESP-IDF Layer

The firmware depends on these ESP-IDF components:

- `esp_system` — system functions, restart
- `nvs_flash` — non-volatile key-value storage
- `mbedtls` — AES-256-GCM, SHA-256, secp256k1
- `esp_lcd_panel_ops` — RGB LCD panel operations
- `esp_lcd_touch` — capacitive touch interface
- `esp_timer` — high-resolution timers
- `esp_random` — hardware random number generator
- `freertos` — task scheduling, mutexes

Build configuration: `sdkconfig.defaults` targets ESP32-S3 with
8MB flash, Octal SPI PSRAM, and custom partition table.


## 3. Boot Flow

```mermaid
flowchart TD
    A[Power On] --> B[ESP32-S3 Bootloader]
    B --> C[ESP-IDF Initialization]
    C --> D[NVS Flash Init]
    D --> E[Account Manager Load]
    E --> F[LCD + Touch Init]
    F --> G[Auto-lock Init]
    G --> H[Splash Screen]
    H --> I{Wallet State?}
    I -->|WALLET_STATE_EMPTY| J[Welcome Screen]
    I -->|WALLET_STATE_READY| K[PIN Entry Screen]
    J --> L[Create / Restore Wallet]
    L --> M[Mnemonic Generation]
    M --> N[Seed Confirmation]
    N --> O[Set PIN]
    O --> P[Encrypt + Store Seed]
    P --> Q[Dashboard]
    K -->|PIN Correct| Q
    K -->|PIN Wrong| R[Error + Lockout Timer]
    R --> K
    Q --> S[Auto-lock Timer Running]
```

**Firmware boot sequence** (`main.c:app_main()`):

1. `nvs_flash_init()` — initialize non-volatile storage
2. `account_manager_load()` — load active account (BNB/BTC)
3. `waveshare_esp32_s3_rgb_lcd_init()` — initialize LCD and touch
4. `auto_lock_init()` — start idle timer
5. `splash_create()` — display boot animation
6. After 10 seconds, route based on `wallet_state_get()`:
   - `WALLET_STATE_EMPTY` → `welcome_screen_create()`
   - `WALLET_STATE_READY` → `pin_create_mode(PIN_MODE_UNLOCK)`


## 4. Wallet Lifecycle

### 4.1 Create Wallet

```mermaid
sequenceDiagram
    participant U as User
    participant UI as Welcome Screen
    participant WC as wallet_core
    participant BIP as bip39
    participant ENT as entropy
    participant SS as seed_storage
    participant WS as wallet_state

    U->>UI: Tap "Create Wallet"
    UI->>WC: wallet_generate()
    WC->>BIP: mnemonic_generate_12()
    BIP->>ENT: entropy_generate()
    ENT-->>BIP: 32 bytes random
    BIP-->>WC: 12 words
    WC->>SS: seed_store_encrypted_mnemonic(words)
    SS-->>WC: encrypted + stored
    WC->>WS: wallet_state_set(READY)
    WS-->>WC: state saved
    WC-->>UI: success
    UI->>U: Show seed confirmation screen
```

1. User taps "Create Wallet" on the welcome screen
2. `wallet_generate()` calls `mnemonic_generate_12()`
3. `entropy_generate()` reads 32 bytes from ESP hardware RNG
4. `bip39.c` generates 12 BIP39 English words
5. Words are displayed for backup verification
6. User confirms words on `seed_confirm_screen`
7. `seed_store_encrypted_mnemonic()` encrypts with AES-256-GCM
8. `wallet_state_set(WALLET_STATE_READY)` persists state
9. User sets a 6-digit PIN

### 4.2 Encrypt Seed

`seed_storage.c` encrypts the 12-word mnemonic before writing to NVS:

- Algorithm: AES-256-GCM
- Key derivation: PBKDF2-SHA512 from device-unique key material
- Storage: `wallet/enc_mnemonic` NVS key
- The plaintext mnemonic exists in RAM only during encryption,
  then `secure_memzero()` clears the buffer

### 4.3 Unlock (PIN Entry)

1. User enters 6 digits on the PIN keypad
2. `pin.c` hashes the input with SHA-256
3. Hash is compared against `wallet/pin_hash` in NVS
4. On match: decrypt mnemonic, load into memory, navigate to dashboard
5. On failure: increment `wallet/retry_count`, show error, apply lockout
6. Lockout timing: 30s after 3 failures, 5 minutes after 5 failures

### 4.4 Sign Transaction

```mermaid
sequenceDiagram
    participant U as User
    participant UI as Send Screen
    participant TX as tx_context
    participant RLP as rlp
    participant SIG as signer
    participant SEC as security_utils

    U->>UI: Enter recipient + amount
    UI->>TX: tx_context_prepare()
    U->>UI: Tap "Sign"
    UI->>TX: tx_context_sign_current()
    TX->>RLP: rlp_encode_transaction()
    RLP-->>TX: RLP bytes
    TX->>SIG: tx_hash_keccak(rlp_bytes)
    SIG-->>TX: keccak hash
    TX->>SIG: tx_sign(hash)
    SIG-->>TX: (r, s, v)
    TX->>TX: Build signed hex
    TX-->>UI: signed_tx_hex ready
    UI->>U: Show QR code
    TX->>SEC: secure_memzero(private_key)
```

### 4.5 Auto-Lock

`auto_lock.c` monitors user activity and locks the device after
inactivity:

- Configurable timeout: 30s, 1min, 5min, or never
- `auto_lock_note_activity()` is called on every touch event
- When timeout expires, `auto_lock_request_lock()` loads the lock screen
- Lock screen requires PIN to return to previous state
- `auto_lock_restore_previous_screen()` returns to the screen
  the user was on before locking

### 4.6 Session Wipe

`session_wipe.c` clears sensitive data from RAM without erasing
the encrypted seed from NVS:

- `SESSION_WIPE_MINIMAL` — clears private key only
- `SESSION_WIPE_RELAXED` — clears private key + mnemonic cache
- `SESSION_WIPE_AGGRESSIVE` — clears all wallet state from RAM

Full factory reset (`reset_wallet_screen.c`) erases the encrypted
seed from NVS, resetting `wallet_state` to `WALLET_STATE_EMPTY`.


## 5. Security Architecture

### 5.1 PIN Protection

| Property | Implementation |
|----------|---------------|
| Format | 6-digit numeric |
| Hashing | SHA-256 via mbedTLS |
| Storage | `wallet/pin_hash` in NVS (32 bytes) |
| Lockout | 30s after 3 failures, 5min after 5 failures |
| Wipe | Configurable: wipe wallet after N failures |

The PIN is never stored in plaintext. The SHA-256 hash is computed
in `pin.c` using `mbedtls_sha256()` and compared byte-for-byte
against the stored hash.

### 5.2 Seed Encryption

- Algorithm: AES-256-GCM (authenticated encryption)
- Key: derived from device-unique material via PBKDF2-SHA512
- IV: random, stored alongside ciphertext
- Tag: GCM authentication tag for integrity verification
- Storage: `wallet/enc_mnemonic` NVS key (ciphertext + IV + tag)

### 5.3 Memory Zeroization

`security_utils.c` provides `secure_memzero()` — a volatile memset
implementation that the compiler cannot optimize away. Used for:

- Private key buffers after signing
- Mnemonic buffers after encryption
- Seed buffers after key derivation
- TX context after signing

### 5.4 Recovery Verification

During wallet creation, the user must verify their mnemonic by
selecting words in the correct order on `seed_confirm_screen.c`.
This prevents the user from skipping the backup step.

### 5.5 Anti-Brute-Force

`pin.c` implements progressive lockout:

```
Attempt 1-2: immediate retry
Attempt 3-4: 30-second lockout
Attempt 5+:  5-minute lockout
```

The retry counter and lockout timestamp are stored in NVS
(`wallet/retry_count`, `wallet/lock_until`) and survive power cycles.


## 6. QR Transaction Flow

The air-gapped transaction signing flow:

```mermaid
sequenceDiagram
    participant CA as Companion App (Online)
    participant QR1 as QR Code #1
    participant DEV as ColdWalletESP (Offline)
    participant QR2 as QR Code #2

    CA->>CA: Build unsigned transaction
    CA->>QR1: Encode as QR (address, amount, nonce, gas, chain_id)
    QR1->>DEV: User scans QR on touchscreen
    DEV->>DEV: Parse transaction fields
    DEV->>DEV: Display review screen (recipient, amount, fee)
    DEV->>DEV: User confirms → RLP encode → Keccak hash → ECDSA sign
    DEV->>DEV: Build signed transaction hex
    DEV->>QR2: Display signed TX as QR code
    QR2->>CA: User scans signed QR with companion app
    CA->>CA: Broadcast signed transaction to network
```

**Data entering the device** (unsigned transaction fields):
- `to` — recipient address (42 chars, 0x-prefixed)
- `amount_wei` — value in wei
- `gas_limit` — gas limit
- `gas_price` — gas price in wei
- `nonce` — transaction nonce
- `chain_id` — chain identifier (56 for BNB Smart Chain)

**Data leaving the device** (signed transaction):
- Signed transaction hex (RLP-encoded, ECDSA-signed)
- No private key, no seed, no mnemonic — ever

**Verification step**: After signing, `signer.c` calls
`signer_recover_eth_address()` to recover the signer address from
the signature and compares it against the expected address. This
detects signing errors before the QR is displayed.


## 7. Repository Layout

```
ColdWalletESP/
├── ESP32-S3-Touch-LCD-4.3/          Waveshare board support package
│   ├── hardware/
│   │   ├── schematics/               Circuit schematic (PDF)
│   │   └── dimensions/               3D model (STEP)
│   └── examples/ESP-IDF/08_lvgl_Porting/
│       ├── main/                     Firmware source (C99)
│       │   ├── main.c                Entry point (app_main)
│       │   ├── *.c / *.h             UI screens (26 files)
│       │   ├── wallet/               Crypto core (21 modules)
│       │   ├── icon_*.h              Embedded icon data (C arrays)
│       │   └── lvgl_port.c           LVGL ESP-IDF porting layer
│       ├── components/
│       │   ├── lvgl__lvgl/           LVGL v8.4 (vendored)
│       │   ├── trezor_crypto/        BIP39/BIP32/SHA2 (vendored)
│       │   ├── espressif__esp_lcd_touch/     Touch interface
│       │   └── espressif__esp_lcd_touch_gt911/  GT911 driver
│       ├── sdkconfig                 ESP-IDF build config
│       └── partitions.csv            Flash partition table
│
├── simulator/                        Desktop LVGL simulator (C++17)
│   ├── main.cpp                      Entry point
│   ├── CMakeLists.txt                Build configuration
│   ├── lv_conf.h                     LVGL v9.2 configuration
│   ├── run.sh                        Build + launch script
│   ├── hal/
│   │   ├── hal.h                     HAL interface
│   │   └── hal_sdl.cpp              SDL2 implementation
│   ├── app/
│   │   ├── ui/screens/               Screen implementations
│   │   ├── ui/components/            Reusable widgets
│   │   ├── ui/theme/                 Custom dark theme
│   │   ├── ui/services/              Auto-lock service
│   │   ├── ui/assets/                Icons, splash images
│   │   ├── navigation/               Screen stack (push/pop)
│   │   └── models/                   Wallet state model
│   └── external/lvgl/               LVGL v9.2 (git submodule)
│
├── shared/                           Code shared between targets
│   └── pin_layout.h                  PIN screen layout constants
│
├── tools/
│   ├── cwflash.sh                    ESP32 build + flash + monitor
│   └── convert_png_to_lvgl.py        PNG → LVGL C array converter
│
├── tests/
│   └── phase5_seed_test.c            BIP39 seed derivation test
│
├── docs/
│   ├── images/screenshots/           Hardware photos + simulator screenshots
│   ├── decisions/                    Architecture Decision Records
│   └── roadmap/                      Phase completion reports
│
├── ai/                               Development context (AI assistant)
│
├── LICENSE                           Apache License 2.0
├── NOTICE                            Third-party attributions
├── SECURITY.md                       Security policy
├── ARCHITECTURE.md                   This file
├── PROJECT_STATUS.md                 Phase tracking
└── README.md                         Project overview
```


## 8. Dependencies

### LVGL

| Target | Version | License | Integration |
|--------|---------|---------|-------------|
| Firmware | v8.4.0 | MIT | Vendored in `components/lvgl__lvgl/` |
| Simulator | v9.2.2 | MIT | Git submodule in `simulator/external/lvgl/` |

The two LVGL versions have different APIs. Key differences:

| Feature | LVGL v8 (firmware) | LVGL v9 (simulator) |
|---------|-------------------|---------------------|
| Image widget | `lv_img_create()` | `lv_image_create()` |
| Image recolor | `lv_obj_set_style_img_recolor()` | `lv_obj_set_style_image_recolor()` |
| Point type | `lv_point_t` | `lv_point_precise_t` |
| Remove flag | `lv_obj_clear_flag()` | `lv_obj_remove_flag()` |
| Image scale | 256 = 1x | 256 = 1x (same) |

Screen code is not shared between firmware and simulator. Each target
has its own screen implementations. Layout constants are shared via
`shared/pin_layout.h`.

### ESP-IDF

| Component | Purpose |
|-----------|---------|
| `nfs_flash` | Non-volatile key-value storage |
| `mbedtls` | AES-256-GCM, SHA-256, secp256k1 |
| `esp_random` | Hardware random number generator |
| `esp_lcd_panel_ops` | RGB LCD panel control |
| `esp_timer` | High-resolution timers |
| `freertos` | Task scheduling, mutexes |

### trezor-crypto

Vendored subset from [trezor/trezor-crypto](https://github.com/trezor/trezor-crypto).
Licensed under MIT (most files) and BSD-3-Clause (`sha2.c/h`).

Included files: `bip39.c`, `bip39_english.c`, `hmac.c`, `pbkdf2.c`,
`sha2.c`, `memzero.c`, `trezor_bip32.c` (modified for ESP32).

`trezor_bip32.c` has been modified from upstream to use `esp_random`
for RNG and `mbedtls/ecp.h` for secp256k1 operations on ESP32-S3.

### mbedTLS

Used via ESP-IDF for:
- AES-256-GCM (seed encryption in `seed_storage.c`)
- SHA-256 (PIN hashing in `pin.c`)
- secp256k1 ECDSA (transaction signing in `signer.c`)
- secp256k1 public key recovery (`signer.c`)

### SDL2

Simulator-only dependency. Provides the display window and input
events. Licensed under zlib. Not vendored — installed as a system
package.


## 9. Future Architecture

The following architecture changes are planned but **not yet implemented**.
They are described here to document the intended direction.

### 9.1 QR Scanner Input

**Planned for**: Phase 5.7 (QR Polish)

The firmware currently displays QR codes but does not scan them.
Camera input will be added via the ESP32-S3's USB host capability
or a dedicated camera module. The QR parsing layer will feed decoded
data into `tx_context.c` for transaction construction.

### 9.2 Bitcoin Transaction Signing

**Planned for**: Phase 8

The current signer implements EVM/BNB signing (Keccak-256 + secp256k1).
Bitcoin requires:
- SegWit transaction serialization (BIP143)
- SHA-256d double hashing (instead of Keccak-256)
- P2WPKH script construction
- Different RLP-equivalent encoding

The `signer.c` module will be extended with a Bitcoin-specific signing
path, or a separate `btc_signer.c` will be introduced.

### 9.3 Token Transactions (USDT/USDC)

**Planned for**: Phases 7-8

USDT BEP20 and USDC BEP20 transactions are standard EVM contract calls.
The architecture requires:
- ERC-20 ABI encoding (transfer function selector + parameters)
- Token contract address resolution
- Token decimal handling in the UI

The `transaction.c` module will be extended to support contract call
data in addition to simple value transfers.

### 9.4 Secure Firmware Updates

**Planned for**: Future

Signed OTA (over-the-air) updates are not possible in the current
air-gapped design. A future approach may use:
- SD card-based firmware updates
- Signature verification before applying updates
- Rollback protection via NVS-stored version counter

This requires changes to the partition table and boot process.

---

*This document describes the architecture as implemented in Phase 5.6.
For the current development status, see [PROJECT_STATUS.md](PROJECT_STATUS.md).*

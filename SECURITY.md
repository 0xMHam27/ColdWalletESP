# Security Policy

## Supported Versions

| Version | Supported          |
|---------|--------------------|
| Phase 5.6 (current) | :white_check_mark: |
| < Phase 5.6 | :x: |

This project is under active development. Security fixes are applied
to the current development phase only.

## Security Model

ColdWalletESP is an air-gapped hardware cryptocurrency cold wallet.
Its security model is built on the following principles:

### Air-Gapped Architecture

- **No network interfaces.** Wi-Fi, Bluetooth, and USB data stacks
  are compiled out of the firmware.
- **QR-only communication.** All transaction data enters and leaves
  the device exclusively through QR codes displayed on or scanned by
  the 4.3" touchscreen.
- **No wireless attack surface.** The device has no radio firmware
  running at any time.

### Key Protection

- **Encrypted at rest.** Wallet seeds are stored encrypted with
  AES-256-GCM in NVS (non-volatile storage).
- **PIN-protected access.** The device requires a 6-digit PIN to
  unlock. After repeated failed attempts, the device enforces a
  timed lockout.
- **Brute-force wipe.** Exceeding the maximum retry count triggers
  a full wallet wipe, destroying all key material.
- **Memory zeroization.** Sensitive buffers (seeds, private keys,
  derived keys) are zeroed immediately after use using
  `secure_memzero()`.

### Cryptographic Libraries

- **No custom cryptography.** All cryptographic operations use
  audited, well-established libraries:
  - BIP39/BIP32/BIP44: trezor-crypto (Trezor, s.r.o.)
  - secp256k1: Arm mbedTLS (via ESP-IDF)
  - SHA-256/SHA-512: trezor-crypto (Aaron D. Gifford / Pavol Rusnak)
  - AES-256-GCM: ESP-IDF mbedtls
- **No custom RNG.** Random number generation uses Espressif's
  hardware RNG via `esp_fill_random()`.

### Storage Restrictions

The firmware enforces strict rules about what may be stored in NVS:

**Allowed NVS keys:**
- `wallet/state` — wallet lifecycle state (not secret)
- `wallet/pin_hash` — hashed PIN (not the PIN itself)
- `wallet/enc_mnemonic` — encrypted mnemonic (AES-256-GCM)
- `wallet/contacts` — address book (public data only)
- `wallet/retry_count` — PIN lockout counter
- `wallet/lock_until` — PIN lockout timestamp
- `wallet/profile_name` — user-visible wallet label
- `wallet/assets` — cached public balance data

**Forbidden in NVS (enforced by code review):**
- Plaintext mnemonic
- Seed material
- Master node or chain code
- Private keys
- Signed transactions
- PIN in plaintext

### Logging Restrictions

Firmware serial logs must never contain:
- Mnemonic words or seed phrases
- Private keys or chain codes
- PINs or PIN hashes
- Wallet addresses (in production builds)
- Signed transaction data

## Scope

The following are within scope for security reports:

- Private key exposure through any vector (serial, QR, memory dump,
  NVS readout, side channel)
- Seed phrase leakage in logs, QR codes, or display artifacts
- PIN bypass or brute-force vulnerabilities
- Encrypted storage weaknesses (AES-256-GCM implementation flaws)
- Memory zeroization failures (sensitive data remaining in RAM)
- Unauthorized firmware modification (missing secure boot)
- Transaction tampering (modified amounts, addresses, or recipients
  between QR scan and signing)
- QR code injection or parsing vulnerabilities
- Touch input injection or screen spoofing
- Any path that exposes secret material to an online device

## Out of Scope

- Vulnerabilities in the ESP-IDF framework itself (report to Espressif)
- Vulnerabilities in LVGL (report to LVGL)
- Vulnerabilities in trezor-crypto (report to Trezor)
- Vulnerabilities in mbedTLS (report to Arm)
- Physical attacks requiring hardware disassembly or specialized
  equipment (laser fault injection, power analysis, decapping)
- Social engineering attacks
- Supply chain attacks on the Waveshare board hardware

## Responsible Disclosure

If you discover a security vulnerability in ColdWalletESP, please
report it responsibly:

1. **Do NOT open a public GitHub issue** for security vulnerabilities.
2. **Report via [GitHub Security Advisories](../../security/advisories/new)**
   (preferred until a dedicated security email is established)
3. **Include:**
   - Description of the vulnerability
   - Steps to reproduce
   - Potential impact assessment
   - Suggested fix (if available)
4. **Response timeline:**
   - Acknowledgment within 48 hours
   - Initial assessment within 7 days
   - Fix or mitigation within 30 days (for confirmed vulnerabilities)
5. **Disclosure:** Please allow a reasonable period for a fix to be
   developed before public disclosure. We commit to crediting
   reporters in release notes (unless anonymity is requested).

## Security Audit Status

**This project has NOT undergone an independent security audit.**

The cryptographic implementation relies on audited third-party
libraries (trezor-crypto, mbedTLS), but the integration layer —
including seed storage, PIN management, memory zeroization, and
transaction signing — has not been independently reviewed.

Users should treat this software as experimental until a formal
security audit has been completed and published.

## Cryptographic Restrictions

The following cryptographic libraries and algorithms are explicitly
allowed:

- BIP39 (mnemonic generation and seed derivation)
- BIP32 (hierarchical deterministic key derivation)
- BIP44 (multi-account hierarchy)
- secp256k1 (elliptic curve for Bitcoin and Ethereum signing)
- AES-256-GCM (seed encryption at rest)
- SHA-256, SHA-512 (hashing)
- HMAC-SHA512 (key derivation)
- PBKDF2-SHA512 (PIN-to-key derivation)
- Keccak-256 (Ethereum address derivation)

The following are explicitly forbidden:

- Home-grown or custom cryptographic algorithms
- Custom random number generators (must use hardware RNG)
- Custom encryption schemes (must use AES-256-GCM)
- Deprecated algorithms (SHA-1, MD5, DES, RSA < 2048)

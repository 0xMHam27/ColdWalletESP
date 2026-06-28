# ColdWalletESP Roadmap

This document describes the development plan for ColdWalletESP.
For the current project status, see [PROJECT_STATUS.md](PROJECT_STATUS.md).
For the technical architecture, see [ARCHITECTURE.md](ARCHITECTURE.md).

---

## Project Vision

ColdWalletESP aims to be a fully open-source, air-gapped hardware
cryptocurrency wallet that anyone can build, audit, and extend. The
project prioritizes security and transparency over feature count,
and validates every change on real hardware before release.

The long-term goal is a production-grade cold wallet that rivals
commercial devices in usability while remaining fully auditable
and reproducible from source.

---

## Current Release Status

**Current Phase:** 5.6 — Receive Screen Validation (LOCKED)

All phases through 5.6 have been hardware-validated on the Waveshare
ESP32-S3 Touch LCD 4.3 board. The next active phase is 5.7 (QR Polish).

| Phase | Name | Status |
|-------|------|--------|
| 4.x | Wallet Onboarding | **LOCKED** |
| 5.0 | Seed Storage | **LOCKED** |
| 5.1 | BIP39 Integration | **LOCKED** |
| 5.2 | Dashboard | **LOCKED** |
| 5.3 | Send Screen | **LOCKED** |
| 5.4 | Transaction Signing | **LOCKED** |
| 5.5 | Signed TX QR | **LOCKED** |
| 5.6 | Receive Screen | **LOCKED** |
| 5.7 | QR Polish | **NEXT** |

See [PROJECT_STATUS.md](PROJECT_STATUS.md) for detailed validation results
and lock rules.

---

## Version Roadmap

### v0.1.x — Foundation (Current)

The v0.1.x series establishes the core wallet functionality on a
single hardware target. All features in this series are implemented
and hardware-validated.

**Scope:**
- ESP32-S3 firmware with LVGL v8.4 UI
- Desktop simulator with LVGL v9.2 + SDL2
- BIP39 12-word mnemonic generation and restore
- BIP32/BIP44 hierarchical deterministic key derivation
- AES-256-GCM encrypted seed storage in NVS
- 6-digit PIN with brute-force wipe
- BNB Smart Chain address derivation and receive screen
- BNB transaction signing (Keccak-256 + secp256k1)
- Signed transaction QR display
- Dashboard, send, receive, settings, security screens
- Address book and multi-account support
- Auto-lock and session wipe

**Status:** Phase 5.6 LOCKED. All features hardware-validated.

**Remaining in v0.1.x:**
- Phase 5.7: QR Polish — improved QR rendering and scanning reliability

### v0.2.x — Transaction Polish

The v0.2.x series focuses on completing the transaction signing
workflow and improving the QR-based communication between the
device and companion apps.

**Scope:**
- QR scanner input (camera-based or USB host)
- Signed transaction verification (recover sender, display on screen)
- Transaction history with status tracking
- Improved QR encoding density and error correction
- Companion app integration documentation
- Address validation before signing

**Status:** Planned. Phase 6 (Transaction Signing Polish) maps to this series.

### v0.3.x — Multi-Chain

The v0.3.x series extends the wallet to support additional chains
and token standards on the existing EVM infrastructure.

**Scope:**
- USDT BEP20 token transactions (ERC-20 contract calls)
- USDC BEP20 token transactions
- Token balance display and caching
- ERC-20 ABI encoding for transfer operations
- Token contract address resolution

**Status:** Planned. Phases 7-8 map to this series.

### v0.4.x — Bitcoin Native

The v0.4.x series adds native Bitcoin transaction signing, which
requires a different cryptographic path from the EVM/BNB implementation.

**Scope:**
- Bitcoin P2WPKH (SegWit) transaction construction
- BIP143 transaction serialization
- SHA-256d double hashing (replacing Keccak-256 for BTC)
- P2WPKH scriptPubKey and witness construction
- Bitcoin-specific QR encoding format
- Fee estimation for Bitcoin transactions

**Status:** Planned. Phase 8 maps to this series.

**Dependencies:**
- Requires extending `signer.c` or introducing `btc_signer.c`
- See [ARCHITECTURE.md](ARCHITECTURE.md) Section 9.2 for technical details

### v0.5.x — Production Hardening

The v0.5.x series prepares the wallet for production use by
addressing security, reliability, and deployment concerns.

**Scope:**
- Secure boot configuration (signed firmware)
- SD card-based firmware updates with signature verification
- Partition table changes for update rollback protection
- NVS encryption at rest
- Watchdog timer integration
- Power management and battery optimization
- Extended self-test suite

**Status:** Planned.

### v1.0.0 — First Stable Release

The v1.0.0 release represents a production-ready, independently
audited hardware wallet.

**Scope:**
- All features from v0.1.x through v0.5.x
- Independent security audit completed and published
- Full test coverage for cryptographic operations
- Hardware compatibility verified on multiple board revisions
- Companion web app for unsigned transaction construction
- User documentation and setup guide
- Contribution guidelines and governance model

**Status:** Long-term goal. No timeline committed.

---

## Completed Milestones

The following major milestones have been achieved and locked:

**Phase 4.x — Wallet Onboarding**
- Welcome screen with create/restore wallet flow
- Mnemonic generation and seed confirmation
- PIN creation during onboarding
- Wallet state persistence in NVS

**Phase 5.0 — Seed Storage**
- AES-256-GCM encrypted mnemonic storage
- PBKDF2-SHA512 key derivation
- Secure memory zeroization after operations

**Phase 5.1 — BIP39 Integration**
- trezor-crypto integration for BIP39/BIP32
- 12-word mnemonic generation from hardware RNG
- HD key derivation (BIP44 paths)
- Ethereum address derivation (Keccak-256)

**Phase 5.2 — Dashboard**
- Portfolio view with wallet card and balance
- Action buttons (Send, Receive, Settings)
- Bottom navigation bar
- Multi-account switching (BNB/BTC)

**Phase 5.3 — Send Screen**
- Transaction form (recipient, amount, nonce, gas)
- Address book integration
- Fee and total calculation

**Phase 5.4 — Transaction Signing**
- RLP encoding for Ethereum transactions
- Keccak-256 transaction hashing
- secp256k1 ECDSA signing via mbedTLS
- Sender address recovery and verification

**Phase 5.5 — Signed TX QR**
- Signed transaction QR code display
- Raw transaction hex view
- Transaction context management

**Phase 5.6 — Receive Screen**
- Wallet address QR code display
- Address copy to buffer
- Hardware-validated on two wallet instances

---

## Planned Features

### Short-Term (Next 1-2 Phases)

| Feature | Phase | Description |
|---------|-------|-------------|
| QR Polish | 5.7 | Improved QR rendering, error correction, scanning reliability |
| Transaction verification | 6 | Recover sender from signed TX, display confirmation on screen |
| QR scanner input | 6 | Camera or USB host for reading QR codes into the device |

### Medium-Term (3-6 Phases)

| Feature | Phase | Description |
|---------|-------|-------------|
| USDT BEP20 | 7 | Tether token send/receive via ERC-20 contract calls |
| USDC BEP20 | 7 | USD Coin token send/receive |
| Bitcoin signing | 8 | Native BTC P2WPKH transaction signing |
| Transaction history | — | On-device transaction log with status |
| Companion app docs | — | Integration guide for desktop/mobile companion apps |

### Long-Term (Future Versions)

| Feature | Version | Description |
|---------|---------|-------------|
| Secure boot | v0.5.x | Signed firmware, rollback protection |
| SD card updates | v0.5.x | Firmware updates via SD card with signature verification |
| NVS encryption | v0.5.x | Encrypt NVS partition at rest |
| Battery optimization | v0.5.x | Deep sleep, wake-on-touch |
| Companion web app | v1.0.0 | Browser-based unsigned transaction builder |
| Security audit | v1.0.0 | Independent third-party audit of crypto integration |
| Multi-device support | v1.0.0 | Support for additional ESP32-S3 boards with displays |

---

## Design Principles

These principles guide every development decision. They are not
negotiable and do not change between versions.

### Security Takes Priority Over Feature Count

A smaller, well-validated feature set is always preferred over a
larger, less-tested one. If a feature cannot be implemented without
compromising the security model, it will not be shipped. Features
that increase the attack surface require explicit justification
before development begins.

### Every New Feature Must Be Validated on Real Hardware

The desktop simulator is used for rapid UI development and iteration.
However, no feature is considered complete until it has been validated
on the actual Waveshare ESP32-S3 Touch LCD 4.3 hardware. Simulator
behavior does not guarantee hardware behavior — timing, memory
constraints, touch responsiveness, and display rendering differ
between targets.

Phases are locked after hardware validation. See
[PROJECT_STATUS.md](PROJECT_STATUS.md) for lock rules.

### Cryptographic Changes Require Careful Review

All cryptographic operations use audited libraries (trezor-crypto,
mbedTLS). No custom cryptography is implemented. Any change to
the cryptographic layer — including key derivation paths, encryption
parameters, signing logic, or random number generation — requires:

1. Explicit review of the change against the threat model
2. Verification against known test vectors
3. Hardware validation of the complete signing flow
4. Update to [SECURITY.md](SECURITY.md) if the security model changes

See [SECURITY.md](SECURITY.md) for the full cryptographic restrictions.

### Open-Source Transparency Is a Core Goal

Every line of code that handles secrets is open for inspection.
The project does not use closed-source binaries, proprietary
libraries, or obfuscated code. Contributors should be able to
understand the complete path from entropy generation to transaction
signing by reading the source.

This principle extends to the development process: phase validation
results are documented, locked phases are frozen, and the roadmap
is public.

---

## Contributing

The roadmap is a living document. Contributions that align with the
planned phases are welcome. See [README.md](README.md) for the
contribution workflow.

To propose a new feature or phase:
1. Open a GitHub issue describing the feature and its security implications
2. Discuss the impact on the existing architecture
3. Wait for maintainer approval before starting implementation

Security-relevant proposals should be discussed privately first.
See [SECURITY.md](SECURITY.md) for the disclosure process.

---

*Last updated: 2026-06-28. This document reflects the project state
at Phase 5.6 (LOCKED).*

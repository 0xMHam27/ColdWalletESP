# Security Rules

## Seed Phrase

- Jangan pernah print mnemonic ke serial log.
- Jangan pernah simpan mnemonic plaintext.

## Private Key

- Jangan pernah print private key.
- Jangan pernah expose private key ke UI debug.

## Connectivity

- WiFi Disabled
- Bluetooth Disabled

## Storage

- Gunakan encrypted storage.
- Jangan simpan secret dalam plaintext.

Allowed NVS keys:

- wallet/state
- wallet/pin_hash
- wallet/enc_mnemonic
- wallet/contacts
- wallet/retry_count
- wallet/lock_until
- wallet/profile_name
- wallet/assets

Notes:

- wallet/retry_count and wallet/lock_until are PIN lockout metadata.
- wallet/contacts is address book data and must not contain secret material.
- wallet/state is wallet lifecycle state only.
- wallet/profile_name is user-visible wallet label text and is not secret.
- wallet/assets is cached public balance data and must not contain secret material.

Forbidden NVS values:

- plaintext mnemonic
- seed
- master_node
- private_key
- chain_code
- signed_tx

## Logs

- ESP32 firmware logs must not contain mnemonic, seed, private, chain, signed_tx, pin, or address.
- Simulator logs are not part of ESP32 firmware serial output; simulator-only diagnostics with these UI route words are excluded from firmware audit scope.

## Memory

- Zeroize sensitive buffer setelah digunakan.
- Hindari copy data secret yang tidak perlu.

## Crypto

Allowed:

- BIP39
- BIP32
- BIP44
- secp256k1

Forbidden:

- Home-made crypto
- Custom RNG
- Custom encryption

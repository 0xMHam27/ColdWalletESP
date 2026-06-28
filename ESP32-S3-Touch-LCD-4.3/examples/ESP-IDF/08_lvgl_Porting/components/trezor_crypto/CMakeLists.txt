idf_component_register(
    SRCS
        "src/bip39.c"
        "src/bip39_english.c"
        "src/hmac.c"
        "src/pbkdf2.c"
        "src/sha2.c"
        "src/memzero.c"
        "src/trezor_bip32.c"
    INCLUDE_DIRS "src"
    REQUIRES mbedtls
)

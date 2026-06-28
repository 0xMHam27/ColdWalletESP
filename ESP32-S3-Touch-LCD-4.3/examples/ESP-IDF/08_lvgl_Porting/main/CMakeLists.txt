idf_component_register(
    SRCS "waveshare_rgb_lcd_port.c" "main.c" "lvgl_port.c" "auto_lock.c" "session_wipe.c" "lock_screen.c" "splash.c" "welcome_screen.c" "loader_screen.c" "recovery_phrase_screen.c" "seed_confirm_screen.c" "restore_wallet_screen.c" "onboarding_context.c" "pin.c" "dashboard.c" "history_screen.c" "tx_history.c" "entropy_test.c" "passphrase_screen.c" "session_wipe_settings_screen.c" "edit_wallet_name_screen.c" "select_account_modal.c" "switch_account_loader.c" "assets_screen.c" "device_screen.c" "send_screen.c" "review_transaction_screen.c" "confirmation_screen.c" "signing_screen.c" "signed_tx_qr_screen.c" "raw_tx_screen.c" "address_book_screen.c" "add_address_screen.c" "edit_address_screen.c" "receive_screen.c" "settings_screen.c" "security_screen.c" "display_screen.c" "reset_wallet_screen.c" "wallet/wallet_core.c" "wallet/entropy.c" "wallet/bip39.c" "wallet/seed.c" "wallet/passphrase.c" "wallet/bip32.c" "wallet/eth_address.c" "wallet/address_context.c" "wallet/seed_storage.c" "wallet/pin_manager.c" "wallet/wallet_state.c" "wallet/wallet_profile.c" "wallet/asset_cache.c" "wallet/account_manager.c" "wallet/security_utils.c" "wallet/transaction.c" "wallet/rlp.c" "wallet/signer.c" "wallet/signed_tx.c" "wallet/tx_context.c" "wallet/address_book.c"
    INCLUDE_DIRS "."
    REQUIRES trezor_crypto nvs_flash esp_system mbedtls)

target_compile_definitions(${COMPONENT_LIB} PRIVATE DEBUG_TX_VERIFY)

idf_component_get_property(lvgl_lib lvgl__lvgl COMPONENT_LIB)
target_compile_options(${lvgl_lib} PRIVATE -Wno-format)

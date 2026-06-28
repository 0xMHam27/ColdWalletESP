#include "address_book.h"

#include <stddef.h>
#include <string.h>

#include "nvs.h"

#define ADDRESS_BOOK_NVS_NAMESPACE "wallet"
#define ADDRESS_BOOK_NVS_KEY "contacts"
#define ADDRESS_BOOK_NAME_LEN 32
#define ADDRESS_BOOK_ADDRESS_LEN 43

typedef struct
{
    uint8_t count;
    contact_t contacts[MAX_CONTACTS];
} address_book_store_t;

static address_book_store_t s_address_book;

static bool is_valid_address(const char *address)
{
    return address != NULL &&
           address[0] == '0' &&
           address[1] == 'x' &&
           strnlen(address, ADDRESS_BOOK_ADDRESS_LEN) < ADDRESS_BOOK_ADDRESS_LEN;
}

static bool is_valid_name(const char *name)
{
    if (name == NULL || name[0] == '\0') {
        return false;
    }

    return strnlen(name, ADDRESS_BOOK_NAME_LEN) < ADDRESS_BOOK_NAME_LEN;
}

static bool store_is_valid(const address_book_store_t *store)
{
    if (store == NULL || store->count > MAX_CONTACTS) {
        return false;
    }

    for (uint8_t i = 0; i < store->count; i++) {
        if (!is_valid_name(store->contacts[i].name) ||
            !is_valid_address(store->contacts[i].address)) {
            return false;
        }
    }

    return true;
}

bool address_book_init(void)
{
    return address_book_load();
}

bool address_book_add(const char *name, const char *address)
{
    contact_t *contact = NULL;

    if (!is_valid_name(name) || !is_valid_address(address) ||
        s_address_book.count >= MAX_CONTACTS) {
        return false;
    }

    contact = &s_address_book.contacts[s_address_book.count];
    memset(contact, 0, sizeof(*contact));
    memcpy(contact->name, name, strlen(name) + 1);
    memcpy(contact->address, address, strlen(address) + 1);
    contact->favorite = false;
    s_address_book.count++;

    return true;
}

bool address_book_update(uint8_t idx, const char *name, const char *address, bool favorite)
{
    contact_t *contact = NULL;

    if (idx >= s_address_book.count ||
        !is_valid_name(name) ||
        !is_valid_address(address)) {
        return false;
    }

    contact = &s_address_book.contacts[idx];
    memset(contact, 0, sizeof(*contact));
    memcpy(contact->name, name, strlen(name) + 1);
    memcpy(contact->address, address, strlen(address) + 1);
    contact->favorite = favorite;
    return true;
}

bool address_book_remove(uint8_t idx)
{
    if (idx >= s_address_book.count) {
        return false;
    }

    for (uint8_t i = idx; i + 1 < s_address_book.count; i++) {
        s_address_book.contacts[i] = s_address_book.contacts[i + 1];
    }

    s_address_book.count--;
    memset(&s_address_book.contacts[s_address_book.count], 0, sizeof(contact_t));
    return true;
}

bool address_book_get(uint8_t idx, contact_t *out)
{
    if (out == NULL || idx >= s_address_book.count) {
        return false;
    }

    *out = s_address_book.contacts[idx];
    return true;
}

bool address_book_set_favorite(uint8_t idx)
{
    if (idx >= s_address_book.count) {
        return false;
    }

    s_address_book.contacts[idx].favorite = true;
    return true;
}

uint8_t address_book_count(void)
{
    return s_address_book.count;
}

bool address_book_save(void)
{
    nvs_handle_t handle;
    esp_err_t err = nvs_open(ADDRESS_BOOK_NVS_NAMESPACE, NVS_READWRITE, &handle);

    if (err != ESP_OK) {
        return false;
    }

    err = nvs_set_blob(handle, ADDRESS_BOOK_NVS_KEY,
                       &s_address_book, sizeof(s_address_book));
    if (err == ESP_OK) {
        err = nvs_commit(handle);
    }

    nvs_close(handle);
    return err == ESP_OK;
}

bool address_book_load(void)
{
    nvs_handle_t handle;
    address_book_store_t loaded;
    size_t len = sizeof(loaded);
    esp_err_t err = nvs_open(ADDRESS_BOOK_NVS_NAMESPACE, NVS_READONLY, &handle);

    if (err == ESP_ERR_NVS_NOT_FOUND) {
        address_book_clear();
        return true;
    }
    if (err != ESP_OK) {
        address_book_clear();
        return false;
    }

    memset(&loaded, 0, sizeof(loaded));
    err = nvs_get_blob(handle, ADDRESS_BOOK_NVS_KEY, &loaded, &len);
    nvs_close(handle);

    if (err == ESP_ERR_NVS_NOT_FOUND) {
        address_book_clear();
        return true;
    }
    if (err != ESP_OK || len != sizeof(loaded) || !store_is_valid(&loaded)) {
        address_book_clear();
        return false;
    }

    s_address_book = loaded;
    return true;
}

void address_book_clear(void)
{
    memset(&s_address_book, 0, sizeof(s_address_book));
}

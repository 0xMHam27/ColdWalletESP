#pragma once

#include <stdbool.h>
#include <stdint.h>

#define MAX_CONTACTS 10

typedef struct
{
    char name[32];
    char address[43];
    bool favorite;
} contact_t;

bool address_book_init(void);
bool address_book_add(const char *name, const char *address);
bool address_book_update(uint8_t idx, const char *name, const char *address, bool favorite);
bool address_book_remove(uint8_t idx);
bool address_book_get(uint8_t idx, contact_t *out);
bool address_book_set_favorite(uint8_t idx);
uint8_t address_book_count(void);
bool address_book_save(void);
bool address_book_load(void);
void address_book_clear(void);

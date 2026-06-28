#include "signing_screen.h"

#include "icon_secure.h"
#include "signed_tx_qr_screen.h"

#define COLOR_SCREEN_BG     lv_color_hex(0x0A0A0A)
#define COLOR_CARD_BG       lv_color_hex(0x1E1E1E)
#define COLOR_CARD_BORDER   lv_color_hex(0x2A2A2A)
#define COLOR_TEXT          lv_color_hex(0xFFFFFF)
#define COLOR_TEXT_DIM      lv_color_hex(0xA0A0A0)
#define COLOR_BITCOIN       lv_color_hex(0xF7931A)

#define SCREEN_W            800
#define SCREEN_H            480
#define LOCK_RING_SIZE      92

void signing_screen_create(void)
{
    signed_tx_qr_screen_create();
}

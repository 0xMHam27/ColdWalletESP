#include "lvgl/lvgl.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#define SCREEN_W 800
#define SCREEN_H 480
#define CARD_W 340
#define CARD_H 62
#define CARD_X 24
#define CARD_Y 24
#define PAD_L 10
#define PAD_R 10
#define PAD_T 6
#define PAD_B 6
#define LINE1_Y 6
#define LINE2_Y 24
#define LINE3_Y 42

static bool flush_done;

static void preview_flush_cb(lv_display_t * disp, const lv_area_t * area, uint8_t * px_map)
{
    LV_UNUSED(area);
    LV_UNUSED(px_map);
    flush_done = true;
    lv_display_flush_ready(disp);
}

static void write_snapshot_ppm(lv_obj_t * obj, const char * path)
{
    lv_draw_buf_t * snapshot = lv_snapshot_take(obj, LV_COLOR_FORMAT_ARGB8888);
    if(snapshot == NULL) {
        return;
    }

    FILE * fp = fopen(path, "wb");
    if(fp != NULL) {
        uint32_t w = snapshot->header.w;
        uint32_t h = snapshot->header.h;
        uint32_t stride = snapshot->header.stride;
        fprintf(fp, "P6\n%u %u\n255\n", (unsigned)w, (unsigned)h);
        for(uint32_t y = 0; y < h; y++) {
            const uint8_t * row = snapshot->data + y * stride;
            for(uint32_t x = 0; x < w; x++) {
                const uint8_t * px = row + x * 4U;
                uint8_t rgb[3] = { px[2], px[1], px[0] };
                fwrite(rgb, 1, sizeof(rgb), fp);
            }
        }
        fclose(fp);
    }

    lv_draw_buf_destroy(snapshot);
}

static bool line_visible(lv_obj_t * label, lv_obj_t * card)
{
    lv_area_t label_coords;
    lv_area_t card_coords;

    lv_obj_get_coords(label, &label_coords);
    lv_obj_get_coords(card, &card_coords);

    return label_coords.y2 <= card_coords.y2;
}

int main(void)
{
    static uint8_t draw_buf[SCREEN_W * SCREEN_H * 4];

    lv_init();

    lv_display_t * disp = lv_display_create(SCREEN_W, SCREEN_H);
    lv_display_set_flush_cb(disp, preview_flush_cb);
    lv_display_set_buffers(disp, draw_buf, NULL, sizeof(draw_buf),
                           LV_DISPLAY_RENDER_MODE_FULL);
    lv_display_set_default(disp);

    lv_obj_t * scr = lv_obj_create(NULL);
    lv_obj_set_size(scr, SCREEN_W, SCREEN_H);
    lv_obj_set_style_bg_color(scr, lv_color_hex(0x000000), 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(scr, 0, 0);
    lv_obj_set_style_pad_all(scr, 0, 0);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t * card = lv_obj_create(scr);
    lv_obj_set_size(card, CARD_W, CARD_H);
    lv_obj_set_pos(card, CARD_X, CARD_Y);
    lv_obj_set_style_bg_color(card, lv_color_hex(0x1E1E1E), 0);
    lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(card, lv_color_hex(0x2A2A2A), 0);
    lv_obj_set_style_border_width(card, 1, 0);
    lv_obj_set_style_radius(card, 8, 0);
    lv_obj_set_style_pad_left(card, PAD_L, 0);
    lv_obj_set_style_pad_right(card, PAD_R, 0);
    lv_obj_set_style_pad_top(card, PAD_T, 0);
    lv_obj_set_style_pad_bottom(card, PAD_B, 0);
    lv_obj_clear_flag(card, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t * sent = lv_label_create(card);
    lv_label_set_text(sent, LV_SYMBOL_UP " Sent BNB");
    lv_obj_set_style_text_color(sent, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_text_font(sent, &lv_font_montserrat_16, 0);
    lv_obj_set_pos(sent, 0, LINE1_Y - PAD_T);

    lv_obj_t * exported = lv_label_create(card);
    lv_label_set_text(exported, "\xE2\x80\xA2 Exported");
    lv_obj_set_style_text_color(exported, lv_color_hex(0x35D07F), 0);
    lv_obj_set_style_text_font(exported, &lv_font_montserrat_12, 0);
    lv_obj_align(exported, LV_ALIGN_TOP_RIGHT, 0, LINE1_Y - PAD_T);

    lv_obj_t * amount = lv_label_create(card);
    lv_label_set_text(amount, "0.00001000 BNB");
    lv_obj_set_style_text_color(amount, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_text_font(amount, &lv_font_montserrat_14, 0);
    lv_obj_set_pos(amount, 0, LINE2_Y - PAD_T);

    lv_obj_t * address = lv_label_create(card);
    lv_label_set_text(address, "0x20df...7523");
    lv_obj_set_style_text_color(address, lv_color_hex(0xA0A0A0), 0);
    lv_obj_set_style_text_font(address, &lv_font_montserrat_12, 0);
    lv_obj_set_pos(address, 0, LINE3_Y - PAD_T);

    lv_obj_t * nonce = lv_label_create(card);
    lv_label_set_text(nonce, "Nonce 2");
    lv_obj_set_style_text_color(nonce, lv_color_hex(0xA0A0A0), 0);
    lv_obj_set_style_text_font(nonce, &lv_font_montserrat_12, 0);
    lv_obj_align(nonce, LV_ALIGN_TOP_RIGHT, 0, LINE3_Y - PAD_T);

    lv_scr_load(scr);
    lv_obj_update_layout(scr);

    for(int i = 0; i < 4; i++) {
        flush_done = false;
        lv_timer_handler();
        if(flush_done) {
            break;
        }
    }

    write_snapshot_ppm(card, "/tmp/history_card_preview.ppm");

    if(!line_visible(address, card) || !line_visible(nonce, card)) {
        fprintf(stderr, "line3 clipped\n");
        return 2;
    }

    printf("FINAL_HEIGHT=%d\n", CARD_H);
    printf("FINAL_LINE1_Y=%d\n", LINE1_Y);
    printf("FINAL_LINE2_Y=%d\n", LINE2_Y);
    printf("FINAL_LINE3_Y=%d\n", LINE3_Y);
    return 0;
}

/**
 * @file scr_pin.cpp
 * PIN Entry Screen — Phase 3.1A
 *
 * Layout values LOCKED from hardware validation.
 * Success: navigate to Dashboard after 1.2s.
 * Wrong PIN: hide keypad, show error icon + text + countdown line.
 */

#include "scr_pin.h"
#include "scr_dashboard.h"
#include "theme/theme_wallet.h"

#include <cstdio>
#include <cstdint>
#include <cstring>

/* ---- Spec Colors (LOCKED) ---- */
#define COLOR_SCREEN_BG       lv_color_hex(0x0E0E0E)
#define COLOR_BTN_BORDER      lv_color_hex(0x2A2A2A)
#define COLOR_TEXT_SECONDARY  lv_color_hex(0xA0A0A0)
#define COLOR_ERROR           lv_color_hex(0xFF3B30)
#define COLOR_SUCCESS         lv_color_hex(0x22C55E)

/* ---- Logo (LOCKED) ---- */
#define BTC_LOGO_PATH       "A:app/ui/assets/splash/btc_logo_pin.png"
#define LOGO_RENDER_W       22
#define LOGO_RENDER_H       35

/* ---- Error icon ---- */
#define ERROR_ICON_PATH     "A:app/ui/assets/pin/error_icon_pin.png"
#define ERROR_ICON_SIZE     64

/* ---- Success icon ---- */
#define SUCCESS_ICON_PATH   "A:app/ui/assets/pin/success_icon_pin.png"
#define SUCCESS_ICON_SIZE   64

/* ---- Ring (LOCKED) ---- */
#define RING_SIZE           64

/* ---- PIN Dots (LOCKED) ---- */
#define DOT_DIA             14
#define DOT_GAP             16

/* ---- Keypad (LOCKED) ---- */
#define BTN_W               82
#define BTN_H               52
#define BTN_EXT_CLICK       4
#define KEYPAD_ROW_GAP      9
#define KEYPAD_COL_GAP      16

/* ---- Flex spacing (LOCKED) ---- */
#define FLEX_ROW_GAP        12
#define ROOT_Y_OFFSET       0
#define FOOTER_OPA          178
#define BAT_RIGHT           -20
#define BAT_TOP             16

/* ---- Wrong PIN timing ---- */
#define SHAKE_DURATION_MS   300
#define COUNTDOWN_MS        4000
#define FADE_KEYPAD_MS      120
#define FADE_ERROR_MS       150
#define COUNTDOWN_LINE_W    180
#define COUNTDOWN_LINE_H    3

/* ---- Success timing ---- */
#define FADE_SUCCESS_MS     200
#define SUCCESS_TRANSITION_MS 1200

/* ---- Button table ---- */
struct btn_def_t {
    const char* label;
    char value;
};

static const btn_def_t BTN_ROW1[3] = { {"1",'1'}, {"2",'2'}, {"3",'3'} };
static const btn_def_t BTN_ROW2[3] = { {"4",'4'}, {"5",'5'}, {"6",'6'} };
static const btn_def_t BTN_ROW3[3] = { {"7",'7'}, {"8",'8'}, {"9",'9'} };
static const btn_def_t BTN_ROW4[3] = { {"DEL",'D'}, {"0",'0'}, {"OK",'O'} };

/* ---- State ---- */
struct pin_ctx_t {
    lv_obj_t* dots[6];
    lv_obj_t* shake_group;
    lv_obj_t* keypad;
    lv_obj_t* error_area;
    lv_obj_t* error_icon;
    lv_obj_t* error_text;
    lv_obj_t* countdown_line;
    lv_obj_t* success_area;
    lv_timer_t* reset_timer;
    lv_timer_t* transition_timer;
    int pin_length;
    char pin_buffer[7];
};

static pin_ctx_t s_ctx;

/* ============================================================
 * Helper
 * ============================================================ */
static void make_transparent(lv_obj_t* obj)
{
    lv_obj_set_style_bg_opa(obj, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(obj, 0, 0);
    lv_obj_set_style_pad_all(obj, 0, 0);
    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
}

/* ============================================================
 * Dot animation: 100ms scale pop
 * ============================================================ */
static void dot_anim_exec_cb(void* obj, int32_t val)
{
    lv_obj_set_style_transform_scale_x((lv_obj_t*)obj, val, 0);
    lv_obj_set_style_transform_scale_y((lv_obj_t*)obj, val, 0);
}

static void animate_dot(lv_obj_t* dot)
{
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, dot);
    lv_anim_set_values(&a, 204, 256);
    lv_anim_set_time(&a, 100);
    lv_anim_set_exec_cb(&a, dot_anim_exec_cb);
    lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
    lv_anim_start(&a);
}

/* ============================================================
 * Dot visual states
 * ============================================================ */
static void dot_set_filled(int index)
{
    if (index < 0 || index >= 6) return;
    lv_obj_set_style_bg_color(s_ctx.dots[index], THEME_COLOR_BITCOIN, 0);
    animate_dot(s_ctx.dots[index]);
}

static void dot_set_empty(int index)
{
    if (index < 0 || index >= 6) return;
    lv_obj_set_style_bg_color(s_ctx.dots[index], COLOR_SCREEN_BG, 0);
}

static void dots_set_all_error(void)
{
    for (int i = 0; i < 6; i++) {
        lv_obj_set_style_bg_color(s_ctx.dots[i], COLOR_ERROR, 0);
    }
}

static void dots_set_all_empty(void)
{
    for (int i = 0; i < 6; i++) {
        lv_obj_set_style_bg_color(s_ctx.dots[i], COLOR_SCREEN_BG, 0);
    }
}

static void dots_set_all_success(void)
{
    for (int i = 0; i < 6; i++) {
        lv_obj_set_style_bg_color(s_ctx.dots[i], COLOR_SUCCESS, 0);
    }
}

/* ============================================================
 * PIN validation (placeholder — hardcoded "123456")
 * ============================================================ */
static bool is_pin_valid(void)
{
    return (s_ctx.pin_length == 6 && strcmp(s_ctx.pin_buffer, "123456") == 0);
}

/* ============================================================
 * Success state transition
 * ============================================================ */
static void success_transition_cb(lv_timer_t* timer)
{
    LV_UNUSED(timer);
    s_ctx.transition_timer = NULL;
    printf("[NAV] PIN Success -> Dashboard\n");

    lv_obj_t* dashboard = scr_dashboard_create();
    lv_scr_load(dashboard);
}

/* ============================================================
 * Shake animation
 * ============================================================ */
static void shake_exec_cb(void* obj, int32_t progress)
{
    int32_t pos;
    if (progress < 64) {
        pos = -8 * progress / 64;
    } else if (progress < 128) {
        pos = -8 + 16 * (progress - 64) / 64;
    } else if (progress < 192) {
        pos = 8 - 16 * (progress - 128) / 64;
    } else {
        pos = -8 + 8 * (progress - 192) / 64;
    }
    lv_obj_set_x((lv_obj_t*)obj, pos);
}

static void start_shake(void)
{
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, s_ctx.shake_group);
    lv_anim_set_values(&a, 0, 256);
    lv_anim_set_time(&a, SHAKE_DURATION_MS);
    lv_anim_set_exec_cb(&a, shake_exec_cb);
    lv_anim_set_path_cb(&a, lv_anim_path_linear);
    lv_anim_start(&a);
}

/* ============================================================
 * Fade helpers
 * ============================================================ */
static void fade_exec_cb(void* obj, int32_t val)
{
    lv_obj_set_style_opa((lv_obj_t*)obj, val, 0);
}

static void fade_in(lv_obj_t* obj, int duration)
{
    lv_obj_clear_flag(obj, LV_OBJ_FLAG_HIDDEN);
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, obj);
    lv_anim_set_values(&a, LV_OPA_TRANSP, LV_OPA_COVER);
    lv_anim_set_time(&a, duration);
    lv_anim_set_exec_cb(&a, fade_exec_cb);
    lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
    lv_anim_start(&a);
}

static void fade_out(lv_obj_t* obj, int duration)
{
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, obj);
    lv_anim_set_values(&a, LV_OPA_COVER, LV_OPA_TRANSP);
    lv_anim_set_time(&a, duration);
    lv_anim_set_exec_cb(&a, fade_exec_cb);
    lv_anim_set_path_cb(&a, lv_anim_path_ease_in);
    lv_anim_start(&a);
}

/* ============================================================
 * Success state
 * ============================================================ */
static void trigger_success(void)
{
    printf("[PIN] Valid PIN entered\n");
    printf("[PIN] Showing success state\n");
    printf("[PIN] PIN verified\n");

    /* 1. Dots → green */
    dots_set_all_success();

    /* 2. Fade out keypad */
    fade_out(s_ctx.keypad, FADE_KEYPAD_MS);

    /* 3. Fade in success area */
    fade_in(s_ctx.success_area, FADE_SUCCESS_MS);

    /* 4. Auto-transition timer */
    s_ctx.transition_timer = lv_timer_create(success_transition_cb, SUCCESS_TRANSITION_MS, NULL);
    lv_timer_set_repeat_count(s_ctx.transition_timer, 1);
}

/* ============================================================
 * Countdown line animation (140px → 0px over 4s)
 * ============================================================ */
static void countdown_exec_cb(void* obj, int32_t val)
{
    lv_obj_set_width((lv_obj_t*)obj, val);
}

static void start_countdown_line(void)
{
    lv_obj_set_width(s_ctx.countdown_line, COUNTDOWN_LINE_W);
    lv_obj_clear_flag(s_ctx.countdown_line, LV_OBJ_FLAG_HIDDEN);

    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, s_ctx.countdown_line);
    lv_anim_set_values(&a, COUNTDOWN_LINE_W, 0);
    lv_anim_set_time(&a, COUNTDOWN_MS);
    lv_anim_set_exec_cb(&a, countdown_exec_cb);
    lv_anim_set_path_cb(&a, lv_anim_path_linear);
    lv_anim_start(&a);
}

/* ============================================================
 * Wrong PIN State
 * ============================================================ */
static void wrong_pin_reset_cb(lv_timer_t* timer)
{
    LV_UNUSED(timer);

    printf("[PIN] Wrong PIN reset\n");

    /* Hide error UI */
    lv_obj_add_flag(s_ctx.error_area, LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_style_opa(s_ctx.error_area, LV_OPA_COVER, 0);

    /* Reset dots */
    dots_set_all_empty();

    /* Clear buffer */
    s_ctx.pin_length = 0;
    s_ctx.pin_buffer[0] = '\0';

    /* Show keypad */
    lv_obj_clear_flag(s_ctx.keypad, LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_style_opa(s_ctx.keypad, LV_OPA_COVER, 0);
    printf("[PIN] Keypad visible\n");

    s_ctx.reset_timer = NULL;
    printf("[PIN] Ready state\n");
}

static void trigger_wrong_pin(void)
{
    printf("[PIN] Wrong PIN state\n");
    printf("[PIN] Error group Y = %ld\n", (long)lv_obj_get_y(s_ctx.error_area));

    /* 1. Dots → red */
    dots_set_all_error();

    /* 2. Shake animation */
    start_shake();

    /* 3. Fade out keypad */
    fade_out(s_ctx.keypad, FADE_KEYPAD_MS);
    printf("[PIN] Keypad hidden\n");

    /* 4. Fade in error area */
    fade_in(s_ctx.error_area, FADE_ERROR_MS);

    /* 5. Start countdown line */
    start_countdown_line();
    printf("[PIN] Error countdown started: %dms\n", COUNTDOWN_MS);

    /* 6. Auto-reset timer */
    if (s_ctx.reset_timer) {
        lv_timer_del(s_ctx.reset_timer);
    }
    s_ctx.reset_timer = lv_timer_create(wrong_pin_reset_cb, COUNTDOWN_MS, NULL);
    lv_timer_set_repeat_count(s_ctx.reset_timer, 1);
}

/* ============================================================
 * Key callback
 * ============================================================ */
static void on_btn_clicked(lv_event_t* e)
{
    if (lv_event_get_code(e) != LV_EVENT_CLICKED) return;

    lv_obj_t* btn = (lv_obj_t*)lv_event_get_target(e);
    char key = (char)(size_t)lv_obj_get_user_data(btn);

    printf("[KEYPAD] Key pressed: %c\n", key);

    /* Ignore input during Wrong PIN state */
    if (s_ctx.reset_timer != NULL) return;

    if (key == 'D') {
        if (s_ctx.pin_length > 0) {
            s_ctx.pin_length--;
            dot_set_empty(s_ctx.pin_length);
            s_ctx.pin_buffer[s_ctx.pin_length] = '\0';
            printf("[PIN] Delete\n");
            printf("[PIN] Length=%d\n", s_ctx.pin_length);
        }
    } else if (key == 'O') {
        if (s_ctx.pin_length == 6) {
            if (is_pin_valid()) {
                trigger_success();
            } else {
                trigger_wrong_pin();
            }
        }
    } else if (key >= '0' && key <= '9') {
        if (s_ctx.pin_length < 6) {
            dot_set_filled(s_ctx.pin_length);
            s_ctx.pin_buffer[s_ctx.pin_length] = key;
            s_ctx.pin_length++;
            s_ctx.pin_buffer[s_ctx.pin_length] = '\0';
            printf("[PIN] Digit added\n");
            printf("[PIN] Length=%d\n", s_ctx.pin_length);
            if (s_ctx.pin_length == 6) {
                printf("[PIN] Full (6 digits)\n");
            }
        }
    }
}

/* ============================================================
 * Helper: create keypad button
 * ============================================================ */
static void create_btn(lv_obj_t* parent, const btn_def_t* def)
{
    lv_obj_t* btn = lv_button_create(parent);
    lv_obj_set_size(btn, BTN_W, BTN_H);
    lv_obj_set_ext_click_area(btn, BTN_EXT_CLICK);

    lv_obj_set_style_bg_color(btn, THEME_COLOR_SURFACE, 0);
    lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(btn, 8, 0);
    lv_obj_set_style_border_color(btn, COLOR_BTN_BORDER, 0);
    lv_obj_set_style_border_width(btn, 1, 0);
    lv_obj_set_style_shadow_width(btn, 0, 0);

    lv_obj_set_style_bg_color(btn, lv_color_hex(0x2A2A2A), LV_STATE_PRESSED);
    lv_obj_set_style_border_color(btn, lv_color_hex(0x888888), LV_STATE_PRESSED);

    lv_obj_t* lbl = lv_label_create(btn);
    lv_label_set_text(lbl, def->label);
    lv_obj_center(lbl);
    lv_obj_set_style_text_color(lbl, THEME_COLOR_TEXT, 0);
    lv_obj_set_style_text_font(lbl, &lv_font_montserrat_24, 0);

    if (def->value == 'D') {
        lv_obj_set_style_text_color(lbl, THEME_COLOR_BITCOIN, 0);
    }
    if (def->value == 'O') {
        lv_obj_set_style_text_color(lbl, THEME_COLOR_BITCOIN, 0);
        lv_obj_set_style_border_color(btn, THEME_COLOR_BITCOIN, 0);
        lv_obj_set_style_border_width(btn, 2, 0);
    }

    lv_obj_add_event_cb(btn, on_btn_clicked, LV_EVENT_CLICKED, nullptr);
    lv_obj_set_user_data(btn, (void*)(size_t)def->value);
}

/* ============================================================
 * Helper: create keypad row
 * ============================================================ */
static void create_row(lv_obj_t* parent, const btn_def_t btns[3])
{
    lv_obj_t* row = lv_obj_create(parent);
    lv_obj_set_size(row, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    make_transparent(row);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row,
                          LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(row, KEYPAD_COL_GAP, 0);

    for (int i = 0; i < 3; i++) {
        create_btn(row, &btns[i]);
    }
}

/* ============================================================
 * Screen creation
 * ============================================================ */
lv_obj_t* scr_pin_create(void)
{
    s_ctx.pin_length = 0;
    s_ctx.pin_buffer[0] = '\0';
    s_ctx.reset_timer = NULL;
    s_ctx.transition_timer = NULL;

    /* --- Screen --- */
    lv_obj_t* scr = lv_obj_create(nullptr);
    lv_obj_set_size(scr, 800, 480);
    lv_obj_set_style_bg_color(scr, COLOR_SCREEN_BG, 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(scr, 0, 0);
    lv_obj_set_style_border_width(scr, 0, 0);
    lv_obj_remove_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    /* --- Root --- */
    lv_obj_t* root = lv_obj_create(scr);
    lv_obj_set_size(root, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    make_transparent(root);
    lv_obj_align(root, LV_ALIGN_CENTER, 0, ROOT_Y_OFFSET);
    lv_obj_set_flex_flow(root, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(root,
                          LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(root, FLEX_ROW_GAP, 0);

    /* ============================================================
     * SHAKE GROUP: ring, title, subtitle, dots
     * ============================================================ */
    s_ctx.shake_group = lv_obj_create(root);
    lv_obj_set_size(s_ctx.shake_group, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    make_transparent(s_ctx.shake_group);
    lv_obj_set_flex_flow(s_ctx.shake_group, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(s_ctx.shake_group,
                          LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(s_ctx.shake_group, FLEX_ROW_GAP, 0);

    /* --- Ring + Logo --- */
    lv_obj_t* ring = lv_obj_create(s_ctx.shake_group);
    lv_obj_set_size(ring, RING_SIZE, RING_SIZE);
    lv_obj_set_style_bg_opa(ring, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_color(ring, THEME_COLOR_BITCOIN, 0);
    lv_obj_set_style_border_width(ring, 2, 0);
    lv_obj_set_style_radius(ring, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_pad_all(ring, 0, 0);
    lv_obj_remove_flag(ring, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t* logo = lv_image_create(ring);
    lv_image_set_src(logo, BTC_LOGO_PATH);
    lv_obj_set_pos(logo,
                   (RING_SIZE - LOGO_RENDER_W) / 2,
                   (RING_SIZE - LOGO_RENDER_H) / 2);

    /* --- Title --- */
    lv_obj_t* title = lv_label_create(s_ctx.shake_group);
    lv_label_set_text(title, "Enter PIN");
    lv_obj_set_style_text_color(title, THEME_COLOR_TEXT, 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_24, 0);
    lv_obj_set_style_text_align(title, LV_TEXT_ALIGN_CENTER, 0);

    /* --- Subtitle --- */
    lv_obj_t* sub = lv_label_create(s_ctx.shake_group);
    lv_label_set_text(sub, "Enter your 6-digit PIN to unlock");
    lv_obj_set_style_text_color(sub, COLOR_TEXT_SECONDARY, 0);
    lv_obj_set_style_text_font(sub, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_align(sub, LV_TEXT_ALIGN_CENTER, 0);

    /* --- PIN Dots --- */
    lv_obj_t* dots_row = lv_obj_create(s_ctx.shake_group);
    lv_obj_set_size(dots_row, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    make_transparent(dots_row);
    lv_obj_set_flex_flow(dots_row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(dots_row,
                          LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(dots_row, DOT_GAP, 0);

    for (int i = 0; i < 6; i++) {
        s_ctx.dots[i] = lv_obj_create(dots_row);
        lv_obj_set_size(s_ctx.dots[i], DOT_DIA, DOT_DIA);
        lv_obj_set_style_radius(s_ctx.dots[i], LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_bg_color(s_ctx.dots[i], COLOR_SCREEN_BG, 0);
        lv_obj_set_style_bg_opa(s_ctx.dots[i], LV_OPA_COVER, 0);
        lv_obj_set_style_border_color(s_ctx.dots[i], THEME_COLOR_INACTIVE, 0);
        lv_obj_set_style_border_width(s_ctx.dots[i], 2, 0);
        lv_obj_set_style_pad_all(s_ctx.dots[i], 0, 0);
        lv_obj_remove_flag(s_ctx.dots[i], LV_OBJ_FLAG_SCROLLABLE);
    }

    /* ============================================================
     * KEYPAD (hidden during error state)
     * ============================================================ */
    s_ctx.keypad = lv_obj_create(root);
    lv_obj_set_size(s_ctx.keypad, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    make_transparent(s_ctx.keypad);
    lv_obj_set_flex_flow(s_ctx.keypad, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(s_ctx.keypad,
                          LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(s_ctx.keypad, KEYPAD_ROW_GAP, 0);

    create_row(s_ctx.keypad, BTN_ROW1);
    create_row(s_ctx.keypad, BTN_ROW2);
    create_row(s_ctx.keypad, BTN_ROW3);
    create_row(s_ctx.keypad, BTN_ROW4);

    /* ============================================================
     * ERROR GROUP — ABSOLUTE POSITIONING on screen root
     * Positioned at screen center, offset -40px (center of keypad area)
     * Internal flex column for icon → text → line
     * ============================================================ */
    s_ctx.error_area = lv_obj_create(scr);  /* child of SCREEN, not root */
    lv_obj_set_size(s_ctx.error_area, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    make_transparent(s_ctx.error_area);
    lv_obj_set_flex_flow(s_ctx.error_area, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(s_ctx.error_area,
                          LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(s_ctx.error_area, 16, 0);  /* icon→text 16px, text→line ~16px */
    lv_obj_align(s_ctx.error_area, LV_ALIGN_CENTER, 0, 25);  /* moved down 40px */
    lv_obj_add_flag(s_ctx.error_area, LV_OBJ_FLAG_HIDDEN);

    /* Error icon: PNG asset (104×104) */
    s_ctx.error_icon = lv_image_create(s_ctx.error_area);
    lv_image_set_src(s_ctx.error_icon, ERROR_ICON_PATH);
    lv_obj_set_style_margin_top(s_ctx.error_icon, 20, 0);  /* icon shift down 20px */

    /* Error text */
    s_ctx.error_text = lv_label_create(s_ctx.error_area);
    lv_label_set_text(s_ctx.error_text, "Incorrect PIN");
    lv_obj_set_style_text_color(s_ctx.error_text, COLOR_ERROR, 0);
    lv_obj_set_style_text_font(s_ctx.error_text, &lv_font_montserrat_24, 0);
    lv_obj_set_style_text_align(s_ctx.error_text, LV_TEXT_ALIGN_CENTER, 0);

    /* Countdown line (180px → 0px, 4s) */
    s_ctx.countdown_line = lv_obj_create(s_ctx.error_area);
    lv_obj_set_size(s_ctx.countdown_line, COUNTDOWN_LINE_W, COUNTDOWN_LINE_H);
    lv_obj_set_style_bg_color(s_ctx.countdown_line, COLOR_ERROR, 0);
    lv_obj_set_style_bg_opa(s_ctx.countdown_line, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(s_ctx.countdown_line, 1, 0);
    lv_obj_set_style_border_width(s_ctx.countdown_line, 0, 0);
    lv_obj_set_style_pad_all(s_ctx.countdown_line, 0, 0);
    lv_obj_remove_flag(s_ctx.countdown_line, LV_OBJ_FLAG_SCROLLABLE);

    /* ============================================================
     * SUCCESS AREA — ABSOLUTE POSITIONING on screen root
     * Same position as error area
     * ============================================================ */
    s_ctx.success_area = lv_obj_create(scr);  /* child of SCREEN, not root */
    lv_obj_set_size(s_ctx.success_area, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    make_transparent(s_ctx.success_area);
    lv_obj_set_flex_flow(s_ctx.success_area, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(s_ctx.success_area,
                          LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(s_ctx.success_area, 16, 0);  /* icon→text→subtext gaps */
    lv_obj_align(s_ctx.success_area, LV_ALIGN_CENTER, 0, 25);  /* same as error area */
    lv_obj_add_flag(s_ctx.success_area, LV_OBJ_FLAG_HIDDEN);

    /* Success icon: PNG asset (96×96) */
    lv_obj_t* success_icon = lv_image_create(s_ctx.success_area);
    lv_image_set_src(success_icon, SUCCESS_ICON_PATH);

    /* Success text: "PIN Verified" */
    lv_obj_t* success_text = lv_label_create(s_ctx.success_area);
    lv_label_set_text(success_text, "PIN Verified");
    lv_obj_set_style_text_color(success_text, COLOR_SUCCESS, 0);
    lv_obj_set_style_text_font(success_text, &lv_font_montserrat_24, 0);
    lv_obj_set_style_text_align(success_text, LV_TEXT_ALIGN_CENTER, 0);

    /* Success subtext: "Unlocking Wallet..." */
    lv_obj_t* success_subtext = lv_label_create(s_ctx.success_area);
    lv_label_set_text(success_subtext, "Unlocking Wallet...");
    lv_obj_set_style_text_color(success_subtext, COLOR_TEXT_SECONDARY, 0);
    lv_obj_set_style_text_font(success_subtext, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_align(success_subtext, LV_TEXT_ALIGN_CENTER, 0);

    /* ============================================================
     * FOOTER
     * ============================================================ */
    lv_obj_t* footer = lv_label_create(root);
    lv_label_set_text(footer, LV_SYMBOL_EYE_CLOSE "  Offline Secure Mode");
    lv_obj_set_style_text_color(footer, COLOR_TEXT_SECONDARY, 0);
    lv_obj_set_style_text_font(footer, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_align(footer, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_opa(footer, FOOTER_OPA, 0);

    /* ============================================================
     * BATTERY
     * ============================================================ */
    lv_obj_t* bat = lv_label_create(scr);
    lv_label_set_text(bat, LV_SYMBOL_BATTERY_FULL " 85%");
    lv_obj_set_style_text_color(bat, THEME_COLOR_BITCOIN, 0);
    lv_obj_set_style_text_font(bat, &lv_font_montserrat_14, 0);
    lv_obj_align(bat, LV_ALIGN_TOP_RIGHT, BAT_RIGHT, BAT_TOP);

    printf("[PIN] Screen created (Phase 2.3 — PIN Success State).\n");
    printf("[PIN] Success: no navigation.\n");

    return scr;
}

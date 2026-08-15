// Copyright 2022 Cole Smith <cole@boadsource.xyz>
// SPDX-License-Identifier: GPL-2.0-or-later

#include QMK_KEYBOARD_H

enum layers {
    _BASE,
    _FN,
};

const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {

/* BASE
 * ,-----------------------------------------.                    ,-----------------------------------------.
 * | Esc  |   1  |   2  |   3  |   4  |   5  |                    |   6  |   7  |   8  |   9  |   0  |  =   |
 * |------+------+------+------+------+------|                    |------+------+------+------+------+------|
 * | Tab  |   Q  |   W  |   E  |   R  |   T  |                    |   Y  |   U  |   I  |   O  |   P  |  \   |
 * |------+------+------+------+------+------|                    |------+------+------+------+------+------|
 * | MO(1)|   A  |   S  |   D  |   F  |   G  |-------.    ,-------|   H  |   J  |   K  |   L  |   ;  |  '   |
 * |------+------+------+------+------+------|   [   |    |   ]   |------+------+------+------+------+------|
 * |LShift|   Z  |   X  |   C  |   V  |   B  |-------|    |-------|   N  |   M  |   ,  |   .  |   /  |RShift|
 * `-----------------------------------------/       /     \      \-----------------------------------------'
 *                   |LCtrl | LAlt | LGUI | /Space  /       \Enter \  |RGUI  |RAlt  |RCtrl |
 *                   |      |      |      |/       /         \      \ |      |      |      |
 *                   `----------------------------'           '------''--------------------'
 */
 [_BASE] = LAYOUT(
  KC_ESC,  KC_1, KC_2, KC_3, KC_4, KC_5,                          KC_6, KC_7, KC_8,    KC_9,   KC_0,    KC_EQL,
  KC_TAB,  KC_Q, KC_W, KC_E, KC_R, KC_T,                          KC_Y, KC_U, KC_I,    KC_O,   KC_P,    KC_BSLS,
  MO(1),   KC_A, KC_S, KC_D, KC_F, KC_G,                          KC_H, KC_J, KC_K,    KC_L,   KC_SCLN, KC_QUOT,
  KC_LSFT, KC_Z, KC_X, KC_C, KC_V, KC_B, KC_LBRC,        KC_RBRC,  KC_N, KC_M, KC_COMM, KC_DOT, KC_SLSH, KC_RSFT,
                 KC_LCTL, KC_LALT, KC_LGUI,   KC_SPC,    KC_ENT,   KC_RGUI, KC_RALT, KC_RCTL
),

/* FN — hold MO(1)
 * ,-----------------------------------------.                    ,-----------------------------------------.
 * |  F1  |  F2  |  F3  |  F4  |  F5  |  F6  |                    |  F7  |  F8  |  F9  | F10  | F11  | F12  |
 * |------+------+------+------+------+------|                    |------+------+------+------+------+------|
 * |  `   |      |  Up  |      |      |      |                    |      |      |      |      |   -  |      |
 * |------+------+------+------+------+------|                    |------+------+------+------+------+------|
 * |      | Left | Down |Right |      |      |-------.    ,-------|      |      |      |      |      |      |
 * |------+------+------+------+------+------|   [   |    |   ]   |------+------+------+------+------+------|
 * |CapsLk|      |      |      |      |      |-------|    |-------|      |      |      |      |      |      |
 * `-----------------------------------------/       /     \      \-----------------------------------------'
 *                   |LCtrl | LAlt | LGUI |/BackSp /       \      \  |RGUI  | Del  |RCtrl |
 *                   |      |      |      |/       /         \      \ |      |      |      |
 *                   `----------------------------'           '------''--------------------'
 */
 [_FN] = LAYOUT(
  KC_F1,   KC_F2,   KC_F3,   KC_F4,   KC_F5,   KC_F6,                        KC_F7,   KC_F8,   KC_F9,   KC_F10,  KC_F11,  KC_F12,
  KC_GRV,  KC_TRNS, KC_UP,   KC_TRNS, KC_TRNS, KC_TRNS,                      KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_MINS, KC_TRNS,
  KC_TRNS, KC_LEFT, KC_DOWN, KC_RGHT, KC_TRNS, KC_TRNS,                      KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS,
  KC_CAPS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS,   KC_TRNS,  KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS,
                    KC_TRNS, KC_TRNS, KC_TRNS,   KC_BSPC,    KC_TRNS,   KC_TRNS, KC_DEL, KC_TRNS
 ),
};

bool encoder_update_user(uint8_t index, bool clockwise) {
    if (index == 0) {          // left-half encoder
        clockwise ? tap_code(KC_VOLU) : tap_code(KC_VOLD);
    } else if (index == 1) {   // right-half encoder
        clockwise ? tap_code(KC_MPRV) : tap_code(KC_MNXT);
    }
    return false;
}

#ifdef RGB_MATRIX_ENABLE
#    include <lib/lib8tion/lib8tion.h> // sqrt16

// Typing ripple tuning. Coordinates live in g_led_config.point's grid, which
// spans roughly x 0..224 across both halves and y 0..64 top to bottom, so a
// ring travelling ~190 units/sec crosses one half over its lifetime.
#    define RIPPLE_LIFE_MS 600 // how long one ring lives
#    define RIPPLE_SPEED 190   // grid units the radius grows per second
#    define RIPPLE_WIDTH 20    // half-thickness of the ring's soft edge

// Blush pink base, terracotta on FN. Rings brighten toward white rather than
// shifting hue — blush is already r=255, so a hue shift would read as a color
// change rather than a pulse.
static rgb_t layer_wash(void) {
    switch (get_highest_layer(layer_state)) {
        case _FN:
            return (rgb_t){.r = 205, .g = 110, .b = 80};
        default:
            return (rgb_t){.r = 255, .g = 190, .b = 200};
    }
}

// Strongest ring contribution at this point, 0 (untouched) to 255 (white hot).
// g_last_hit_tracker is filled by rgb_matrix_handle_key_event(), whose
// master-only guard is compiled out on RGB_MATRIX_SPLIT boards — so each half
// populates it from its own matrix scan and reacts without any split sync.
// The flip side is that neither half knows about the other's keys, so a ring
// stops at the gap instead of crossing it.
static uint8_t ripple_at(uint8_t x, uint8_t y) {
    uint8_t boost = 0;

    for (uint8_t j = 0; j < g_last_hit_tracker.count; j++) {
        uint16_t tick = g_last_hit_tracker.tick[j];
        if (tick >= RIPPLE_LIFE_MS) continue;

        int16_t dx   = (int16_t)x - (int16_t)g_last_hit_tracker.x[j];
        int16_t dy   = (int16_t)y - (int16_t)g_last_hit_tracker.y[j];
        uint8_t dist = sqrt16((uint16_t)(dx * dx + dy * dy));

        // Ring radius grows with the hit's age; keep only points near it.
        int16_t radius = (int16_t)((tick * RIPPLE_SPEED) / 1000);
        int16_t delta  = (int16_t)dist - radius;
        if (delta < 0) delta = -delta;
        if (delta >= RIPPLE_WIDTH) continue;

        uint8_t edge = 255 - (uint8_t)((delta * 255) / RIPPLE_WIDTH); // soft ring
        uint8_t life = 255 - (uint8_t)((tick * 255) / RIPPLE_LIFE_MS); // fade out
        uint8_t hit  = (uint8_t)(((uint16_t)edge * life) / 255);

        if (hit > boost) boost = hit;
    }

    return boost;
}

// Runs after whichever base effect is active and overwrites every LED, so the
// wash below is the only thing that ever shows. led_min/led_max arrive already
// clamped to this half's slice of the chain, and led_max is exclusive.
bool rgb_matrix_indicators_advanced_user(uint8_t led_min, uint8_t led_max) {
    const rgb_t base = layer_wash();

    for (uint8_t i = led_min; i < led_max; i++) {
        uint8_t boost = ripple_at(g_led_config.point[i].x, g_led_config.point[i].y);

        if (boost == 0) {
            rgb_matrix_set_color(i, base.r, base.g, base.b);
        } else {
            // Interpolate toward white; no clamping needed, each channel only
            // ever closes the gap between itself and 255.
            rgb_matrix_set_color(i, base.r + (uint8_t)(((255 - base.r) * boost) / 255),
                                    base.g + (uint8_t)(((255 - base.g) * boost) / 255),
                                    base.b + (uint8_t)(((255 - base.b) * boost) / 255));
        }
    }

    return false;
}
#endif

#ifdef OLED_ENABLE
// These OLED modules are mounted in portrait, not landscape, on both
// halves in the same orientation — override the board's default landscape
// rotation (lulu.c only flips 0/180) so text actually lands within the
// visible window right-side-up, on either half.
oled_rotation_t oled_init_user(oled_rotation_t rotation) {
    return OLED_ROTATION_270;
}

// Idle behaviour: the CRT readout dissolves into character rain, then the
// panel powers down. last_input_activity_elapsed() covers both halves thanks
// to SPLIT_ACTIVITY_ENABLE, so the two panels change state together.
#    define SCREENSAVER_AFTER_MS 60000UL
#    define SLEEP_AFTER_MS 300000UL

#    define RAIN_STEP_MS 110 // one line of fall per step: 16 lines in ~2s
#    define RAIN_COLS 5      // full character grid width
#    define RAIN_FIRST_COL 1 // col 0 sits under the bezel — leave it empty
#    define RAIN_LINES 16
#    define RAIN_TRAIL 5 // lit cells behind the head before it goes dark

typedef enum { DISP_READOUT, DISP_RAIN, DISP_SLEEP } disp_state_t;

typedef struct {
    int8_t  head;  // current head line; negative while entering from the top
    uint8_t rate;  // steps between advances, so columns fall at mixed speeds
    uint8_t count; // steps since this column last advanced
    char    glyph; // glyph currently drawn at head, redrawn plain as it passes
} rain_col_t;

static rain_col_t rain[RAIN_COLS];

// Cheap xorshift — the rain only needs to look unrepetitive, and the halves
// are free to diverge since neither can see the other's panel.
static uint16_t rain_rng(void) {
    static uint16_t state = 0;
    if (state == 0) state = timer_read() | 1;
    state ^= state << 7;
    state ^= state >> 9;
    state ^= state << 8;
    return state;
}

static void rain_put(uint8_t col, int8_t line, char c, bool invert) {
    if (line < 0 || line >= RAIN_LINES) return;
    oled_set_cursor(col, (uint8_t)line);
    oled_write_char(c, invert);
}

static void rain_reset(void) {
    oled_clear();
    for (uint8_t c = RAIN_FIRST_COL; c < RAIN_COLS; c++) {
        rain[c].head  = -(int8_t)(rain_rng() % RAIN_LINES);
        rain[c].rate  = 1 + (rain_rng() % 3);
        rain[c].count = 0;
        rain[c].glyph = ' ';
    }
}

// Redraw only the three cells that changed per column rather than the whole
// 5x16 grid — the driver flushes dirty regions itself, so this keeps the I2C
// traffic proportional to the animation instead of to the panel.
static void rain_step(void) {
    static const char glyphs[] = "01<>*+=#$%ABKX7";

    for (uint8_t c = RAIN_FIRST_COL; c < RAIN_COLS; c++) {
        rain_col_t *r = &rain[c];

        if (++r->count < r->rate) continue;
        r->count = 0;

        rain_put(c, r->head, r->glyph, false); // old head becomes trail
        r->head++;
        rain_put(c, r->head - RAIN_TRAIL, ' ', false); // tail goes dark

        if (r->head - RAIN_TRAIL >= RAIN_LINES) { // fully off the bottom
            r->head = -(int8_t)(rain_rng() % 8);
            r->rate = 1 + (rain_rng() % 3);
        }

        r->glyph = glyphs[rain_rng() % (sizeof(glyphs) - 1)];
        rain_put(c, r->head, r->glyph, true); // new head, inverted = bright
    }
}

// CRT terminal readout. These panels are 5 chars wide x 16 lines tall once
// rotated (portrait-mounted 128x32 modules) — a vertical stack, not a
// horizontal line. Master shows the active layer with a blinking cursor,
// slave shows a static "booted" panel.
bool oled_task_user(void) {
    static uint16_t cursor_timer = 0;
    static bool     cursor_on    = true;

    static disp_state_t state      = DISP_READOUT;
    static uint16_t     rain_timer = 0;

    uint32_t     idle = last_input_activity_elapsed();
    disp_state_t want = (idle >= SLEEP_AFTER_MS)        ? DISP_SLEEP
                        : (idle >= SCREENSAVER_AFTER_MS) ? DISP_RAIN
                                                         : DISP_READOUT;

    if (want != state) {
        state = want;
        switch (state) {
            case DISP_RAIN:
                oled_on();
                rain_reset();
                rain_timer = timer_read();
                break;
            case DISP_SLEEP:
                oled_clear();
                oled_off();
                break;
            default:
                // OLED_TIMEOUT is 0, so quantum's automatic wake is compiled
                // out — nothing turns the panel back on unless we do it here.
                oled_on();
                oled_clear();
                break;
        }
    }

    // oled_off() only blanks the panel; this hook keeps being called, so the
    // sleep state has to bail out rather than assume rendering has stopped.
    if (state == DISP_SLEEP) return false;

    if (state == DISP_RAIN) {
        if (timer_elapsed(rain_timer) >= RAIN_STEP_MS) {
            rain_timer = timer_read();
            rain_step();
        }
        return false;
    }

    if (is_keyboard_master()) {
        if (timer_elapsed(cursor_timer) > 500) {
            cursor_timer = timer_read();
            cursor_on    = !cursor_on;
        }

        // The leftmost ~6px of this panel's glass is physically hidden by
        // the bezel — column 0 never renders. Every line below leads with
        // a throwaway space so real content starts one column in instead
        // of losing its first character to the hidden edge.
        oled_write_ln_P(PSTR("====="), false);
        oled_write_ln_P(PSTR(""), false);
        switch (get_highest_layer(layer_state)) {
            case _FN:
                oled_write_ln_P(PSTR(" FN  "), false);
                break;
            default:
                oled_write_ln_P(PSTR(" BASE"), false);
                break;
        }
        oled_write_ln_P(cursor_on ? PSTR("    _") : PSTR("     "), false);
        oled_write_ln_P(PSTR(""), false);
        oled_write_ln_P(PSTR("====="), false);
    } else {
        oled_write_ln_P(PSTR("====="), false);
        oled_write_ln_P(PSTR(""), false);
        oled_write_ln_P(PSTR(" SYS "), false);
        oled_write_ln_P(PSTR("  OK "), false);
        oled_write_ln_P(PSTR(""), false);
        oled_write_ln_P(PSTR("====="), false);
    }

    return false;
}
#endif

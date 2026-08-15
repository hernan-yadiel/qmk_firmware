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
// Whole-board solid wash, one color per layer — no border/underglow split.
bool rgb_matrix_indicators_advanced_user(uint8_t led_min, uint8_t led_max) {
    rgb_t color;
    switch (get_highest_layer(layer_state)) {
        case _FN:
            color = (rgb_t){.r = 205, .g = 110, .b = 80};  // terracotta
            break;
        default:
            color = (rgb_t){.r = 255, .g = 190, .b = 200}; // blush pink
            break;
    }

    for (uint8_t i = led_min; i <= led_max; i++) {
        rgb_matrix_set_color(i, color.r, color.g, color.b);
    }

    return true;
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

// CRT terminal readout. These panels are 5 chars wide x 16 lines tall once
// rotated (portrait-mounted 128x32 modules) — a vertical stack, not a
// horizontal line. Master shows the active layer with a blinking cursor,
// slave shows a static "booted" panel.
bool oled_task_user(void) {
    static uint16_t cursor_timer = 0;
    static bool     cursor_on    = true;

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

// Copyright 2022 Cole Smith <cole@boadsource.xyz>
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

// The slave half never sees key processing, so without this its `layer_state`
// stays 0 forever and the per-layer wash in keymap.c only ever recolors the
// half that happens to have USB in it. Not on by default for this board — the
// sync in quantum/split_common/transactions.c is compiled out without it.
#define SPLIT_LAYER_STATE_ENABLE

// Same story for idle time: each half otherwise tracks only its own local key
// activity, so the two OLED screensavers would drift in and out of rain
// independently depending on which half you were typing on.
#define SPLIT_ACTIVITY_ENABLE

// Populates g_last_hit_tracker (8 slots of x/y/tick) that the ripple in
// keymap.c reads. This define alone is enough — it derives
// RGB_MATRIX_KEYREACTIVE_ENABLED without compiling in any of the stock
// reactive animations, none of which we use.
#define RGB_MATRIX_KEYPRESSES

// keymap.c owns OLED blanking (readout -> rain -> off), so the driver's own
// 60s auto-off must stay out of the way. Note this also compiles out the
// automatic oled_on() wake in quantum/keyboard.c — keymap.c calls it itself.
#define OLED_TIMEOUT 0

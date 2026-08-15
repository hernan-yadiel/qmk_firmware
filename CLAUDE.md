# This keyboard: Boardsource Lulu RP2040

Personal split keyboard, migrated from KMK/CircuitPython (Peg) to QMK. This file
records hardware facts and design decisions discovered the hard way — mostly
through physical trial and error with real hardware, not just reading docs —
so they don't need rediscovering.

- Keyboard: `boardsource/lulu/rp2040`
- Keymap: `default_keymap` — the only keymap in active use. Edit
  `keyboards/boardsource/lulu/keymaps/default_keymap/keymap.c`.
- Split, wireless-free, TRRS + USB-C, RP2040 on each half.
- Old KMK/Peg backups for historical reference only, not in this repo:
  `~/new_lulu_bkp` (current-at-migration-time) and `~/.Trash/lulu_bkp` (older).

## Build & flash

```
qmk compile -kb boardsource/lulu/rp2040 -km default_keymap
```
Output: `~/qmk_firmware/boardsource_lulu_rp2040_default_keymap.uf2`. Flash to
**both halves**, always — mixing firmware versions between halves breaks split
communication (matrix data, layer state sync, RGB, everything).

Physical flashing: unplug the half → flip its back slide switch to **Boot** →
plug into USB → drive `RPI-RP2` appears → flip switch back to **Default** →
drag the `.uf2` onto it → it reboots on its own. No `BSPYTHON`-style remount
like the old KMK firmware — a normal power-up is success.

Shortcut: `qmk flash -kb boardsource/lulu/rp2040 -km default_keymap` compiles
and copies to `RPI-RP2` automatically once in bootloader mode.

**Verify before reassembling**: disconnect the TRRS cable, plug one half alone
into USB, confirm it types and RGB is on, *then* reconnect TRRS. Isolates a bad
flash from a bad cable connection before wasting time on the wrong culprit.

**Stale-file trap**: `qmk compile` always writes the same filename, overwriting
in place — but leftover differently-named builds (e.g. one-time handedness
files, see below) can sit in `~/qmk_firmware/` and get grabbed by mistake.
Before trusting a "did my fix not work?" result, check
`stat -f "%Sm" <file>.uf2` against the current time. This cost real debugging
time once already. Delete one-time build artifacts once their job is done.

## Handedness — already fixed, don't re-break this

This board has **no handedness pin**. Without explicit configuration, QMK's
fallback makes `is_keyboard_left()` equal `is_keyboard_master()` — i.e.
whichever half has USB plugged in is treated as *both* master and "left". If
USB ever ends up in the physical right half under that fallback, the entire
keymap mirrors (pressing `A` types `;`, etc.), because matrix data gets
assigned to the wrong side of the `LAYOUT()` array.

Fixed via `EE_HANDS`, permanently, per physical half, stored in that half's own
EEPROM (survives ordinary reflashes). `keymaps/default_keymap/rules.mk` reads a
`HANDEDNESS` make variable and translates it into the right `OPT_DEFS`:

```
qmk compile -kb boardsource/lulu/rp2040 -km default_keymap -e HANDEDNESS=left
qmk compile -kb boardsource/lulu/rp2040 -km default_keymap -e HANDEDNESS=right
```

Each output flashed **once**, to its matching physical half only. This is
already done on the current hardware — do **not** redo it unless a half's
EEPROM gets reset some other way (symptom: mirrored typing returns). Ordinary
keymap edits need no `HANDEDNESS` flag afterward; every build without one just
falls through to plain `-DEE_HANDS`, reading back each half's already-stored
identity.

⚠️ **Never** pass `-e OPT_DEFS=...` directly on the command line — GNU Make
command-line variables override a makefile's `+=`, so it silently replaces
QMK's own internally-computed build flags rather than adding to them (broke
the OLED driver compile once, with an unrelated-looking "implicit declaration
of `oled_write_raw_P`" error). Always go through `-e HANDEDNESS=...` instead.

## RGB Matrix

70 LEDs total, one unified `ws2812` chain per half (35+35,
`RGB_MATRIX_SPLIT`) — the 58 per-key LEDs and 12 underglow LEDs are **not**
separate subsystems on this board, just different `LED_FLAG_*` values on the
same chain (`LED_FLAG_MODIFIER`=1, `LED_FLAG_UNDERGLOW`=2, `LED_FLAG_KEYLIGHT`=4,
confirmed from `quantum/rgb_matrix/rgb_matrix_types.h`). All of
`RGB_MATRIX_ENABLE`, the driver, LED count, and split config come from
`keyboards/boardsource/lulu/info.json`/`rp2040/keyboard.json` — no `rules.mk`/
`config.h` changes needed to enable it.

Current design: **whole-board solid color, one per layer**, replacing the old
KMK setup's static purple/cyan border-accent pattern (which had zero layer
reactivity). Implemented via `rgb_matrix_indicators_advanced_user()` in
`keymap.c` — confirmed from `quantum/rgb_matrix/rgb_matrix.c` that this runs
*after* whichever base effect is active and unconditionally overwrites every
LED's color, so no `RGB_MATRIX_CUSTOM_USER`/forced base effect is needed for a
fully custom static look.

- Base layer: blush pink `rgb(255, 190, 200)` / `#FFBEC8`
- Fn layer: terracotta `rgb(205, 110, 80)` / `#CD6E50`
- Chosen palette constraint (explicit user preference): pastel/light, avoid
  green (matches the case color), avoid blue/purple ("gamer" colors), avoid
  pure saturated yellow.
- No runtime RGB controls (toggle/brightness/effect-cycle) bound anywhere —
  deliberate choice, matches the old KMK setup's near-total lack of controls.

## OLED

Two SSD1306 modules, one per half, both **physically mounted portrait**, not
landscape — this is a real hardware fact, confirmed via photos, not visible
from any config file. QMK's built-in font math still treats them as
128×32 controllers; at `OLED_ROTATION_270` (set in `oled_init_user()`, same
value for both halves — they are **not** mirror-mounted, an early guess that
turned out wrong) the *effective* character grid becomes **5 characters wide,
16 lines tall** (`oled_max_chars()`/`oled_max_lines()` swap under rotation —
see `drivers/oled/oled_driver.c`). Content must be designed for that narrow
vertical grid, not a normal wide line of text.

Second hardware quirk: the bezel physically hides roughly the first 6px
(one character cell) of column 0 on **both** panels — confirmed by photo,
words were losing their first letter (`LAYER`→`AYER`, `BASE`→`ASE`). Every
line written in `oled_task_user()` deliberately leads with a throwaway blank
character so real content starts one column in and nothing meaningful falls
in the hidden zone.

Board-level `keyboards/boardsource/lulu/lulu.c` defines `oled_init_kb()` (only
flips 0/180, doesn't know about the portrait mounting) and `oled_task_kb()`
(calls `oled_task_user()` first; only falls through to the shared
`boardsource/lib/oled.c` default rendering — baked-in layer icons /
Boardsource logo — if the user hook returns `true`). Current `keymap.c`
overrides both `oled_init_user()` and `oled_task_user()`, always returns
`false` from the task hook, so the shared board defaults never render.
**Never edit `boardsource/lib/oled.c`/`.h` or `lulu.c`** — shared across all
Boardsource boards; all customization lives in `keymap.c`.

Current content — "CRT terminal readout" theme (retro-futurist, per explicit
user preference; avoided because no `.bmp` source images survived from the old
Peg setup, so this is original art, not a port):
- Master: `=====` rule, blank, `BASE`/`FN` (leading space), blinking `_`
  cursor row (~500ms via `timer_elapsed`), blank, `=====` rule.
- Slave: `=====`, blank, ` SYS `, `  OK `, blank, `=====` — static.
- OLED goes dark after ~60s of no keypresses (`OLED_TIMEOUT`, QMK default,
  not configured/disabled here) — normal, not a bug.

## Keymap layout

Only **2 layers**: `_BASE` (0) and `_FN` (1, held via `MO(1)`). The old KMK
setup's Layer 2 ("Sym", shift-symbols without touching Shift) was **not**
ported — it was confirmed unreachable in the KMK source too (no key anywhere
was ever bound to `MO(2)`), and ordinary Shift+number already covers
`!@#$%^&*()` etc. on layer 0. Don't reintroduce it without being asked.

`MO(1)` sits at the leftmost home-row position (where the stock QMK example
keymap puts `LCTRL`). Thumb cluster, left to right:
`LCtrl, LAlt, LGUI, Space | Enter, RGUI, RAlt, RCtrl` — this exact order
matters, it was transcribed wrong once during the KMK→QMK port (LAlt/LGUI/LCtrl
scrambled) and caused Ctrl+A to type `å` (macOS Option+A) instead of
"jump to start of line." If touching this section again, diff carefully
against the `LAYOUT()` argument order.

Physical layout: 58 keys total (`info.json`'s `layouts.LAYOUT.layout` gives the
exact `matrix[row,col]` for each `LAYOUT()` argument position, in the same
physical order as the old KMK keymap's flat list — this made the original
port position-for-position mechanical). Board supports 2 rotary encoders per
`info.json`/`keyboard.json`, but **no physical encoders are actually installed
on this unit** — `encoder_update_user()` is still defined (index0=left→
Vol+/Vol-, index1=right→Prev/Next track) in case they get added later, but
currently does nothing observable.

## Known-good state

As of the last session: keymap, RGB, and OLED all confirmed working on real
hardware, USB pluggable into either half (handedness fixed), both halves on
matching firmware. Nothing pending.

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
`keyboards/boardsource/lulu/info.json`/`rp2040/keyboard.json` — enabling it
needs no `rules.mk`/`config.h` changes (the keymap `config.h` that now exists
is for other things, see below).

Current design: **per-layer wash with a typing ripple on top**, replacing the
old KMK setup's static purple/cyan border-accent pattern (which had zero layer
reactivity). Implemented via `rgb_matrix_indicators_advanced_user()` in
`keymap.c` — confirmed from `quantum/rgb_matrix/rgb_matrix.c` that this runs
*after* whichever base effect is active and unconditionally overwrites every
LED's color, so no `RGB_MATRIX_CUSTOM_USER`/forced base effect is needed for a
fully custom look. Its return value is **discarded** by the caller
(`rgb_matrix.c`), so `true` vs `false` there means nothing.

- Base layer: blush pink `rgb(255, 190, 200)` / `#FFBEC8`
- Fn layer: terracotta `rgb(205, 110, 80)` / `#CD6E50`
- Chosen palette constraint (explicit user preference): pastel/light, avoid
  green (matches the case color), avoid blue/purple ("gamer" colors), avoid
  pure saturated yellow.
- No runtime RGB controls (toggle/brightness/effect-cycle) bound anywhere —
  deliberate choice, matches the old KMK setup's near-total lack of controls.

### Typing ripple

Each keypress sends a ring outward from that key, brightening the wash toward
white (never shifting hue — blush is already `r=255`, so a hue shift would read
as a color change instead of a pulse) and fading over 600ms.

Hit data comes from QMK's own `g_last_hit_tracker` (8 slots of x/y/tick-in-ms),
enabled by `#define RGB_MATRIX_KEYPRESSES` alone in the keymap `config.h`. That
one define derives `RGB_MATRIX_KEYREACTIVE_ENABLED` (`rgb_matrix_types.h`)
**without** compiling in any of the stock reactive animations — we use none of
them. The stock `SPLASH`/`TYPING_HEATMAP` effects were deliberately rejected:
they render over a dark background instead of the pastel wash.

⚠️ Ripples are **per half, by design.** `rgb_matrix_handle_key_event()`'s
`if (!is_keyboard_master()) return;` sits inside `#ifndef RGB_MATRIX_SPLIT`, so
on this board it compiles out and *each half tracks its own key events locally*
— which is why reactivity needs no split sync at all. The flip side is that
neither half knows the other's hits, so a ring stops at the gap rather than
crossing it. This looks natural given the physical separation. If cross-half
ripples are ever wanted, the fix is a user RPC broadcasting hit coordinates.

### ⚠️ `SPLIT_LAYER_STATE_ENABLE` — fixed, don't remove it

The layer-state sync in `quantum/split_common/transactions.c` is compiled out
unless `SPLIT_LAYER_STATE_ENABLE` is defined, and it is **not** on by default
for this board. Without it the slave half's `layer_state` stays 0 forever, so
the per-layer wash only recolored the half that happened to have USB in it —
hold `MO(1)` and the other half stayed blush pink. This was a real latent bug
that went unnoticed because it was only ever verified on the master half.
Now defined in the keymap `config.h`. Symptom if it regresses: the two halves
disagree about color while FN is held.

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

`oled_task()` calls `oled_set_cursor(0, 0)` before every `oled_task_kb()`
(`drivers/oled/oled_driver.c`), which is why the readout can just write six
`oled_write_ln_P()` lines in a row without repositioning and not drift down the
16-line panel across calls.

### Idle screensaver

Three states, driven by `last_input_activity_elapsed()`:

- `< 60s` → the CRT readout above.
- `60s – 5min` → **Matrix-style character rain**. Columns 1–4 only (column 0
  stays empty for the same bezel reason as the readout), mixed fall speeds, a
  5-cell trail, head glyph drawn with `invert=true` to read as the bright
  leading character. Only the three changed cells per column are redrawn each
  ~110ms step, so I2C traffic stays proportional to the animation rather than
  to the panel.
- `> 5min` → `oled_off()`.

Two driver gotchas this depends on, both load-bearing:

1. `oled_off()` only blanks the panel — **`oled_task_user()` keeps being
   called**, so the sleep state must early-return rather than assume rendering
   stopped.
2. `OLED_TIMEOUT` is now **0** (keymap `config.h`) so the driver's own 60s
   auto-off stays out of the way. That *also* compiles out the automatic
   `oled_on()` wake in `quantum/keyboard.c`, so `keymap.c` calls `oled_on()`
   itself when returning to the readout. Remove that call and the panel never
   comes back after sleeping.

Both panels change state together because `SPLIT_ACTIVITY_ENABLE` (keymap
`config.h`) syncs activity timestamps to the slave. Without it each half sees
only its own local key activity and the two screensavers drift apart depending
on which half you were typing on.

## Keymap `config.h`

`keymaps/default_keymap/config.h` is new and holds four defines, none of which
are optional — each one is load-bearing for a feature above:

| Define | Why |
|---|---|
| `SPLIT_LAYER_STATE_ENABLE` | slave needs `layer_state` for the wash (bug fix) |
| `SPLIT_ACTIVITY_ENABLE` | slave needs idle time for the screensaver |
| `RGB_MATRIX_KEYPRESSES` | fills `g_last_hit_tracker` for the ripple |
| `OLED_TIMEOUT 0` | `keymap.c` owns OLED blanking |

`rules.mk` was **not** touched — no new QMK features are enabled there.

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

Keymap, RGB, and OLED confirmed working on real hardware, USB pluggable into
either half (handedness fixed), both halves on matching firmware.

⚠️ **Pending hardware verification.** The typing ripple, the idle screensaver,
and the `SPLIT_LAYER_STATE_ENABLE` fix compile clean but have **not** been
flashed or tested on the physical board yet. What to check, in order — item 2
is the one that was silently broken before, and item 4 is where any
master-only assumption will surface:

1. Type on each half → ripples appear on *that* half. Rings stopping at the
   gap is expected, not a defect.
2. Hold `MO(1)` → **both** halves turn terracotta (previously only the USB half
   changed).
3. Idle 60s → both panels rain, in step. Idle 5min → both dark. Tap a key →
   readout returns immediately on both.
4. Move USB to the other half and repeat 1–3.

Also watch for typing latency or dropped keys. There is no custom split RPC in
play, so that would point at the two newly-enabled stock sync transactions
rather than at `keymap.c`.

### Rejected during this design (don't re-propose without being asked)

- **Caps Word** — user prefers Shift+letter and explicitly dropped it.
- **Layer lock + status LED** — explicitly dropped. It was the only state with
  no stock split channel, so dropping it removed the need for a custom user
  RPC entirely. Reintroducing it means reintroducing that transport.

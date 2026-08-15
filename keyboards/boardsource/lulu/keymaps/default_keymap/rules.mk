# Each half's left/right identity is fixed permanently in its own EEPROM
# instead of being inferred from which half currently has USB — this board
# has no handedness pin, and the USB-based fallback silently mirrors the
# whole keymap if USB ends up in the "wrong" half.
#
# One-time only, once per physical half:
#   qmk compile -kb boardsource/lulu/rp2040 -km default_keymap -e HANDEDNESS=left
#   qmk compile -kb boardsource/lulu/rp2040 -km default_keymap -e HANDEDNESS=right
# Ordinary builds after that need no HANDEDNESS flag — each half remembers
# its own handedness in EEPROM across normal reflashes.
ifeq ($(strip $(HANDEDNESS)),left)
    OPT_DEFS += -DEE_HANDS -DINIT_EE_HANDS_LEFT
else ifeq ($(strip $(HANDEDNESS)),right)
    OPT_DEFS += -DEE_HANDS -DINIT_EE_HANDS_RIGHT
else
    OPT_DEFS += -DEE_HANDS
endif

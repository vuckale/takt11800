VIA_ENABLE = yes
SRC += takt_trackball.c takt_buttons.c

# Trackball diagnostics, printed to the QMK console (see readme.md):
#   qmk compile -kb vuckale/takt11800/firmware -km via -e TRACKBALL_DIAG=yes
ifeq ($(strip $(TRACKBALL_DIAG)), yes)
    SRC += takt_diag.c
    CONSOLE_ENABLE = yes
    OPT_DEFS += -DTRACKBALL_DIAG
endif

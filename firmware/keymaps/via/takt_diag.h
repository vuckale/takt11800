// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <stdint.h>

// Optional trackball diagnostics, built only with -e TRACKBALL_DIAG=yes (see
// rules.mk and readme.md). Otherwise these hooks compile to nothing.
#ifdef TRACKBALL_DIAG
void takt_diag_tick(void);
void takt_diag_error(void);
void takt_diag_packet(uint8_t status, int16_t x, int16_t y);
#else
static inline void takt_diag_tick(void) {}
static inline void takt_diag_error(void) {}
static inline void takt_diag_packet(uint8_t status, int16_t x, int16_t y) {}
#endif

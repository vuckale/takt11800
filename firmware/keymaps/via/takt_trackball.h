// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <stdint.h>

#define TAKT_SCROLL_MAX 20
// Pointer speed is stored in half pixels per trackball count: 1 = 0.5x ...
// 15 = 7.5x, bounded by the 4-bit EEPROM field.
#define TAKT_SPEED_MAX 15
#define TAKT_SPEED_DIVISOR 2

// The trackball only reports 4 counts/mm, so at 7x every count is a 7 px jump.
// Slow rolls get a lower gain: a packet of n counts moves at
// (TAKT_ACCEL_BASE + n) eighths of pointer speed, up to full speed. Set 7 to
// turn acceleration off.
#ifndef TAKT_ACCEL_BASE
#    define TAKT_ACCEL_BASE 2
#endif
// Each millisecond, release 1/TAKT_SMOOTH_DIVISOR of the queued motion, so a
// packet becomes a glide across several USB reports instead of one jump.
// Set 1 to send each packet at once.
#ifndef TAKT_SMOOTH_DIVISOR
#    define TAKT_SMOOTH_DIVISOR 4
#endif

enum takt_button {
    TAKT_LEFT  = 1,
    TAKT_RIGHT = 2,
    TAKT_BOTH  = TAKT_LEFT | TAKT_RIGHT,
};

typedef struct {
    uint8_t  speed, scroll_h, scroll_v;
    uint8_t  invert_h, invert_v;
    uint8_t  scroll_button;
    uint16_t left, right, both;
} takt_trackball_config_t;

extern takt_trackball_config_t takt_trackball;

void takt_trackball_task(void);

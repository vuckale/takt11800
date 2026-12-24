// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <stdint.h>

#define TAKT_SCROLL_MAX 20
// Pointer speed is stored in half pixels per trackball count: 1 = 0.5x ...
// 15 = 7.5x, bounded by the 4-bit EEPROM field.
#define TAKT_SPEED_MAX 15
#define TAKT_SPEED_DIVISOR 2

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

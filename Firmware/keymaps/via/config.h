// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

// Seven split/ISO options and three bits for the five bottom rows.
#define VIA_EEPROM_LAYOUT_OPTIONS_SIZE 2

// Fast rolls at divisor 1 can exceed the range of an 8-bit wheel report.
#define WHEEL_EXTENDED_REPORT
#define TAKT_VIA_TRACKBALL

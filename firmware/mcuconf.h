/* Copyright 2021 QMK
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, either version 3 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#pragma once

#include_next <mcuconf.h>

// The PS/2 clock (A0, EXTI line 0) interrupt must read each data bit while the
// clock is low, about 40 us. At the default priority 3 it waits behind the USB
// interrupt (3) and the system timer (2), and a late read corrupts the byte.
#undef STM32_IRQ_EXTI0_1_PRIORITY
#define STM32_IRQ_EXTI0_1_PRIORITY 1

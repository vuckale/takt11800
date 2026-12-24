// SPDX-License-Identifier: GPL-2.0-or-later

#include <stdlib.h>
#include "quantum.h"
#include "atomic_util.h"
#include "mousekey.h"
#include "ps2.h"
#include "ps2_mouse.h"
#include "takt_trackball.h"
#include "takt_diag.h"

// Give the second switch a chance to close without sending a stray click.
// A drag commits immediately on movement. The scroll button waits for release.
#define CHORD_MS 55

static uint8_t                 physical;
static uint8_t                 mouse_buttons;
static uint32_t                first_press;
static bool                    chord, scrolling;
static takt_trackball_config_t gesture;

static void send_mouse(report_mouse_t report) {
    static uint8_t last_buttons;
    // Keep keyboard mouse buttons separate from the two physical switches.
    // Mouse Button 3 on the keyboard remains a hold-to-scroll key.
    report.buttons = mouse_buttons | (mousekey_get_report().buttons & ~MOUSE_BTN3);
    if (report.buttons != last_buttons || report.x || report.y || report.h || report.v) {
        last_buttons = report.buttons;
        host_mouse_send(&report);
    }
}

static void send_action(uint16_t code, bool down) {
    if (code == KC_NO) return;
    if (IS_MOUSEKEY_BUTTON(code)) {
        uint8_t mask = MOUSE_BTN_MASK(code - MS_BTN1);
        if (down)
            mouse_buttons |= mask;
        else
            mouse_buttons &= ~mask;
        send_mouse((report_mouse_t){0});
    } else if (down) {
        register_code16(code);
    } else {
        unregister_code16(code);
    }
}

static void update_buttons(uint8_t buttons, bool moving) {
    static uint8_t held;
    if (!physical && !buttons) return;
    if (!physical && buttons) {
        // Finish a press using the mappings it started with, even across a
        // live VIA remap or reset.
        gesture     = takt_trackball;
        first_press = timer_read32();
    }
    bool can_chord = gesture.both != KC_NO && !held && !scrolling && timer_elapsed32(first_press) < CHORD_MS;
    if (!chord && buttons == TAKT_BOTH && can_chord) {
        chord = true;
        held  = TAKT_BOTH;
        send_action(gesture.both, true);
    }
    if (chord) {
        // Release the combined action once, then swallow both release edges.
        if (held && buttons != TAKT_BOTH) {
            send_action(gesture.both, false);
            held = 0;
        }
        if (!buttons) chord = false;
    } else {
        for (uint8_t bit = TAKT_LEFT; bit <= TAKT_RIGHT; bit <<= 1) {
            uint16_t code             = bit == TAKT_LEFT ? gesture.left : gesture.right;
            bool     scroll_button    = bit == gesture.scroll_button;
            bool     same_action_held = gesture.left == gesture.right && (held & ~bit);
            if ((physical & bit) && !(buttons & bit)) {
                if (scroll_button && scrolling) {
                    scrolling = false;
                } else if (!same_action_held) {
                    // A quick tap can end before the chord window closes.
                    if (!(held & bit)) send_action(code, true);
                    send_action(code, false);
                }
                held &= ~bit;
            } else if ((buttons & bit) && !(held & bit)) {
                if (scroll_button) {
                    if (moving) scrolling = true;
                } else if (moving || !can_chord) {
                    if (!same_action_held) send_action(code, true);
                    held |= bit;
                }
            }
        }
    }
    physical = buttons;
}

static int16_t wheel_steps(int16_t *remainder, int16_t delta, uint8_t divisor, bool reverse) {
    *remainder += delta;
    int16_t steps = *remainder / divisor;
    *remainder %= divisor;
    return reverse ? -steps : steps;
}

// Pointer motion is queued in 1/16 px. Speed counts half pixels and the
// acceleration factor eighths, so speed * eighths is already in 1/16 px.
#define SUBPIXELS (TAKT_SPEED_DIVISOR * 8)

static int16_t accel_eighths(int16_t x, int16_t y) {
    int16_t ax = abs(x), ay = abs(y);
    // Cheap stand-in for the length of the move.
    int16_t length  = ax > ay ? ax + ay / 2 : ay + ax / 2;
    int16_t eighths = TAKT_ACCEL_BASE + length;
    return eighths < 8 ? eighths : 8;
}

// Move part of the queued motion into this report. Fractions of a pixel carry
// over to the next one.
static int16_t release(int32_t *queued, int32_t *carry, uint16_t ms) {
    for (; ms && *queued; ms--) {
        int32_t step = *queued / TAKT_SMOOTH_DIVISOR;
        if (!step) step = *queued;
        *queued -= step;
        *carry += step;
    }
    int32_t pixels = *carry / SUBPIXELS;
    *carry -= pixels * SUBPIXELS;
    return pixels;
}

extern volatile uint32_t ps2_edges, ps2_bad;
extern volatile bool     ps2_realign;

#define OVERFLOW_BITS ((1 << PS2_MOUSE_X_OVFLW) | (1 << PS2_MOUSE_Y_OVFLW))
#define X_SIGN (1 << PS2_MOUSE_X_SIGN)
#define Y_SIGN (1 << PS2_MOUSE_Y_SIGN)

// Real moves stay far below 128 counts per packet, so in a real packet bit 3
// of the status byte is set, the overflow bits are clear and each sign bit
// matches the top bit of its movement byte.
static bool plausible(const uint8_t *frame) {
    uint8_t status = frame[0];
    return (status & 0x08) && !(status & OVERFLOW_BITS) && !(status & X_SIGN) == !(frame[1] & 0x80) && !(status & Y_SIGN) == !(frame[2] & 0x80);
}

// Collect a packet's three bytes as they arrive, without waiting for the rest.
// While the ball moves, this trackball sends packets back to back with no
// pause between them, so packets are lined up by content. After a damaged
// byte, drop the partial packet. A frame that fails the check above slides on
// by one byte. After either, the next packet only confirms the alignment and
// is not used, because a misaligned frame can pass the check by chance. When
// the ball stops and the clock line goes quiet, restart the bit reader.
static bool read_packet(uint8_t *status, int16_t *x, int16_t *y) {
    static uint8_t  frame[3], count;
    static uint32_t seen_edges, seen_bad;
    static uint16_t edge_ms;
    static bool     idle = true, confirm;

    uint32_t bad = ps2_bad;
    if (bad != seen_bad) {
        seen_bad = bad;
        count    = 0;
        confirm  = true;
        takt_diag_error();
    }
    uint32_t edges = ps2_edges;
    if (edges != seen_edges) {
        seen_edges = edges;
        edge_ms    = timer_read();
        idle       = false;
    } else if (!idle && timer_elapsed(edge_ms) >= 2) {
        // Unless an edge slipped in since the read above, the next one is
        // the start bit of a new packet.
        ATOMIC_BLOCK_FORCEON {
            if (ps2_edges == edges) ps2_realign = true;
        }
        idle = true;
        if (count) {
            count = 0;
            takt_diag_error();
        }
    }

    while (pbuf_has_data()) {
        frame[count++] = ps2_host_recv();
        if (count < sizeof(frame)) continue;
        if (!plausible(frame)) {
            frame[0] = frame[1];
            frame[1] = frame[2];
            count    = 2;
            confirm  = true;
            takt_diag_error();
            continue;
        }
        count = 0;
        if (confirm) {
            confirm = false;
            continue;
        }
        *status = frame[0];
        *x      = frame[1];
        *y      = frame[2];
        if (*status & X_SIGN) *x -= 256;
        if (*status & Y_SIGN) *y -= 256;
        takt_diag_packet(*status, *x, *y);
        return true;
    }
    return false;
}

void takt_trackball_task(void) {
    static int16_t  remainder_h, remainder_v;
    static int32_t  queued_x, queued_y, carry_x, carry_y;
    static uint16_t last_ms;
    uint16_t        now = timer_read();
    uint16_t        ms  = now - last_ms;
    last_ms             = now;
    uint8_t        buttons = physical;
    int16_t        x = 0, y = 0;

    takt_diag_tick();
    // This board negotiates standard three-byte PS/2 stream packets (ID 0).
    // Keep button-only packets and handle them before any USB report goes out.
    uint8_t status;
    if (read_packet(&status, &x, &y)) buttons = status & TAKT_BOTH;

    // Run even when the stationary ball sends no packets, so held keys
    // register as soon as the chord window expires.
    update_buttons(buttons, x || y);
    report_mouse_t report = {0};
    if (scrolling || (mousekey_get_report().buttons & MOUSE_BTN3)) {
        report.h = wheel_steps(&remainder_h, x * PS2_MOUSE_X_MULTIPLIER, takt_trackball.scroll_h, takt_trackball.invert_h);
        report.v = wheel_steps(&remainder_v, y * PS2_MOUSE_Y_MULTIPLIER, takt_trackball.scroll_v, takt_trackball.invert_v);
        queued_x = queued_y = carry_x = carry_y = 0;
    } else {
        remainder_h = remainder_v = 0;
        if (x || y) {
            int16_t gain = takt_trackball.speed * accel_eighths(x, y);
            queued_x += (int32_t)x * gain;
            queued_y -= (int32_t)y * gain;
        }
        // Release once per millisecond, the USB polling interval.
        if (ms) {
            report.x = release(&queued_x, &carry_x, ms);
            report.y = release(&queued_y, &carry_y, ms);
        }
    }
    if (x || y) ps2_mouse_moved_user(&report);
    send_mouse(report);
}

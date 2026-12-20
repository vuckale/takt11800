// SPDX-License-Identifier: GPL-2.0-or-later

#include "quantum.h"
#include "mousekey.h"
#include "ps2.h"
#include "ps2_mouse.h"
#include "takt_trackball.h"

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

void takt_trackball_task(void) {
    static int16_t remainder_h, remainder_v;
    uint8_t        buttons = physical;
    int16_t        x = 0, y = 0;

    // This board negotiates standard three-byte PS/2 stream packets (ID 0).
    // Keep button-only packets and handle them before any USB report goes out.
    if (pbuf_has_data()) {
        extern bool ps2_empty;
        uint8_t     status = ps2_host_recv();
        if (!(status & 0x08)) return;
        x = ps2_host_recv_response();
        if (ps2_empty) return;
        y = ps2_host_recv_response();
        if (ps2_empty) return;
        if (status & (1 << PS2_MOUSE_X_SIGN)) x -= 256;
        if (status & (1 << PS2_MOUSE_Y_SIGN)) y -= 256;
        buttons = status & TAKT_BOTH;
    }

    // Run even when the stationary ball sends no packets, so held keys
    // register as soon as the chord window expires.
    update_buttons(buttons, x || y);
    report_mouse_t report = {0};
    if (scrolling || (mousekey_get_report().buttons & MOUSE_BTN3)) {
        report.h = wheel_steps(&remainder_h, x * PS2_MOUSE_X_MULTIPLIER, takt_trackball.scroll_h, takt_trackball.invert_h);
        report.v = wheel_steps(&remainder_v, y * PS2_MOUSE_Y_MULTIPLIER, takt_trackball.scroll_v, takt_trackball.invert_v);
    } else {
        remainder_h = remainder_v = 0;
        report.x                  = x * takt_trackball.speed;
        report.y                  = -y * takt_trackball.speed;
    }
    if (x || y) ps2_mouse_moved_user(&report);
    send_mouse(report);
}

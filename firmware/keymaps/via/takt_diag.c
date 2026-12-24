// SPDX-License-Identifier: GPL-2.0-or-later

// Once a second, while the ball moves, print what the trackball reports to the
// QMK console, to see what the sensor really delivers.

#include <stdlib.h>
#include "quantum.h"
#include "print.h"
#include "ps2.h"
#include "ps2_mouse.h"
#include "takt_diag.h"

extern bool              ps2_empty;
extern volatile uint32_t ps2_bad;

static struct {
    uint16_t packets, errors, overflows, moves, odd;
    uint16_t max_x, max_y;
    int32_t  sum_x, sum_y;
} diag;
static uint32_t diag_timer, last_bad;

// Status request: byte 1 bit 4 is 2:1 scaling, byte 2 the resolution code
// (0..3 = 1, 2, 4, 8 counts/mm), byte 3 the sample rate.
static uint8_t info[3];
static enum { STATUS_UNKNOWN, STATUS_OK, STATUS_FAILED } status_state;

// The trackball streams packets, so its reply to a command would mix with
// movement bytes. Pause reporting, drop what is queued, ask, then resume.
// This runs once, the first time a report is printed.
static void query_status(void) {
    ps2_host_send(PS2_MOUSE_DISABLE_DATA_REPORTING);
    wait_ms(20);
    while (pbuf_has_data()) ps2_host_recv();

    bool ok = ps2_host_send(PS2_MOUSE_STATUS_REQUEST) == PS2_ACK;
    for (uint8_t i = 0; ok && i < 3; i++) {
        info[i] = ps2_host_recv_response();
        ok      = !ps2_empty;
    }
    status_state = ok ? STATUS_OK : STATUS_FAILED;

    // Same retries as the startup code. FE asks us to repeat the command.
    for (uint8_t i = 0; i < 3; i++) {
        uint8_t reply = ps2_host_send(PS2_MOUSE_ENABLE_DATA_REPORTING);
        if (reply == PS2_ACK) return;
        if (reply != PS2_RESEND) break;
        wait_ms(50);
    }
    print("tb could not resume reporting. Unplug and replug the keyboard.\n");
}

static void print_report(void) {
    if (status_state == STATUS_UNKNOWN) query_status();
    if (status_state == STATUS_OK) {
        uprintf("tb res=%u/mm scale=%s rate=%u | ", 1u << info[1], (info[0] & 0x10) ? "2:1" : "1:1", info[2]);
    } else {
        print("tb status request failed | ");
    }
    uint32_t bad = ps2_bad;
    uprintf("pkts=%u err=%u bad=%lu ovf=%u moves=%u odd=%u max=%u,%u sum=%ld,%ld\n", diag.packets, diag.errors, (unsigned long)(bad - last_bad), diag.overflows, diag.moves, diag.odd, diag.max_x, diag.max_y, (long)diag.sum_x, (long)diag.sum_y);
}

void takt_diag_tick(void) {
    if (timer_elapsed32(diag_timer) < 1000) return;
    diag_timer = timer_read32();
    if (diag.moves || diag.errors || ps2_bad != last_bad) print_report();
    // Read again: the status request above can count its own dropped bytes.
    last_bad = ps2_bad;
    diag     = (typeof(diag)){0};
}

void takt_diag_error(void) {
    diag.errors++;
}

void takt_diag_packet(uint8_t status, int16_t x, int16_t y) {
    diag.packets++;
    // The firmware drops these, so keep them out of the movement stats.
    if (status & ((1 << PS2_MOUSE_X_OVFLW) | (1 << PS2_MOUSE_Y_OVFLW))) {
        diag.overflows++;
        return;
    }
    if (!x && !y) return;
    diag.moves++;
    // A chip that fakes a resolution by doubling counts never reports odd deltas.
    if ((x & 1) || (y & 1)) diag.odd++;
    if (abs(x) > diag.max_x) diag.max_x = abs(x);
    if (abs(y) > diag.max_y) diag.max_y = abs(y);
    diag.sum_x += x;
    diag.sum_y += y;
}

// SPDX-License-Identifier: GPL-2.0-or-later
// Takt11800. Capture startup replies in RAM so qmk console can attach later.
#include "quantum.h"
#include "ps2.h"
#include "ps2_mouse.h"
#include "print.h"
#ifdef TAKT_VIA_TRACKBALL
#    include "takt_trackball.h"
#endif

extern volatile uint32_t ps2_edges, ps2_bad, ps2_bytes;
extern bool ps2_empty;
void __real_ps2_mouse_task(void);

typedef struct {
    uint8_t clk, data, queued[4], count;
    uint16_t replies[3], enable[3];
    uint16_t elapsed;
    uint8_t err;
    const char *result;
} attempt_t;
static attempt_t logbook[3];
static uint8_t attempts;
static bool ready;
static uint32_t moves;

static uint16_t command(uint8_t cmd, attempt_t *log) {
    uint8_t reply = ps2_host_send(cmd);
    log->err = ps2_error;
    return (ps2_empty || (!reply && log->err)) ? 0x100 : reply;
}

static uint16_t receive(uint16_t timeout) {
    uint16_t start = timer_read();
    while (!pbuf_has_data()) {
        if (timer_elapsed(start) >= timeout) return 0x100;
        wait_ms(1);
    }
    return ps2_host_recv();
}

static const char *probe(attempt_t *log, bool defaults) {
    uint16_t start = timer_read(), quiet = start;
    while (timer_elapsed(start) < 150 && timer_elapsed(quiet) < 10) {
        if (pbuf_has_data()) {
            uint8_t val = ps2_host_recv();
            if (log->count < 4) log->queued[log->count++] = val;
            quiet = timer_read();
        } else {
            wait_ms(1);
        }
    }
    log->clk = gpio_read_pin(PS2_CLOCK_PIN);
    log->data = gpio_read_pin(PS2_DATA_PIN);
    uint16_t *r = log->replies;
    for (int i = 0; i < 3; i++) r[i] = log->enable[i] = 0x101;
    if (defaults) {
        // Reset already failed twice. Try the PS/2 defaults command, which
        // does not restart the device's self-test.
        if ((r[0] = command(PS2_MOUSE_SET_DEFAULTS, log)) != PS2_ACK) return "defaults";
    } else {
        if ((r[0] = command(PS2_MOUSE_RESET, log)) != PS2_ACK) return "reset";
        if ((r[1] = receive(1200)) != 0xAA) return "selftest";
        if ((r[2] = receive(100)) != 0x00) return "id";
    }
    // A reset or F6 already selects stream mode. Give the controller
    // time after its last reply. FE asks us to repeat the same command.
    for (uint8_t i = 0; i < 3; i++) {
        static const uint16_t gap_ms[] = {50, 100, 200};
        wait_ms(gap_ms[i]);
        log->enable[i] = command(PS2_MOUSE_ENABLE_DATA_REPORTING, log);
        if (log->enable[i] == PS2_ACK) {
            ready = true;
            return "OK";
        }
        if (log->enable[i] != PS2_RESEND) break;
    }
    return "enable";
}

void __wrap_ps2_mouse_init(void) {
    ps2_host_init();
    for (uint8_t i = 0; i < 3 && !ready; i++) {
        uint16_t delay_ms = i ? 650 : PS2_MOUSE_INIT_DELAY;
        wait_ms(delay_ms);
        attempt_t *log = &logbook[attempts++];
        uint16_t start = timer_read();
        log->result = probe(log, i == 2);
        log->elapsed = timer_elapsed(start);
    }
    if (ready) ps2_mouse_init_user();
}

void __wrap_ps2_mouse_task(void) {
    if (!ready) return;
#ifdef TAKT_VIA_TRACKBALL
    // button-only packets must be handled before QMK emits a click
    takt_trackball_task();
#else
    __real_ps2_mouse_task();
#endif
}

void ps2_mouse_moved_user(report_mouse_t *report) {
    (void)report;
    ++moves;
}

static void show_byte(uint16_t b) {
    if (b == 0x100) print(" --");
    else if (b == 0x101) print(" ..");
    else uprintf(" %02X", (unsigned)b);
}

void housekeeping_task_user(void) {
    static uint32_t last;
    static uint8_t line;
    if (timer_elapsed32(last) < (line ? 100 : 2000)) return;
    last = timer_read32();
    if (line < attempts) {
        attempt_t *log = &logbook[line];
        uprintf("T3 #%u pins=%u%u pre=", (unsigned)line+1, (unsigned)log->clk, (unsigned)log->data);
        for (uint8_t i=0; i<log->count; i++) show_byte(log->queued[i]);
        if (line == 2) print(" F6="); else print(" FF=");
        for (uint8_t i=0; i<(line == 2 ? 1 : 3); i++) show_byte(log->replies[i]);
        print(" F4=");
        for (uint8_t i=0; i<3; i++) show_byte(log->enable[i]);
        uprintf(" %s err=%u %ums\n", log->result, (unsigned)log->err, (unsigned)log->elapsed);
        ++line;
    } else {
        uprintf("T3 %s pins=%u%u edges=%lu bytes=%lu bad=%lu moves=%lu\n",
            ready ? "ready" : "failed", (unsigned)gpio_read_pin(PS2_CLOCK_PIN),
            (unsigned)gpio_read_pin(PS2_DATA_PIN), (unsigned long)ps2_edges,
            (unsigned long)ps2_bytes, (unsigned long)ps2_bad, (unsigned long)moves);
        line = 0;
    }
}

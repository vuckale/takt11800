/*
Copyright 2010,2011,2012,2013 Jun WAKO <wakojun@gmail.com>

This software is licensed with a Modified BSD License.
All of this is supposed to be Free Software, Open Source, DFSG-free,
GPL-compatible, and OK to use in both free and proprietary applications.
Additions and corrections to this file are welcome.


Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are met:

* Redistributions of source code must retain the above copyright
  notice, this list of conditions and the following disclaimer.

* Redistributions in binary form must reproduce the above copyright
  notice, this list of conditions and the following disclaimer in
  the documentation and/or other materials provided with the
  distribution.

* Neither the name of the copyright holders nor the names of
  contributors may be used to endorse or promote products derived
  from this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS BE
LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
POSSIBILITY OF SUCH DAMAGE.
*/

/*
 * PS/2 protocol Pin interrupt version
 */

#include <stdbool.h>

#if defined(__AVR__)
#    include <avr/interrupt.h>
#elif defined(PROTOCOL_CHIBIOS) // TODO: or STM32 ?
// chibiOS headers
#    include "ch.h"
#    include "hal.h"
#    include "gpio.h"
#endif

#include "ps2.h"
#include "ps2_io.h"
#include "print.h"
#include "wait.h"

uint8_t ps2_error = PS2_ERR_NONE;
volatile uint32_t ps2_edges, ps2_bad, ps2_bytes;
volatile bool ps2_realign;
bool ps2_empty;

static inline uint8_t pbuf_dequeue(void);
static inline void    pbuf_enqueue(uint8_t data);
static inline void    pbuf_clear(void);
bool                  pbuf_has_data(void);

#if defined(PROTOCOL_CHIBIOS)
void ps2_interrupt_service_routine(void);
void palCallback(void *arg) {
    ps2_interrupt_service_routine();
}

#    define PS2_INT_INIT()                                 \
        do {                                               \
            palSetLineMode(PS2_CLOCK_PIN, PAL_MODE_INPUT); \
        } while (0)
#    define PS2_INT_ON()                                                    \
        do {                                                                \
            palEnableLineEvent(PS2_CLOCK_PIN, PAL_EVENT_MODE_FALLING_EDGE); \
            palSetLineCallback(PS2_CLOCK_PIN, palCallback, NULL);           \
        } while (0)
#    define PS2_INT_OFF()                       \
        do {                                    \
            palDisableLineEvent(PS2_CLOCK_PIN); \
        } while (0)
#endif // PROTOCOL_CHIBIOS

void ps2_host_init(void) {
    idle();
    PS2_INT_INIT();
    PS2_INT_ON();
    // POR(150-2000ms) plus BAT(300-500ms) may take 2.5sec([3]p.20)
    // wait_ms(2500);
}

// Host transmission only. This board runs at 48 MHz. ChibiOS sleeps in
// 10 us ticks here, so use short, bounded polls for the PS/2 bit cells.
// Interrupts remain enabled except for the PS/2 clock callback itself.
static inline void pulse_delay(uint16_t us) {
    while (us--) wait_cpuclock(48);
}

static bool wait_pin(pin_t pin, bool level, uint16_t polls, uint8_t error) {
    while (polls--) {
        if (!!gpio_read_pin(pin) == level) return true;
        wait_cpuclock(48);
    }
    ps2_error = error;
    return false;
}

uint8_t ps2_host_send(uint8_t data) {
    bool parity = true;
    PS2_INT_OFF();
    ps2_empty = false;
    ps2_realign = true;
    ps2_error = PS2_ERR_NONE;

    // Low inhibits the device. High releases the open-drain pin.
    inhibit();
    pulse_delay(120);
    data_lo();
    pulse_delay(6);
    clock_hi();
    if (!wait_pin(PS2_CLOCK_PIN, true, 80, 11) ||
        !wait_pin(PS2_CLOCK_PIN, false, 15000, 10)) goto done;

    for (uint8_t i = 0; i < 9; i++) {
        bool bit = i == 8 ? parity : !!(data & (1u << i));
        parity ^= bit;
        pulse_delay(6);
        gpio_write_pin(PS2_DATA_PIN, bit);
        if (!wait_pin(PS2_CLOCK_PIN, true, 100, i == 8 ? 4 : 2) ||
            !wait_pin(PS2_CLOCK_PIN, false, 100, i == 8 ? 5 : 3)) goto done;
    }
    // A low parity bit (e.g. F4) can leave DATA low briefly after release.
    // Wait for the stop clock to rise before looking for the ACK pulse.
    pulse_delay(6);
    gpio_write_pin_high(PS2_DATA_PIN);
    if (!wait_pin(PS2_CLOCK_PIN, true, 100, 12) ||
        !wait_pin(PS2_DATA_PIN, false, 100, 6) ||
        !wait_pin(PS2_CLOCK_PIN, false, 100, 7) ||
        !wait_pin(PS2_CLOCK_PIN, true, 100, 8) ||
        !wait_pin(PS2_DATA_PIN, true, 100, 9)) goto done;

done:
    idle();
    bool sent = ps2_error == PS2_ERR_NONE;
    PS2_INT_ON();
    return sent ? ps2_host_recv_response() : 0;
}

uint8_t ps2_host_recv_response(void) {
    // Command may take 25ms/20ms at most([5]p.46, [3]p.21)
    uint8_t retry = 25;
    while (retry-- && !pbuf_has_data()) {
        wait_ms(1);
    }
    ps2_empty = !pbuf_has_data();
    if (ps2_empty) return 0;
    return pbuf_dequeue();
}

/* get data received by interrupt */
uint8_t ps2_host_recv(void) {
    if (pbuf_has_data()) {
        ps2_error = PS2_ERR_NONE;
        return pbuf_dequeue();
    } else {
        ps2_error = PS2_ERR_NODATA;
        return 0;
    }
}

void ps2_interrupt_service_routine(void) {
    static enum {
        INIT,
        START,
        BIT0,
        BIT1,
        BIT2,
        BIT3,
        BIT4,
        BIT5,
        BIT6,
        BIT7,
        PARITY,
        STOP,
    } state               = INIT;
    static uint8_t data   = 0;
    static uint8_t parity = 1;

    // TODO: abort if elapse 100us from previous interrupt

    // return unless falling edge
    if (clock_in()) {
        goto RETURN;
    }

    ++ps2_edges;
    if (ps2_realign) {
        state = INIT;
        parity = 1;
        data = 0;
        ps2_realign = false;
    }
    state++;
    switch (state) {
        case START:
            if (data_in()) goto ERROR;
            break;
        case BIT0:
        case BIT1:
        case BIT2:
        case BIT3:
        case BIT4:
        case BIT5:
        case BIT6:
        case BIT7:
            data >>= 1;
            if (data_in()) {
                data |= 0x80;
                parity++;
            }
            break;
        case PARITY:
            if (data_in()) {
                if (!(parity & 0x01)) goto ERROR;
            } else {
                if (parity & 0x01) goto ERROR;
            }
            break;
        case STOP:
            if (!data_in()) goto ERROR;
            ++ps2_bytes;
            pbuf_enqueue(data);
            goto DONE;
            break;
        default:
            goto ERROR;
    }
    goto RETURN;
ERROR:
    ++ps2_bad;
    ps2_error = state;
DONE:
    state  = INIT;
    data   = 0;
    parity = 1;
RETURN:
    return;
}

#if defined(__AVR__)
ISR(PS2_INT_VECT) {
    ps2_interrupt_service_routine();
}
#endif

/* send LED state to keyboard */
void ps2_host_set_led(uint8_t led) {
    ps2_host_send(0xED);
    ps2_host_send(led);
}

/*--------------------------------------------------------------------
 * Ring buffer to store scan codes from keyboard
 *------------------------------------------------------------------*/
#define PBUF_SIZE 32
static uint8_t     pbuf[PBUF_SIZE];
static uint8_t     pbuf_head = 0;
static uint8_t     pbuf_tail = 0;
static inline void pbuf_enqueue(uint8_t data) {
#if defined(__AVR__)
    uint8_t sreg = SREG;
    cli();
#elif defined(PROTOCOL_CHIBIOS)
    chSysLockFromISR();
#endif

    uint8_t next = (pbuf_head + 1) % PBUF_SIZE;
    if (next != pbuf_tail) {
        pbuf[pbuf_head] = data;
        pbuf_head       = next;
    } else {
        print("pbuf: full\n");
    }

#if defined(__AVR__)
    SREG = sreg;
#elif defined(PROTOCOL_CHIBIOS)
    chSysUnlockFromISR();
#endif
}
static inline uint8_t pbuf_dequeue(void) {
    uint8_t val = 0;

#if defined(__AVR__)
    uint8_t sreg = SREG;
    cli();
#elif defined(PROTOCOL_CHIBIOS)
    chSysLock();
#endif

    if (pbuf_head != pbuf_tail) {
        val       = pbuf[pbuf_tail];
        pbuf_tail = (pbuf_tail + 1) % PBUF_SIZE;
    }

#if defined(__AVR__)
    SREG = sreg;
#elif defined(PROTOCOL_CHIBIOS)
    chSysUnlock();
#endif

    return val;
}
bool pbuf_has_data(void) {
#if defined(__AVR__)
    uint8_t sreg = SREG;
    cli();
#elif defined(PROTOCOL_CHIBIOS)
    chSysLock();
#endif

    bool has_data = (pbuf_head != pbuf_tail);

#if defined(__AVR__)
    SREG = sreg;
#elif defined(PROTOCOL_CHIBIOS)
    chSysUnlock();
#endif
    return has_data;
}
static inline void pbuf_clear(void) {
#if defined(__AVR__)
    uint8_t sreg = SREG;
    cli();
#elif defined(PROTOCOL_CHIBIOS)
    chSysLock();
#endif

    pbuf_head = pbuf_tail = 0;

#if defined(__AVR__)
    SREG = sreg;
#elif defined(PROTOCOL_CHIBIOS)
    chSysUnlock();
#endif
}

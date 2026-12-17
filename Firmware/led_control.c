// #include "led_control.h"
#include "quantum.h"  // Required for QMK functions


void turn_on_led(pin_t pin) {
    gpio_write_pin_high(pin);
}

void turn_off_led(pin_t pin) {
    gpio_write_pin_low(pin);
}

void matrix_init_user(void) {
    gpio_set_pin_output(LAYER_LED);
    gpio_write_pin_low(LAYER_LED);
}

layer_state_t layer_state_set_user(layer_state_t state) {
    turn_off_led(LAYER_LED);
    switch (get_highest_layer(state)) {
        case 0:
            break;
        case 1:
            turn_on_led(LAYER_LED);
            break;
    }
    return state;
}

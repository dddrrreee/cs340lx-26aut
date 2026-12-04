#include "rp2350.h"

static void check_pin(pin_t pin) {
    if (pin > 29)
        panic("illegal pin: %d", pin);
}

void gpio_set_function(pin_t pin, io_funcsel_t funcsel) {
    if (pin > 29 || funcsel >= 0x20) {
        panic("illegal pin: %d or funcsel: %d", pin, funcsel);
    }

    // TODO: configure PADS_BANK0 and IO_BANK0 (note: pads boot isolated)
    unimplemented();
}

void gpio_set_output(pin_t pin) {
    // TODO
    unimplemented();
}

void gpio_set_input(pin_t pin) {
    // TODO
    unimplemented();
}

unsigned gpio_read(pin_t pin) {
    check_pin(pin);
    // TODO
    unimplemented();
}

void gpio_set_on(pin_t pin) {
    check_pin(pin);
    // TODO
    unimplemented();
}

void gpio_set_off(pin_t pin) {
    check_pin(pin);
    // TODO
    unimplemented();
}

void gpio_write(pin_t pin, bool level) {
    if (level) {
        gpio_set_on(pin);
    } else {
        gpio_set_off(pin);
    }
}

void gpio_toggle(pin_t pin) {
    check_pin(pin);
    // TODO
    unimplemented();
}

void gpio_set_dir(pin_t pin, bool out) {
    check_pin(pin);
    // TODO
    unimplemented();
}

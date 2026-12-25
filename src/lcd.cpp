#include "lcd.hpp"

#include <avr/io.h>
#include <util/delay.h>

namespace {

constexpr uint8_t RS = _BV(PC0);
constexpr uint8_t EN = _BV(PC1);
constexpr uint8_t DATA_SHIFT = 2; // D4 to D7 sit on PC2 to PC5
constexpr uint8_t CELLS = 32;
constexpr uint8_t NOWHERE = 0xFF;

char wanted[CELLS];
char shown[CELLS];
uint8_t cursor = NOWHERE;
uint8_t next_cell = 0;

void send_nibble(uint8_t nibble, uint8_t rs) {
    PORTC = static_cast<uint8_t>((PORTC & 0xC0) | rs | (nibble << DATA_SHIFT));
    PORTC |= EN;
    _delay_us(1);
    PORTC &= static_cast<uint8_t>(~EN);
}

void send(uint8_t value, uint8_t rs) {
    send_nibble(value >> 4, rs);
    send_nibble(value & 0x0F, rs);
    _delay_us(50); // the controller needs 37 us, with some room for a slow clone
}

void fill(uint8_t from, const char *text) {
    for (uint8_t i = 0; i < 16; i++) {
        wanted[from + i] = *text ? *text++ : ' ';
    }
}

} // namespace

void lcd_begin() {
    DDRC |= 0x3F;
    PORTC &= 0xC0;
    _delay_ms(50); // the display is still waking up after power-on

    // the display may be in 8-bit or 4-bit mode after a reset, three of these settle it
    for (uint8_t i = 0; i < 3; i++) {
        send_nibble(0x3, 0);
        _delay_ms(5);
    }
    send_nibble(0x2, 0);
    _delay_us(50);

    send(0x28, 0); // 4-bit, two lines
    send(0x0C, 0); // display on, no cursor
    send(0x06, 0); // move right after each character
    send(0x01, 0); // clear
    _delay_ms(2);

    for (uint8_t i = 0; i < CELLS; i++) {
        wanted[i] = shown[i] = ' ';
    }
}

void lcd_show(const char *top, const char *bottom) {
    fill(0, top);
    fill(16, bottom);
}

void lcd_tick() {
    for (uint8_t looked = 0; looked < CELLS; looked++) {
        const uint8_t cell = next_cell;
        next_cell = (next_cell + 1) % CELLS;
        if (wanted[cell] == shown[cell]) {
            continue;
        }
        if (cursor != cell) {
            const uint8_t row_start = cell < 16 ? 0x00 : 0x40;
            send(static_cast<uint8_t>(0x80 | (row_start + cell % 16)), 0);
        }
        send(static_cast<uint8_t>(wanted[cell]), RS);
        shown[cell] = wanted[cell];
        // the address does not run on from the first line to the second
        cursor = cell % 16 == 15 ? NOWHERE : cell + 1;
        return;
    }
}

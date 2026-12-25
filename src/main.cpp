#include <avr/interrupt.h>
#include <avr/io.h>
#include <avr/wdt.h>
#include <util/atomic.h>

#include "lcd.hpp"
#include "lift.hpp"

static_assert(LEVELS == 2, "the Uno has pins for two levels, see docs/wiring.md");

namespace {

// port D
constexpr uint8_t LIGHT_0 = _BV(PD0);
constexpr uint8_t LIGHT_1 = _BV(PD1);
constexpr uint8_t CALL_0 = _BV(PD2);
constexpr uint8_t CALL_1 = _BV(PD3);
constexpr uint8_t LEVEL_0 = _BV(PD4);
constexpr uint8_t LEVEL_1 = _BV(PD5);
constexpr uint8_t DOORS = _BV(PD6) | _BV(PD7);

// port B
constexpr uint8_t STOP = _BV(PB0);
constexpr uint8_t SPEED = _BV(PB1); // OC1A
constexpr uint8_t UP = _BV(PB2);
constexpr uint8_t DOWN = _BV(PB3);
constexpr uint8_t BUZZER = _BV(PB4);
constexpr uint8_t LOAD = _BV(PB5);

volatile uint32_t milliseconds = 0;
volatile bool stop_pressed = false;
volatile bool door_opened = false;

// kept through a reset but not through a power cut. A board that restarts during a journey or while it is stopped comes back
// stopped so a reset is never a way round the person
constexpr uint16_t NEEDS_A_PERSON = 0x11F7;
uint16_t mark __attribute__((section(".noinit")));

uint32_t now() {
    uint32_t copy;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { copy = milliseconds; }
    return copy;
}

// the buzzer shares its port with the motor. An interrupt in the middle of this would have its change written over
void set(volatile uint8_t &port, uint8_t bit, bool on) {
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { port = static_cast<uint8_t>(on ? port | bit : port & ~bit); }
}

void motor_off() {
    // the timer has to let go of the pin first or it would raise it again
    TCCR1A = _BV(WGM10);
    PORTB &= static_cast<uint8_t>(~(SPEED | UP | DOWN));
}

Inputs read_inputs() {
    uint8_t d;
    uint8_t b;
    bool stop;
    bool door;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        d = PIND;
        b = PINB;
        // a press too short for the loop to catch is still in the notes the interrupts left
        stop = stop_pressed;
        door = door_opened;
        stop_pressed = false;
        door_opened = false;
    }
    Inputs in{};
    in.calls = static_cast<uint8_t>((d & CALL_0 ? 0 : 1) | (d & CALL_1 ? 0 : 2));
    in.at_level = static_cast<uint8_t>((d & LEVEL_0 ? 0 : 1) | (d & LEVEL_1 ? 0 : 2));
    in.door_open = door || (d & DOORS);
    in.emergency_stop = stop || (b & STOP);
    in.overloaded = b & LOAD;
    return in;
}

void drive_motor(const Outputs &out, bool stopped) {
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        // the rules ran on an earlier reading so the pins get the last word
        const bool safe = !stop_pressed && !door_opened && !(PINB & STOP) && !(PIND & DOORS);
        if (out.direction == 0 || !safe) {
            motor_off();
            if (stopped) {
                mark = NEEDS_A_PERSON;
            } else if (safe) {
                mark = 0; // otherwise the rules have yet to hear about it
            }
        } else {
            set(PORTB, out.direction > 0 ? DOWN : UP, false);
            set(PORTB, out.direction > 0 ? UP : DOWN, true);
            OCR1A = out.duty;
            TCCR1A = _BV(COM1A1) | _BV(WGM10);
            mark = NEEDS_A_PERSON;
        }
    }
}

} // namespace

// these cut the motor in hardware time, whatever the main loop is doing
ISR(PCINT0_vect) {
    if (PINB & STOP) {
        motor_off();
        stop_pressed = true;
    }
}

ISR(PCINT2_vect) {
    if (PIND & DOORS) {
        motor_off();
        door_opened = true;
    }
}

ISR(TIMER0_COMPA_vect) { milliseconds++; }

int main() {
    MCUSR = 0; // the watchdog stays on after it has reset the board until this is cleared
    wdt_disable();

    PORTB = STOP | LOAD;
    DDRB = SPEED | UP | DOWN | BUZZER;
    PORTD = CALL_0 | CALL_1 | LEVEL_0 | LEVEL_1 | DOORS;
    DDRD = LIGHT_0 | LIGHT_1;

    TCCR0A = _BV(WGM01);
    TCCR0B = _BV(CS01) | _BV(CS00);
    OCR0A = F_CPU / 64 / 1000 - 1;
    TIMSK0 = _BV(OCIE0A);

    TCCR1A = _BV(WGM10);
    TCCR1B = _BV(CS11); // 8-bit phase-correct PWM at 3.9 kHz

    lcd_begin();

    PCMSK0 = STOP;
    PCMSK2 = DOORS;
    PCICR = _BV(PCIE0) | _BV(PCIE2);

    Lift lift(mark == NEEDS_A_PERSON ? Reason::Restarted : Reason::None);

    wdt_enable(WDTO_250MS);
    sei();

    for (;;) {
        const Outputs out = lift.step(read_inputs(), now());
        drive_motor(out, lift.state() == State::Stopped);
        set(PORTD, LIGHT_0, out.call_lights & 1);
        set(PORTD, LIGHT_1, out.call_lights & 2);
        set(PORTB, BUZZER, out.buzzer);

        const Text text = describe(lift);
        lcd_show(text.top, text.bottom);
        lcd_tick();
        wdt_reset();
    }
}

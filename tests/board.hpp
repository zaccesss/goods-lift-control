#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
#include <vector>

extern "C" {
#include <avr_ioport.h>
#include <sim_avr.h>
}

// a simulated Arduino Uno with a 16x2 display on A0 to A5
class Board {
public:
    explicit Board(const char *hex) {
        std::vector<uint8_t> code = read_hex(hex);
        avr_ = avr_make_mcu_by_name("atmega328p");
        avr_init(avr_);
        avr_loadcode(avr_, code.data(), static_cast<uint32_t>(code.size()), 0);
        avr_->frequency = 16000000;
        avr_->log = LOG_ERROR;
        avr_irq_register_notify(irq('C', 1), enable_changed, this);
    }

    // Arduino pin numbers 0 to 13
    void set(int pin, bool high) {
        // a real switch is stronger than the chip's pull-up, the simulator has to be told so
        avr_ioport_external_t &wired = port(pin) == 'D' ? wired_d_ : wired_b_;
        const unsigned int mask = 1u << bit(pin);
        wired.name = static_cast<unsigned char>(port(pin));
        wired.mask = wired.mask | mask;
        wired.value = high ? wired.value | mask : wired.value & ~mask;
        avr_ioctl(avr_, AVR_IOCTL_IOPORT_SET_EXTERNAL(port(pin)), &wired);
        // older simulators skip a level the pin had before the chip reset, although the reset cleared it
        avr_irq_t *wire = irq(port(pin), bit(pin));
        wire->value = !high;
        avr_raise_irq(wire, high);
    }

    bool get(int pin) {
        avr_ioport_state_t state;
        avr_ioctl(avr_, AVR_IOCTL_IOPORT_GETSTATE(port(pin)), &state);
        return state.port >> bit(pin) & 1;
    }

    // power on the speed pin, 0 to 1, from the timer that drives it
    double power() const {
        const uint8_t control = avr_->data[0x80]; // TCCR1A
        const uint8_t clock = avr_->data[0x81];   // TCCR1B
        const bool driven = (control & 0x80) && (clock & 0x07);
        return driven ? avr_->data[0x88] / 255.0 : 0; // OCR1A
    }

    void run_ms(double ms) { run_cycles(static_cast<uint64_t>(ms * 16000)); }

    void run_cycles(uint64_t cycles) {
        const uint64_t end = clock_ + cycles;
        while (clock_ < end) {
            step();
        }
    }

    // cycles until the pin reaches the level or the limit
    uint64_t wait(int pin, bool level, uint64_t limit) {
        const uint64_t begin = clock_;
        while (get(pin) != level && clock_ - begin < limit) {
            step();
        }
        return clock_ - begin;
    }

    std::string line(int row) const {
        std::string text(cells_ + row * 0x40, 16);
        text.erase(text.find_last_not_of(' ') + 1);
        return text;
    }

    // sends the program round in circles, as a fault in it would
    void hang() {
        const avr_flashaddr_t at = avr_->flashend - 1;
        avr_->flash[at] = 0xFF; // a jump to itself
        avr_->flash[at + 1] = 0xCF;
        avr_->pc = at;
    }

private:
    // reads the same file that is flashed to a real board
    static std::vector<uint8_t> read_hex(const char *path) {
        std::ifstream file(path);
        std::vector<uint8_t> code;
        for (std::string line; std::getline(file, line) && line.size() >= 11 && line[0] == ':';) {
            const auto byte = [&line](size_t i) {
                return static_cast<uint8_t>(std::stoi(line.substr(1 + i * 2, 2), nullptr, 16));
            };
            const size_t count = byte(0);
            const size_t start = static_cast<size_t>(byte(1)) << 8 | byte(2);
            if (byte(3) != 0) {
                continue;
            }
            if (code.size() < start + count) {
                code.resize(start + count, 0xFF);
            }
            for (size_t i = 0; i < count; i++) {
                code[start + i] = byte(4 + i);
            }
        }
        if (code.empty()) {
            std::printf("cannot read %s\n", path);
            std::exit(2);
        }
        return code;
    }

    static char port(int pin) { return pin < 8 ? 'D' : 'B'; }
    static int bit(int pin) { return pin < 8 ? pin : pin - 8; }

    avr_irq_t *irq(char name, int index) {
        return avr_io_getirq(avr_, AVR_IOCTL_IOPORT_GETIRQ(name), index);
    }

    void step() {
        const uint64_t before = avr_->cycle;
        const int state = avr_run(avr_);
        // the chip's own count goes back to zero when it resets
        clock_ += avr_->cycle >= before ? avr_->cycle - before : avr_->cycle;
        if (state == cpu_Done || state == cpu_Crashed) {
            std::printf("the simulated chip stopped\n");
            std::exit(2);
        }
    }

    static void enable_changed(avr_irq_t *, uint32_t value, void *self) {
        auto *board = static_cast<Board *>(self);
        if (board->enable_ && !value) {
            avr_ioport_state_t state;
            avr_ioctl(board->avr_, AVR_IOCTL_IOPORT_GETSTATE('C'), &state);
            // the port register has already changed, only the enable bit differs
            board->take(state.port >> 2 & 0xF, state.port & 1);
        }
        board->enable_ = value;
    }

    // what the display's own controller does with each nibble
    void take(uint8_t nibble, bool data) {
        if (!four_bit_) {
            four_bit_ = nibble == 0x2;
            return;
        }
        if (!half_) {
            high_ = nibble;
            half_ = true;
            return;
        }
        half_ = false;
        const uint8_t value = static_cast<uint8_t>(high_ << 4 | nibble);
        if (data) {
            cells_[at_ & 0x7F] = static_cast<char>(value);
            at_++;
        } else if (value & 0x80) {
            at_ = value & 0x7F;
        } else if (value == 0x01) {
            for (char &cell : cells_) {
                cell = ' ';
            }
            at_ = 0;
        }
    }

    avr_t *avr_ = nullptr;
    avr_ioport_external_t wired_d_{};
    avr_ioport_external_t wired_b_{};
    uint64_t clock_ = 0;
    bool enable_ = false;
    bool four_bit_ = false;
    bool half_ = false;
    uint8_t high_ = 0;
    uint8_t at_ = 0;
    char cells_[0x80] = {};
};

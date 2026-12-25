#pragma once
#include <stdint.h>

// a switch bounces for a few milliseconds so a level only counts once it has held still
class Settled {
public:
    explicit Settled(bool start = false) : value_(start), last_(start) {}

    bool update(bool raw, uint32_t now, uint32_t hold_ms) {
        if (raw != last_) {
            last_ = raw;
            since_ = now;
        } else if (raw != value_ && now - since_ >= hold_ms) {
            value_ = raw;
        }
        return value_;
    }

    bool value() const { return value_; }

private:
    bool value_;
    bool last_;
    uint32_t since_ = 0;
};

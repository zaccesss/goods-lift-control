#pragma once
#include <stdint.h>

#include "settled.hpp"

// the rules of the lift, with no hardware in them so they can be tested on a computer

// levels are numbered from 0 at the bottom, the prototype has two and the rules work for up to eight
#ifndef LEVELS
#define LEVELS 2
#endif
static_assert(LEVELS >= 2 && LEVELS <= 8, "one bit per level in a byte");

constexpr uint32_t SETTLE_MS = 20;
constexpr uint32_t DOORS_SHUT_MS = 1000; // doors have to stay shut this long before anything moves
constexpr uint32_t WARNING_MS = 2000;
constexpr uint32_t DWELL_MS = 5000;
constexpr uint32_t FULL_SPEED_MS = 7000;   // then slow, until the level switch closes
constexpr uint32_t LEVEL_LIMIT_MS = 20000; // longest time between two level switches
constexpr uint32_t HOMING_LIMIT_MS = 30000UL * (LEVELS - 1); // the whole shaft at the slow speed
constexpr uint32_t LOCKOUT_MS = 5000;
constexpr uint32_t RESET_HOLD_MS = 3000;
constexpr uint32_t CALL_EXPIRES_MS = 120000;

constexpr uint8_t FULL_DUTY = 255;
constexpr uint8_t SLOW_DUTY = 100;
constexpr uint32_t RAMP_UP_MS = 1000; // nothing to full speed
constexpr uint32_t RAMP_DOWN_MS = 500;

enum class State : uint8_t {
    Homing, // the position is not known so the cabin goes to the bottom slowly
    Idle,
    Warning, // about to move
    Moving,
    Arrived,
    DoorOpen, // a door opened while the cabin was moving
    Overload,
    Stopped, // latched until a person resets it
};

enum class Reason : uint8_t {
    None,
    EmergencyStop,
    TookTooLong,  // no level switch in time: a jam, a broken belt or a dead motor
    LevelSwitch,  // a switch closed that the cabin cannot be at
    Restarted,    // the board reset itself on a journey or while it was stopped
};

struct Inputs {
    uint8_t calls;     // one bit per level, landing and cabin buttons share it
    uint8_t at_level;  // one bit per level switch
    bool door_open;    // either door
    bool emergency_stop;
    bool overloaded;
};

struct Outputs {
    int8_t direction; // -1 down, 0 off, 1 up
    uint8_t duty;
    uint8_t call_lights;
    bool buzzer;
};

class Lift {
public:
    explicit Lift(Reason stopped_because = Reason::None);

    Outputs step(const Inputs &in, uint32_t now);

    State state() const { return state_; }
    Reason reason() const { return reason_; }
    uint8_t level() const { return level_; }
    uint8_t target() const { return target_; }
    uint8_t waiting() const { return waiting_; }
    bool doors_open() const { return doors_open_; }
    uint8_t seconds_left() const { return seconds_left_; }
    bool locked_out() const { return locked_out_; }
    bool stop_held() const { return stop_button_.value(); }

private:
    void enter(State next, uint32_t now);
    void stop(Reason why, uint32_t now);
    void take_calls(uint8_t raw, uint32_t now);
    void drop_old_calls(uint32_t now);
    bool pick_target();
    bool home(const Inputs &in, uint32_t now);
    void travel(const Inputs &in, uint32_t now);
    void locked(const Inputs &in, uint32_t now);
    void ramp(uint8_t goal, uint32_t passed);
    bool sound(uint32_t now) const;

    State state_;
    Reason reason_;
    uint32_t entered_ = 0;
    uint32_t last_step_ = 0;
    uint32_t left_level_ = 0;
    uint32_t pressed_at_ = 0;
    uint32_t stop_released_ = 0;
    uint32_t reset_held_ = 0;
    uint32_t called_[LEVELS] = {};
    uint32_t duty_ = 0; // in thousandths so a one millisecond step still counts
    uint8_t waiting_ = 0;
    uint8_t level_ = 0;
    uint8_t target_ = 0;
    uint8_t seconds_left_ = 0;
    int8_t direction_ = 0;
    int8_t sweep_ = 1; // the way it last travelled
    bool known_ = false;
    bool homing_moves_ = false;
    bool doors_open_ = true;
    bool locked_out_ = true;
    bool reset_ready_ = false;
    bool beep_ = false;
    Settled doors_{true};
    Settled load_{false};
    Settled stop_button_{true};
    Settled buttons_[LEVELS];
};

// two lines of 16 characters for the display
struct Text {
    char top[17];
    char bottom[17];
};

Text describe(const Lift &lift);

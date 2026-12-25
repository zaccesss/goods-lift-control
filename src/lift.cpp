#include "lift.hpp"

#include <string.h>

namespace {

constexpr uint8_t bit(uint8_t level) { return static_cast<uint8_t>(1u << level); }

uint8_t seconds(uint32_t length, uint32_t gone) {
    return gone >= length ? 0 : static_cast<uint8_t>((length - gone + 999) / 1000);
}

} // namespace

Lift::Lift(Reason stopped_because)
    : state_(stopped_because == Reason::None ? State::Homing : State::Stopped), reason_(stopped_because) {}

void Lift::enter(State next, uint32_t now) {
    state_ = next;
    entered_ = now;
    seconds_left_ = 0;
    direction_ = 0;
    duty_ = 0;
}

void Lift::stop(Reason why, uint32_t now) {
    reason_ = why;
    waiting_ = 0;
    known_ = false;
    reset_ready_ = false;
    stop_released_ = now;
    enter(State::Stopped, now);
}

void Lift::take_calls(uint8_t raw, uint32_t now) {
    for (uint8_t i = 0; i < LEVELS; i++) {
        const bool before = buttons_[i].value();
        if (buttons_[i].update(raw & bit(i), now, SETTLE_MS) && !before && state_ != State::Stopped) {
            // a second press for the same level joins the first and starts its time again
            waiting_ |= bit(i);
            called_[i] = now;
            pressed_at_ = now;
            beep_ = true;
        }
    }
}

void Lift::drop_old_calls(uint32_t now) {
    for (uint8_t i = 0; i < LEVELS; i++) {
        const bool being_served = state_ == State::Moving && i == target_;
        if ((waiting_ & bit(i)) && !being_served && now - called_[i] >= CALL_EXPIRES_MS) {
            waiting_ &= static_cast<uint8_t>(~bit(i));
        }
    }
}

// nearest call the way it is already going, the other way only when none is left
bool Lift::pick_target() {
    for (uint8_t turn = 0; turn < 2; turn++) {
        for (int8_t i = static_cast<int8_t>(level_ + sweep_); i >= 0 && i < LEVELS; i = static_cast<int8_t>(i + sweep_)) {
            if (waiting_ & bit(static_cast<uint8_t>(i))) {
                target_ = static_cast<uint8_t>(i);
                return true;
            }
        }
        if (state_ == State::Moving) {
            return false; // no turning round between levels
        }
        sweep_ = static_cast<int8_t>(-sweep_);
    }
    return false;
}

void Lift::ramp(uint8_t goal, uint32_t passed) {
    const uint32_t wanted = goal * 1000UL;
    if (duty_ < wanted) {
        // too little power only makes a motor hum so it starts at the slow speed
        const uint32_t from = duty_ < SLOW_DUTY * 1000UL ? SLOW_DUTY * 1000UL : duty_;
        const uint32_t next = from + passed * (FULL_DUTY * 1000UL / RAMP_UP_MS);
        duty_ = next > wanted ? wanted : next;
    } else {
        const uint32_t drop = passed * (FULL_DUTY * 1000UL / RAMP_DOWN_MS);
        duty_ = duty_ - wanted > drop ? duty_ - drop : wanted;
    }
}

// finds the bottom level, true once it is there
bool Lift::home(const Inputs &in, uint32_t now) {
    if (in.at_level & bit(0)) {
        level_ = 0;
        known_ = true;
        sweep_ = 1;
        return true;
    }
    if (!homing_moves_) {
        // the same warning as before any other move, nobody asked for this one
        if (now - entered_ < DOORS_SHUT_MS + WARNING_MS) {
            return false;
        }
        homing_moves_ = true;
        entered_ = now;
    }
    direction_ = -1;
    if (now - entered_ >= HOMING_LIMIT_MS) {
        stop(Reason::TookTooLong, now);
    }
    return false;
}

void Lift::travel(const Inputs &in, uint32_t now) {
    for (uint8_t i = 0; i < LEVELS; i++) {
        if (!(in.at_level & bit(i)) || i == level_) {
            continue;
        }
        if (i != level_ + sweep_) {
            stop(Reason::LevelSwitch, now);
            return;
        }
        level_ = i;
        left_level_ = now;
        if (i == target_) {
            waiting_ &= static_cast<uint8_t>(~bit(i));
            enter(State::Arrived, now);
            return;
        }
        break;
    }
    if (now - left_level_ >= LEVEL_LIMIT_MS) {
        stop(Reason::TookTooLong, now);
        return;
    }
    pick_target(); // a call for a level still ahead is picked up on the way
}

void Lift::locked(const Inputs &in, uint32_t now) {
    const bool clear = !stop_button_.value() && !in.emergency_stop;
    if (!clear) {
        stop_released_ = now;
    }
    const uint32_t free_for = now - stop_released_;
    locked_out_ = free_for < LOCKOUT_MS;
    if (locked_out_) {
        seconds_left_ = seconds(LOCKOUT_MS, free_for);
        reset_ready_ = false;
        reset_held_ = now;
        return;
    }
    // a button that was already held when the wait ended does not count
    if (!buttons_[0].value()) {
        reset_ready_ = true;
        reset_held_ = now;
    }
    seconds_left_ = seconds(RESET_HOLD_MS, now - reset_held_);
    if (doors_open_ || !reset_ready_) {
        reset_held_ = now;
        seconds_left_ = seconds(RESET_HOLD_MS, 0);
    } else if (now - reset_held_ >= RESET_HOLD_MS) {
        reason_ = Reason::None;
        homing_moves_ = false;
        enter(State::Homing, now);
    }
}

Outputs Lift::step(const Inputs &in, uint32_t now) {
    const uint32_t passed = now - last_step_;
    last_step_ = now;

    // an open door counts on the first reading, a closed one has to hold still for a second
    doors_open_ = doors_.update(in.door_open, now, DOORS_SHUT_MS) || in.door_open;
    const bool too_heavy = load_.update(in.overloaded, now, DOORS_SHUT_MS);
    stop_button_.update(in.emergency_stop, now, SETTLE_MS);
    take_calls(in.calls, now);
    drop_old_calls(now);

    if (in.emergency_stop && (state_ != State::Stopped || reason_ != Reason::EmergencyStop)) {
        stop(Reason::EmergencyStop, now);
    } else if (state_ != State::Stopped && (in.at_level & (in.at_level - 1))) {
        stop(Reason::LevelSwitch, now); // the cabin cannot be at two levels
    }

    uint8_t goal = 0;
    switch (state_) {
    case State::Homing:
        if (doors_open_) {
            enter(homing_moves_ ? State::DoorOpen : State::Homing, now);
            homing_moves_ = false;
        } else if (too_heavy && !homing_moves_) {
            enter(State::Overload, now);
        } else if (home(in, now)) {
            homing_moves_ = false;
            enter(State::Idle, now);
        }
        goal = SLOW_DUTY;
        break;

    case State::Idle:
        if (!(in.at_level & bit(level_))) {
            known_ = false; // the cabin was moved by hand or slipped
            homing_moves_ = false;
            enter(State::Homing, now);
        } else if (waiting_ & bit(level_)) {
            waiting_ &= static_cast<uint8_t>(~bit(level_));
            enter(State::Arrived, now);
        } else if (pick_target() && !doors_open_) {
            enter(too_heavy ? State::Overload : State::Warning, now);
        }
        break;

    case State::Warning:
        if (doors_open_ || !pick_target()) {
            enter(State::Idle, now);
        } else if (too_heavy) {
            enter(State::Overload, now);
        } else if (now - entered_ >= WARNING_MS) {
            enter(State::Moving, now);
            left_level_ = now;
        }
        break;

    case State::Moving:
        if (doors_open_) {
            known_ = false;
            enter(State::DoorOpen, now);
            break;
        }
        travel(in, now);
        if (state_ == State::Moving) {
            direction_ = sweep_;
            const bool next_is_target = target_ == level_ + sweep_;
            goal = next_is_target && now - left_level_ >= FULL_SPEED_MS ? SLOW_DUTY : FULL_DUTY;
        }
        break;

    case State::Arrived:
        seconds_left_ = seconds(DWELL_MS, now - entered_);
        if (now - entered_ >= DWELL_MS) {
            enter(State::Idle, now);
        }
        break;

    case State::DoorOpen:
        if (!doors_open_) {
            // it may have stopped between levels so it finds the bottom again and keeps its calls
            homing_moves_ = false;
            enter(State::Homing, now);
        }
        break;

    case State::Overload:
        if (!too_heavy) {
            enter(known_ ? State::Idle : State::Homing, now);
        }
        break;

    case State::Stopped:
        locked(in, now);
        break;
    }

    if (direction_) {
        ramp(goal, passed);
    }

    Outputs out{};
    out.direction = direction_;
    out.duty = direction_ ? static_cast<uint8_t>(duty_ / 1000) : 0;
    out.call_lights = waiting_;
    out.buzzer = sound(now);
    return out;
}

bool Lift::sound(uint32_t now) const {
    const uint32_t in_state = now - entered_;
    switch (state_) {
    case State::Warning:
        return in_state % 500 < 200;
    case State::Homing:
        return !homing_moves_ && !doors_open_ && in_state >= DOORS_SHUT_MS && in_state % 500 < 200;
    case State::Arrived:
        return in_state < 150 || (in_state >= 300 && in_state < 600);
    case State::Overload:
        return in_state % 1000 < 500;
    case State::Stopped:
        return now - stop_released_ < LOCKOUT_MS;
    default:
        return beep_ && now - pressed_at_ < 60;
    }
}

namespace {

void line(char *to, const char *text, uint8_t digit_at = 0xFF, uint8_t digit = 0) {
    strcpy(to, text);
    if (digit_at != 0xFF) {
        to[digit_at] = static_cast<char>('0' + digit);
    }
}

} // namespace

Text describe(const Lift &lift) {
    Text text{};
    switch (lift.state()) {
    case State::Homing:
        line(text.top, "Finding level 0");
        line(text.bottom, lift.doors_open() ? "Close the doors" : "Stand clear");
        break;
    case State::Idle:
        line(text.top, "Level 0", 6, lift.level());
        line(text.bottom, !lift.doors_open() ? "Ready" : lift.waiting() ? "Close the doors" : "Door open");
        break;
    case State::Warning:
        line(text.top, "Going to level 0", 15, lift.target());
        line(text.bottom, "Stand clear");
        break;
    case State::Moving:
        line(text.top, lift.target() > lift.level() ? "Going up" : "Going down");
        line(text.bottom, "To level 0", 9, lift.target());
        break;
    case State::Arrived:
        line(text.top, "Level 0", 6, lift.level());
        line(text.bottom, lift.doors_open() ? "Door open" : "Open the door");
        break;
    case State::DoorOpen:
        line(text.top, "Door opened");
        line(text.bottom, "Close the doors");
        break;
    case State::Overload:
        line(text.top, "Too heavy");
        line(text.bottom, "Take some off");
        break;
    case State::Stopped:
        line(text.top, lift.reason() == Reason::EmergencyStop ? "Emergency stop"
                       : lift.reason() == Reason::TookTooLong ? "Lift is stuck"
                       : lift.reason() == Reason::LevelSwitch ? "Level switch bad"
                                                              : "Board restarted");
        if (lift.stop_held()) {
            line(text.bottom, "Release the stop");
        } else if (lift.locked_out()) {
            line(text.bottom, "Wait 0 s", 5, lift.seconds_left());
        } else if (lift.doors_open()) {
            line(text.bottom, "Close the doors");
        } else {
            line(text.bottom, "Hold call 0: 0 s", 13, lift.seconds_left());
        }
        break;
    }
    return text;
}

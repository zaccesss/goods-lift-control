#include <cmath>
#include <cstring>
#include <random>
#include <vector>

#include "../src/lift.hpp"
#include "check.hpp"

namespace {

constexpr double SPACING = 800;   // millimetres between levels
constexpr double TOP_SPEED = 0.1; // millimetres per millisecond at full power

// a lift shaft: the rules turn the motor, the cabin moves, its switches answer
struct Shaft {
    explicit Shaft(double start = 0, Reason reason = Reason::None, uint32_t clock = 0)
        : lift(reason), height(start), now(clock) {}

    Lift lift;
    Inputs in{};
    Outputs out{};
    double height;
    uint32_t now;
    bool jammed = false;
    std::vector<int> visited;

    void run(uint32_t ms) {
        for (uint32_t i = 0; i < ms; i++) {
            in.at_level = 0;
            for (int level = 0; level < LEVELS; level++) {
                if (std::fabs(height - level * SPACING) < 6) {
                    in.at_level |= static_cast<uint8_t>(1u << level);
                }
            }
            const State before = lift.state();
            const uint8_t power_before = out.duty;
            out = lift.step(in, now++);
            if (lift.state() == State::Arrived && before != State::Arrived) {
                visited.push_back(lift.level());
            }

            // true in every state of every test
            const bool moving = out.direction != 0 && out.duty != 0;
            CHECK(!moving || (!in.door_open && !in.emergency_stop));
            CHECK(!moving || lift.state() == State::Moving || lift.state() == State::Homing);
            CHECK(out.duty <= power_before + SLOW_DUTY + 1); // never a jump to full power
            const Text text = describe(lift);
            CHECK(std::strlen(text.top) <= 16 && std::strlen(text.bottom) <= 16);

            if (!jammed) {
                height += out.direction * (out.duty / 255.0) * TOP_SPEED;
            }
            CHECK(height > -10 && height < (LEVELS - 1) * SPACING + 10);
        }
    }
    bool until(State state, uint32_t limit) {
        for (uint32_t i = 0; i < limit && lift.state() != state; i++) {
            run(1);
        }
        return lift.state() == state;
    }
    void call(int level) {
        in.calls = static_cast<uint8_t>(1u << level);
        run(50);
        in.calls = 0;
        run(50);
    }
    void ready() {
        run(2000);
        CHECK(until(State::Idle, HOMING_LIMIT_MS + 10000));
    }
    void reset() {
        in.emergency_stop = false;
        in.door_open = false;
        run(LOCKOUT_MS + 1100);
        in.calls = 1;
        run(RESET_HOLD_MS + 100);
        in.calls = 0;
        run(50);
    }
};

void finds_the_bottom_first() {
    Shaft s(SPACING * 0.6);
    s.run(DOORS_SHUT_MS + WARNING_MS - 100);
    CHECK(s.out.direction == 0);
    CHECK(s.until(State::Idle, HOMING_LIMIT_MS));
    CHECK(s.lift.level() == 0);
    CHECK(s.height < 10);
}

void answers_a_call() {
    Shaft s;
    s.ready();
    s.call(1);
    CHECK(s.out.call_lights == 2);
    CHECK(s.until(State::Moving, 5000));
    s.run(100);
    CHECK(s.out.duty < FULL_DUTY); // soft start
    s.run(RAMP_UP_MS);
    CHECK(s.out.duty == FULL_DUTY);
    s.run(FULL_SPEED_MS);
    CHECK(s.out.duty == SLOW_DUTY); // slows before it gets there
    CHECK(s.until(State::Arrived, 15000));
    CHECK(s.lift.level() == 1);
    CHECK(s.out.call_lights == 0);
    CHECK(std::fabs(s.height - SPACING) < 7);
}

void nothing_moves_with_a_door_open() {
    Shaft s;
    s.ready();
    s.in.door_open = true;
    s.call(1);
    s.run(30000);
    CHECK(s.height < 1);
    CHECK(std::strcmp(describe(s.lift).bottom, "Close the doors") == 0);
    s.in.door_open = false;
    CHECK(s.until(State::Arrived, 40000)); // the call was kept
    CHECK(s.lift.level() == 1);
}

void door_opening_on_the_way_stops_it() {
    Shaft s;
    s.ready();
    s.call(1);
    CHECK(s.until(State::Moving, 5000));
    s.run(3000);
    s.in.door_open = true;
    s.run(1);
    CHECK(s.out.direction == 0);
    CHECK(s.lift.state() == State::DoorOpen);
    s.run(5000);
    s.in.door_open = false;
    CHECK(s.until(State::Arrived, 90000));
    CHECK(s.lift.level() == 1);
}

void emergency_stop_is_latched() {
    Shaft s;
    s.ready();
    s.call(1);
    CHECK(s.until(State::Moving, 5000));
    s.run(3000);
    s.in.emergency_stop = true;
    s.run(1);
    CHECK(s.out.direction == 0);
    CHECK(s.out.call_lights == 0);
    s.run(1000);
    s.in.emergency_stop = false;
    s.run(1000);
    s.call(0); // too short and during the wait
    s.call(1);
    s.run(60000);
    CHECK(s.lift.state() == State::Stopped);
    CHECK(s.out.call_lights == 0);
    s.reset();
    CHECK(s.lift.state() == State::Homing);
    CHECK(s.until(State::Idle, HOMING_LIMIT_MS));
}

void a_held_button_does_not_reset() {
    Shaft s;
    s.ready();
    s.in.emergency_stop = true;
    s.in.calls = 1;
    s.run(100);
    s.in.emergency_stop = false;
    s.run(60000);
    CHECK(s.lift.state() == State::Stopped);
}

void too_heavy_does_not_move() {
    Shaft s;
    s.ready();
    s.in.overloaded = true;
    s.run(1500);
    s.call(1);
    s.run(10000);
    CHECK(s.lift.state() == State::Overload);
    CHECK(s.height < 1);
    s.in.overloaded = false;
    CHECK(s.until(State::Arrived, 40000));
}

void a_jam_is_noticed() {
    Shaft s;
    s.ready();
    s.call(1);
    s.jammed = true;
    CHECK(s.until(State::Stopped, 30000));
    CHECK(s.lift.reason() == Reason::TookTooLong);
}

void a_bad_level_switch_is_noticed() {
    Lift lift;
    Inputs in{};
    in.at_level = 3;
    lift.step(in, 0);
    CHECK(lift.state() == State::Stopped);
    CHECK(lift.reason() == Reason::LevelSwitch);
}

void a_switch_out_of_order_is_noticed() {
    if (LEVELS < 5) {
        return;
    }
    Shaft s;
    s.ready();
    s.call(4);
    CHECK(s.until(State::Moving, 5000));
    s.run(1000);
    s.height = 3 * SPACING; // the level 3 switch closes although levels 1 and 2 never did
    s.run(1);
    CHECK(s.lift.state() == State::Stopped);
    CHECK(s.lift.reason() == Reason::LevelSwitch);
}

void old_calls_are_dropped() {
    Shaft s;
    s.ready();
    s.in.door_open = true;
    s.call(1);
    s.run(CALL_EXPIRES_MS - 1000);
    CHECK(s.out.call_lights == 2);
    s.call(1); // asks again so the time starts again
    s.run(CALL_EXPIRES_MS - 1000);
    CHECK(s.out.call_lights == 2);
    s.run(2000);
    CHECK(s.out.call_lights == 0);
}

void restart_on_the_way_needs_a_reset() {
    Shaft s(SPACING / 2, Reason::Restarted);
    s.run(60000);
    CHECK(s.lift.state() == State::Stopped);
    s.reset();
    CHECK(s.until(State::Idle, HOMING_LIMIT_MS));
}

void clock_can_wrap_round() {
    // the millisecond count goes back to zero after 49.7 days
    Shaft s(0, Reason::None, UINT32_MAX - 8000);
    s.ready();
    s.call(1);
    CHECK(s.until(State::Arrived, 40000));
}

void serves_calls_on_the_way() {
    if (LEVELS < 5) {
        return;
    }
    Shaft s;
    s.ready();
    s.call(3);
    CHECK(s.until(State::Moving, 5000));
    s.run(9000); // past level 0, on the way to 1 or 2
    s.call(0);   // behind it so it waits
    s.call(2);   // ahead of it so it goes first
    s.call(4);
    s.run(200000);
    const std::vector<int> wanted{2, 3, 4, 0};
    CHECK(s.visited == wanted);
}

// hours of people pressing everything, the checks in run() hold at each millisecond
void random_use(unsigned seed) {
    std::mt19937 random(seed);
    const auto chance = [&random](unsigned one_in) { return random() % one_in == 0; };
    Shaft s(SPACING * (random() % 100) / 100.0);
    unsigned arrivals = 0;
    for (int i = 0; i < 3000; i++) {
        if (chance(3)) {
            s.call(static_cast<int>(random() % LEVELS));
        }
        s.in.door_open = s.in.door_open ? !chance(2) : chance(15);
        s.in.overloaded = s.in.overloaded ? !chance(2) : chance(30);
        if (chance(100)) {
            s.in.emergency_stop = true;
            s.run(random() % 3000 + 1);
            s.reset();
        } else if (s.lift.state() == State::Stopped) {
            s.reset();
        }
        s.run(random() % 1500 + 1);
        arrivals = static_cast<unsigned>(s.visited.size());
    }
    CHECK(arrivals > 20);
}

} // namespace

int main() {
    finds_the_bottom_first();
    answers_a_call();
    nothing_moves_with_a_door_open();
    door_opening_on_the_way_stops_it();
    emergency_stop_is_latched();
    a_held_button_does_not_reset();
    too_heavy_does_not_move();
    a_jam_is_noticed();
    a_bad_level_switch_is_noticed();
    a_switch_out_of_order_is_noticed();
    old_calls_are_dropped();
    restart_on_the_way_needs_a_reset();
    clock_can_wrap_round();
    serves_calls_on_the_way();
    for (unsigned seed = 1; seed <= 4; seed++) {
        random_use(seed);
    }
    std::printf("%d levels, ", LEVELS);
    return report("rules");
}

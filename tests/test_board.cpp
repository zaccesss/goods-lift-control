#include "board.hpp"
#include "check.hpp"

// runs the real program on a simulated Uno, pressing its pins and reading its display

namespace {

enum Pin {
    Light0 = 0,
    Light1 = 1,
    Call0 = 2,
    Call1 = 3,
    Level0 = 4,
    Level1 = 5,
    InnerDoor = 6,
    OuterDoor = 7,
    Stop = 8,
    Speed = 9,
    Up = 10,
    Down = 11,
    Buzzer = 12,
    Load = 13,
};

void at(Board &board, int level) {
    board.set(Level0, level != 0);
    board.set(Level1, level != 1);
}

void idle_inputs(Board &board) {
    board.set(Call0, true);
    board.set(Call1, true);
    board.set(InnerDoor, false);
    board.set(OuterDoor, false);
    board.set(Stop, false);
    board.set(Load, false);
}

void call(Board &board, int pin) {
    board.set(pin, false);
    board.run_ms(50);
    board.set(pin, true);
}

bool motor_on(Board &board) { return board.get(Up) || board.get(Down); }

void reset(Board &board) {
    idle_inputs(board);
    board.run_ms(5100);
    board.set(Call0, false);
    board.run_ms(3200);
    board.set(Call0, true);
}

} // namespace

int main(int argc, char **argv) {
    if (argc < 2) {
        return 2;
    }
    Board board(argv[1]);
    idle_inputs(board);
    at(board, 0);
    board.run_ms(1300);
    CHECK(board.line(0) == "Level 0");
    CHECK(board.line(1) == "Ready");
    CHECK(!motor_on(board));

    // a journey up
    call(board, Call1);
    CHECK(board.get(Light1));
    board.run_ms(100);
    CHECK(board.line(0) == "Going to level 1");
    CHECK(!motor_on(board));
    board.wait(Up, true, 16000ull * 3000);
    CHECK(board.get(Up) && !board.get(Down));
    at(board, -1);
    board.run_ms(1);
    const double starting = board.power();
    board.run_ms(1500);
    const double running = board.power();
    board.run_ms(6500);
    const double slowing = board.power();
    std::printf("power: %.0f%% starting, %.0f%% running, %.0f%% near the level\n", starting * 100, running * 100, slowing * 100);
    CHECK(starting > 0.35 && starting < 0.6);
    CHECK(running > 0.98);
    CHECK(slowing > 0.35 && slowing < 0.45);
    CHECK(board.line(0) == "Going up");
    at(board, 1);
    const double braking = board.wait(Up, false, 16000 * 100) / 16000.0;
    std::printf("stopped %.2f ms after the level switch\n", braking);
    CHECK(braking < 2);
    board.run_ms(1);
    CHECK(!board.get(Light1));
    board.run_ms(100);
    CHECK(board.line(0) == "Level 1");
    CHECK(board.line(1) == "Open the door");
    board.run_ms(5200);

    // the slowest answer to the stop button and to each door, tried at many points of the loop
    uint64_t slowest = 0;
    int target = 0;
    for (int i = 0; i < 12; i++) {
        call(board, target ? Call1 : Call0);
        board.wait(target ? Up : Down, true, 16000ull * 4000);
        CHECK(motor_on(board));
        at(board, -1);
        board.run_cycles(16000ull * 40 + static_cast<uint64_t>(i) * 1237);
        const int cause = i % 3 == 0 ? Stop : i % 3 == 1 ? InnerDoor : OuterDoor;
        board.set(cause, true);
        const uint64_t took = board.wait(target ? Up : Down, false, 16000);
        slowest = took > slowest ? took : slowest;
        CHECK(!motor_on(board));
        board.run_ms(50);
        CHECK(!motor_on(board));
        CHECK(!board.get(Speed) && board.power() == 0);
        CHECK(board.line(0) == (cause == Stop ? "Emergency stop" : "Door opened"));
        at(board, 0);
        if (cause == Stop) {
            CHECK(board.get(Buzzer));
            CHECK(board.line(1) == "Release the stop");
            reset(board);
        } else {
            board.set(cause, false);
        }
        target = 1;
        board.run_ms(1300);
        if (cause != Stop) {
            board.run_ms(100); // the call that was kept sets off again by itself
            CHECK(board.get(Light1) || i == 0);
            board.set(Stop, true);
            board.run_ms(50);
            reset(board);
            board.run_ms(100);
        }
        CHECK(board.line(0) == "Level 0");
    }
    std::printf("slowest stop %.2f us\n", slowest / 16.0);
    CHECK(slowest < 16 * 100);

    // a main loop that hangs is caught by the watchdog, which leaves the lift stopped
    call(board, Call1);
    board.wait(Up, true, 16000ull * 4000);
    board.run_ms(100);
    CHECK(motor_on(board));
    board.hang();
    const double caught = board.wait(Up, false, 16000ull * 1000) / 16000.0;
    std::printf("watchdog took the motor off after %.0f ms\n", caught);
    CHECK(caught < 300);
    idle_inputs(board);
    board.run_ms(300);
    CHECK(!motor_on(board));
    CHECK(board.line(0) == "Board restarted");

    // a second restart while it waits for a person changes nothing. It used to come back and look for the bottom level by itself
    board.hang();
    board.run_ms(300);
    idle_inputs(board); // the simulated pins forget what is wired to them when the chip resets
    at(board, -1);
    board.run_ms(300);
    CHECK(board.line(0) == "Board restarted");
    board.run_ms(8000);
    CHECK(!motor_on(board));
    CHECK(board.power() == 0);

    // a restart with nothing wrong is an ordinary start
    at(board, 0);
    reset(board);
    board.run_ms(1300);
    CHECK(board.line(0) == "Level 0");
    board.hang();
    board.run_ms(300);
    idle_inputs(board);
    at(board, 0);
    board.run_ms(1400);
    CHECK(board.line(0) == "Level 0");

    return report("board");
}

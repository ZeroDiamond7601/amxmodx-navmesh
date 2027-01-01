#pragma once
#include <cstdint>

namespace feasibility {

// A trial consumes ordered millisecond commands, independent of frame grouping.
// The caller owns the chosen physics adapter and supplies support after each step.
struct CommandClock {
    uint32_t elapsed = 0, ordinal = 0, buttons = 0;
    unsigned presses = 0, releases = 0, jumps = 0;
    bool step(uint32_t ms, uint32_t held, bool supported) {
        if (!ms || ms > 250 || elapsed > UINT32_MAX - ms) return false;
        const auto down = held & ~buttons;
        const auto up = buttons & ~held;
        elapsed += ms;
        ++ordinal;
        if (down) ++presses;
        if (up) ++releases;
        if (supported && (down & 2u)) ++jumps;
        buttons = held;
        return true;
    }
};

// Scoped to one controlled encounter. Commit before notifying a listener.
struct Impact {
    bool committed = false, lethal = false;
    template<class Notify>
    bool apply(float& health, int damage, bool permitted, Notify notify) {
        if (committed || !permitted || damage <= 0 || !(health > 0)) return false;
        committed = true;
        lethal = health <= damage;
        health = lethal ? 0.0f : health - damage;
        notify(lethal);
        return true;
    }
};
} // namespace feasibility

#include "../fixtures/map_fixture.h"
#include "integration/engine/trial_commands.h"
using namespace feasibility;

int main() try {
    struct Command { unsigned ms, held; bool ground; };
    const Command course[] = {{8,2,true},{8,0,false},{16,4,false},{32,0,false},
                              {8,2,true},{8,0,false},{80,1,false},{16,0,true}};
    for (int group : {1, 2, 4, 8}) {
        CommandClock clock;
        for (int frame = 0; frame < 8; frame += group) {
            for (int i = frame; i < frame + group; ++i) {
                auto command = course[i];
                CHECK(clock.step(command.ms, command.held, command.ground));
            }
        }
        CHECK(!clock.step(0, 0, true) && !clock.step(251, 0, true));
        CHECK(clock.ordinal == 8 && clock.elapsed == 176 && clock.buttons == 0);
        CHECK(clock.jumps == 2 && clock.presses == 4 && clock.releases == 4);
    }
    float health = 20;
    unsigned deaths = 0, notices = 0;
    Impact first, second;
    auto listener = [&](bool killed) {
        ++notices;
        if (killed) ++deaths;
        CHECK(!first.apply(health, 10, true, [](bool) {}));
    };
    CHECK(!first.apply(health, 10, false, listener) && health == 20);
    CHECK(first.apply(health, 10, true, listener) && health == 10);
    CHECK(second.apply(health, 50, true, listener) && health == 0);
    CHECK(!second.apply(health, 50, true, listener));
    CHECK(deaths == 1 && notices == 2);
    return 0;
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

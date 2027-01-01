#include "../fixtures/map_fixture.h"
#include "integration/engine/entity_probe.h"

namespace {
edict_t slots[36]{};
int creates = 0, removes = 0, placements = 0;
bool blocked = false;
enum class Trial { Normal, Client, Rejected, Reused, ClientFlag };
Trial trial = Trial::Normal;

void exercise() {
    globalvars_t globals{};
    globals.maxClients = 32;
    globals.maxEntities = 36;
    for (int i = 1; i <= 32; ++i) {
        slots[i].serialnumber = 100 + i;
        slots[i].v.flags = FL_CLIENT;
    }
    for (int i = 33; i < 36; ++i) slots[i].free = true;
    enginefuncs_t engine{};
    DLL_FUNCTIONS game{};
    feasibility::EntityProbe probe(engine, game, globals);
    const float start[] = {8, 16, 48};
    CHECK(!probe.create(start, 0));
    engine.pfnNumberOfEntities = []() {
        int count = 0;
        for (const auto& e : slots) if (!e.free) ++count;
        return count;
    };
    engine.pfnPEntityOfEntIndex = [](int index) { return &slots[index]; };
    engine.pfnIndexOfEdict = [](const edict_t* e) { return static_cast<int>(e - slots); };
    engine.pfnTraceHull = [](const float*, const float*, int ignore, int hull, edict_t*, TraceResult* tr) {
        CHECK(!ignore && hull == 1);
        tr->fStartSolid = blocked;
        tr->flFraction = 12.0f / 64;
        tr->vecPlaneNormal[2] = 1;
        tr->vecEndPos[0] = 8;
        tr->vecEndPos[1] = 16;
        tr->vecEndPos[2] = 36;
        tr->pHit = slots;
    };
    engine.pfnAllocString = [](const char* name) {
        CHECK(std::strcmp(name, "info_target") == 0);
        return -13; // GoldSrc string offsets may be signed.
    };
    engine.pfnCreateNamedEntity = [](int id) {
        CHECK(id == -13);
        ++creates;
        if (trial == Trial::Client) return &slots[32];
        auto& e = slots[33];
        CHECK(e.free);
        ++e.serialnumber;
        e.free = false;
        e.v.flags = 0;
        return &e;
    };
    game.pfnSpawn = [](edict_t* e) {
        CHECK(e == &slots[33]);
        if (trial == Trial::Reused) ++e->serialnumber;
        if (trial == Trial::ClientFlag) e->v.flags = FL_FAKECLIENT;
        return trial == Trial::Rejected ? -1 : 0;
    };
    engine.pfnSetSize = [](edict_t* e, const float* low, const float* high) {
        CHECK(e == &slots[33] && low[2] == -36 && high[2] == 36);
    };
    engine.pfnSetOrigin = [](edict_t* e, const float* position) {
        CHECK(e == &slots[33] && position[2] == 36);
        ++placements;
    };
    engine.pfnRemoveEntity = [](edict_t* e) {
        CHECK(e == &slots[33] && e->v.flags == 0);
        e->v.flags = FL_KILLME;
        ++removes;
    };
    CHECK(!probe.create(start, 3));
    blocked = true;
    CHECK(!probe.create(start, 0) && creates == 0);
    blocked = false;
    trial = Trial::Client;
    CHECK(!probe.create(start, 0) && !probe.charged());
    trial = Trial::Reused;
    CHECK(!probe.create(start, 0) && !probe.charged());
    slots[33].free = true;
    trial = Trial::ClientFlag;
    CHECK(!probe.create(start, 0) && probe.charged() && removes == 0);
    slots[33].free = true;
    trial = Trial::Rejected;
    CHECK(!probe.create(start, 0) && removes == 1 && placements == 0);
    CHECK(probe.charged());
    slots[33].free = true;
    trial = Trial::Normal;
    CHECK(probe.create(start, 2) && probe.alive() && placements == 1);
    CHECK(engine.pfnNumberOfEntities() == 34);
    probe.remove();
    probe.remove();
    CHECK(!probe.alive() && probe.charged() && removes == 2);
    CHECK(!probe.create(start, 0));
    slots[33].free = true;
    CHECK(!probe.charged() && probe.create(start, 0));
    ++slots[33].serialnumber; // external removal followed by immediate reuse
    probe.remove();
    CHECK(!probe.alive() && !probe.charged() && removes == 2);
    slots[33].free = true;
    CHECK(engine.pfnNumberOfEntities() == 33);
    for (int i = 1; i <= 32; ++i) {
        CHECK(!slots[i].free && slots[i].serialnumber == 100 + i && slots[i].v.flags == FL_CLIENT);
    }
}
}

int main() try {
    exercise();
    return 0;
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}

#pragma once

#include <cmath>
#include "amxxmodule.h"

namespace feasibility {

// One experimental entity per trial. Owner polls after removal until the
// original serial is gone. Never follow an index into a replacement entity.
class EntityProbe {
public:
    EntityProbe(const enginefuncs_t& engine, const DLL_FUNCTIONS& game, const globalvars_t& globals)
        : engine(engine), game(game), globals(globals) {}
    EntityProbe(const EntityProbe&) = delete;
    EntityProbe& operator=(const EntityProbe&) = delete;

    const char* stage = "admission";
    bool charged() {
        if (busy) return true;
        if (!original()) index = 0;
        return index != 0;
    }

    edict_t* entity() const { return !busy && !retiring ? usable() : nullptr; }

    bool alive() const {
        return !busy && !retiring && usable();
    }

    void remove() {
        if (busy || retiring || !index) return;
        busy = true;
        retire();
        busy = false;
    }

    bool create(const float (&start)[3], int reserve) {
        if (charged() || reserve < 0 || globals.maxClients < 1 ||
            globals.maxEntities <= globals.maxClients || !engine.pfnNumberOfEntities ||
            !engine.pfnTraceHull || !engine.pfnCreateNamedEntity || !engine.pfnAllocString ||
            !engine.pfnIndexOfEdict || !engine.pfnPEntityOfEntIndex || !engine.pfnRemoveEntity ||
            !engine.pfnSetOrigin || !engine.pfnSetSize || !game.pfnSpawn) return false;
        for (float value : start) if (!std::isfinite(value)) return false;
        busy = true;
        const bool ok = attempt(start, reserve);
        if (!ok && index) retire();
        busy = false;
        return ok;
    }

private:
    edict_t* original() const {
        if (index <= globals.maxClients || index >= globals.maxEntities) return nullptr;
        auto* e = engine.pfnPEntityOfEntIndex(index);
        return e && !e->free && e->serialnumber == serial ? e : nullptr;
    }

    edict_t* usable() const {
        auto* e = original();
        return e && !(e->v.flags & (FL_CLIENT | FL_FAKECLIENT | FL_KILLME)) ? e : nullptr;
    }

    void retire() {
        retiring = true;
        if (auto* e = usable()) engine.pfnRemoveEntity(e);
    }

    bool attempt(const float* start, int reserve) {
        const int count = engine.pfnNumberOfEntities();
        if (count < 0 || count >= globals.maxEntities || globals.maxEntities - count <= reserve)
            return false;
        const float end[] = {start[0], start[1], start[2] - 64.0f};
        stage = "trace";
        TraceResult ground{};
        engine.pfnTraceHull(start, end, 0, 1, nullptr, &ground);
        if (ground.fAllSolid || ground.fStartSolid || !(ground.flFraction >= 0 && ground.flFraction < 1) ||
            !(ground.vecPlaneNormal[2] >= 0.7f) || !ground.pHit ||
            engine.pfnIndexOfEdict(ground.pHit) != 0) return false;
        for (int i = 0; i < 3; ++i) if (!std::isfinite(ground.vecEndPos[i])) return false;
        stage = "classname";
        const int classname = engine.pfnAllocString("info_target");
        if (classname == 0) return false;
        stage = "create";
        auto* entity = engine.pfnCreateNamedEntity(classname);
        if (!entity || entity->free || (entity->v.flags & (FL_CLIENT | FL_FAKECLIENT))) return false;
        stage = "index";
        const int id = engine.pfnIndexOfEdict(entity);
        if (id <= globals.maxClients || id >= globals.maxEntities ||
            engine.pfnPEntityOfEntIndex(id) != entity) return false;
        index = id;
        serial = entity->serialnumber;
        retiring = false;
        stage = "game spawn";
        if (!usable() || game.pfnSpawn(entity) != 0 || !usable()) return false;
        const float mins[] = {-16, -16, -36}, maxs[] = {16, 16, 36};
        engine.pfnSetSize(entity, mins, maxs);
        if (!usable()) return false;
        engine.pfnSetOrigin(entity, ground.vecEndPos);
        return usable() != nullptr;
    }

    const enginefuncs_t& engine;
    const DLL_FUNCTIONS& game;
    const globalvars_t& globals;
    int index = 0;
    int serial = 0;
    bool busy = false;
    bool retiring = false;
};

} // namespace feasibility

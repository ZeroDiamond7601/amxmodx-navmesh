#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include <vector>
#include "../../amxx/amxx_api.h"
#include "entity_probe.h"
#include "model_probe.h"
#include "live_trial.h"
#include "trial_commands.h"
#include "usercmd.h"

namespace trial {
namespace {
constexpr const char* sound = "weapons/knife_slash1.wav";
constexpr const char* model = "models/hostage.mdl";
constexpr const char* playerModel = "models/player/gign/gign.mdl";
using Body = feasibility::EntityProbe;
using Profile = feasibility::ModelProbe::Profile;

struct Run {
    int mode = 0, tick = 0, baseline = 0, touches = 0, sent = 0, skipped = 0;
    int commands = 0, edges = 0, observations = 0, hits = 0, cues = 0;
    bool audio = false;
    feasibility::Impact impact;
    std::array<feasibility::CommandClock, 33> clocks{};
    Profile ordinary, player;
    std::unique_ptr<feasibility::ModelProbe> registry;
    std::array<std::unique_ptr<Body>, 4> bodies;
    std::array<float, 1024> intervals{};
    std::array<int, 33> serials{};
    std::array<unsigned, 33> buttons{};
    std::array<bool, 33> seen{};
};
Run run;

Profile inspect(feasibility::ModelProbe& registry, const char* name) {
    char path[1024]{};
    MF_BuildPathnameR(path, sizeof(path)-1, "%s", name);
    auto input = mapio::openFile(path);
    auto profile = registry.prepare(name, input.data, "idle1", "walk");
    std::fprintf(stderr, "[trial] model=%s index=%d idle=%d walk=%d reason=%s\n",
        name, profile.model, profile.idle, profile.movement, profile.reason);
    return profile;
}

int id(const edict_t* e) { return e ? g_engfuncs.pfnIndexOfEdict(e) : -1; }

bool owned(const edict_t* e) {
    for (auto& body : run.bodies)
        if (body && e && body->entity() == e) return true;
    return false;
}

void spawn(int slot, const float (&start)[3]) {
    auto& body = run.bodies[slot];
    if (!body) body = std::make_unique<Body>(g_engfuncs, *MDLL_FUNC, *gpGlobals);
    if (!body->create(start, 64)) {
        std::fprintf(stderr, "[trial] placement rejected at %s\n", body->stage);
        return;
    }
    auto* e = body->entity();
    if (!e) return;
    const bool player = run.player.ready() && (run.mode == 6 || slot % 2);
    const auto& profile = player ? run.player : run.ordinary;
    g_engfuncs.pfnSetModel(e, player ? playerModel : model);
    if (!body->alive()) return;
    e->v.movetype = run.mode == 3 ? MOVETYPE_NONE : MOVETYPE_STEP;
    e->v.solid = SOLID_SLIDEBOX;
    e->v.sequence = profile.idle;
    e->v.animtime = gpGlobals->time;
    e->v.framerate = e->v.scale = 1;
    e->v.health = 100;
    e->v.takedamage = DAMAGE_NO; // Only the controlled trial ledger changes health.
    const float low[] = {-16,-16,-36}, high[] = {16,16,36};
    g_engfuncs.pfnSetSize(e, low, high);
    if (!body->alive()) return;
    g_engfuncs.pfnSetOrigin(e, e->v.origin);
    if (!body->alive()) return;
    std::fprintf(stderr, "[trial] spawn index=%d serial=%d clients=%d count=%d move=%d solid=%d flags=%d xyz=%.2f,%.2f,%.2f\n",
        id(e), e->serialnumber, gpGlobals->maxClients, g_engfuncs.pfnNumberOfEntities(),
        e->v.movetype, e->v.solid, e->v.flags, e->v.origin.x, e->v.origin.y, e->v.origin.z);
}

void place() {
    const int target = run.mode == 4 || run.mode == 5 ? 4 : 1;
    int count = 0;
    edict_t* marker = nullptr;
    for (int attempt = 0; attempt < 32 && count < target; ++attempt) {
        marker = g_engfuncs.pfnFindEntityByString(marker, "classname", "info_player_start");
        if (!marker) break;
        const float point[] = {marker->v.origin.x, marker->v.origin.y, marker->v.origin.z + 12};
        spawn(count, point);
        if (!run.bodies[count]->alive()) continue;
        ++count;
        if (run.mode == 4) {
            for (int i = 1; i < 4; ++i) {
                const float nearby[] = {point[0] - (i%2)*48, point[1] - (i/2)*48, point[2]};
                spawn(i, nearby);
                if (run.bodies[i]->alive()) ++count;
            }
            break;
        }
    }
    std::fprintf(stderr, "[trial] mode=%d placed=%d requested=%d baseline=%d\n", run.mode, count, target, run.baseline);
}

void rays(edict_t* actor) {
    const auto origin = actor->v.origin;
    for (int z : {28, 6, -22, 48}) {
        const float a[] = {origin.x - 64, origin.y, origin.z + z};
        const float b[] = {origin.x + 64, origin.y, origin.z + z};
        TraceResult hit{};
        g_engfuncs.pfnTraceLine(a, b, 0, nullptr, &hit);
        std::fprintf(stderr, "[trial] ray frame=%d z=%d first=%d group=%d fraction=%.3f\n",
            run.tick, z, id(hit.pHit), hit.iHitgroup, hit.flFraction);
    }
}

void move(Body& body) {
    auto* actor = body.entity();
    if (!actor) return;
    auto& v = actor->v;
    if (run.tick == 8 || run.tick == 36) rays(actor);
    if (run.tick == 12) {
        v.angles.y = 90;
        v.sequence = (run.mode == 6 ? run.player : run.ordinary).sequence(true);
        v.animtime = gpGlobals->time;
    }
    const float x = run.tick >= 12 && run.tick < 30 ? 80.0f : 0.0f;
    const float y = run.tick >= 30 && run.tick < 45 ? 60.0f : 0.0f;
    if (run.mode == 2 || run.mode == 6) {
        v.velocity.x = x; v.velocity.y = y;
        if (run.tick == 46 && (v.flags & FL_ONGROUND)) {
            v.flags &= ~FL_ONGROUND;
            v.velocity.z = 160;
        }
    } else if (run.mode == 3) {
        const float dt = std::min(0.05f, gpGlobals->frametime);
        const float end[] = {v.origin.x + x * dt, v.origin.y + y * dt, v.origin.z};
        TraceResult sweep{};
        g_engfuncs.pfnTraceHull(v.origin, end, 0, 1, actor, &sweep);
        if (!sweep.fStartSolid && !sweep.fAllSolid && body.alive())
            g_engfuncs.pfnSetOrigin(actor, sweep.vecEndPos);
    }
    if (!body.alive()) return;
    if (run.tick == 45) {
        v.sequence = (run.mode == 6 ? run.player : run.ordinary).idle;
        v.animtime = gpGlobals->time;
    }
    if (run.tick <= 70 && (run.mode == 2 || run.mode == 3 || run.mode == 6))
        std::fprintf(stderr, "[trial] motion frame=%d dt=%.5f xyz=%.2f,%.2f,%.2f velocity=%.1f,%.1f,%.1f support=%d seq=%d\n",
            run.tick, gpGlobals->frametime, v.origin.x,v.origin.y,v.origin.z,v.velocity.x,
            v.velocity.y,v.velocity.z,id(v.groundentity),v.sequence);
    if (run.mode == 6 && run.tick == 32 && run.player.attachment && g_engfuncs.pfnGetAttachment) {
        float position[3]{}, angles[3]{};
        g_engfuncs.pfnGetAttachment(actor, 0, position, angles);
        std::fprintf(stderr, "[trial] attachment=0 xyz=%.2f,%.2f,%.2f\n", position[0],position[1],position[2]);
    }
    if (run.mode == 6 && (run.tick == 50 || run.tick == 54 || run.tick == 68)) {
        const int sequence = run.tick == 68 ? run.player.death : run.player.attack;
        v.sequence = sequence >= 0 ? sequence : run.player.idle;
        v.animtime = gpGlobals->time;
        v.frame = 0;
        std::fprintf(stderr, "[trial] presentation tick=%d sequence=%d\n", run.tick,v.sequence);
    }
    if ((run.tick == 50 || run.tick == 54) && run.audio && !run.cues) {
        ++run.cues;
        g_engfuncs.pfnEmitSound(actor, 1, sound, 0.4f, 1.0f, 0, 100);
    }
}

void contact() {
    if (!run.bodies[0] || !run.bodies[1]) return;
    auto* attacker = run.bodies[0]->entity();
    auto* victim = run.bodies[1]->entity();
    if (!attacker || !victim) return;
    TraceResult tr{};
    g_engfuncs.pfnTraceLine(attacker->v.origin, victim->v.origin, 0, attacker, &tr);
    if (tr.pHit != victim || !run.bodies[1]->alive()) return;
    const float before = victim->v.health;
    if (!run.impact.apply(victim->v.health, 10, true, [](bool) { ++run.hits; })) return;
    std::fprintf(stderr, "[trial] controlled contact source=%d target=%d health=%.1f->%.1f armor=%.1f\n",
        id(attacker), id(victim), before, victim->v.health, victim->v.armorvalue);
}
}

void precache() {
    stop();
    const char* opt = MF_GetLocalInfo("navmesh_trial", "0");
    if (!opt || opt[0] < '1' || opt[0] > '8' || opt[1]) return;
    if (!gpGlobals || !gpGamedllFuncs || !MDLL_FUNC || !g_engfuncs.pfnPrecacheModel ||
        !g_engfuncs.pfnFindEntityByString || !g_engfuncs.pfnTraceLine || !g_engfuncs.pfnSetModel ||
        !g_engfuncs.pfnNumberOfEntities || !g_engfuncs.pfnIndexOfEdict) {
        std::fprintf(stderr, "[trial] missing engine callbacks\n");
        return;
    }
    run.mode = opt[0]-'0';
    if (run.mode == 7) return; // Observation only
    run.registry = std::make_unique<feasibility::ModelProbe>(g_engfuncs);
    auto& registry = *run.registry;
    run.ordinary = inspect(registry, model);
    run.player = inspect(registry, playerModel);
    registry.finishPrecache();
    if (!run.ordinary.ready() || (run.mode == 6 && !run.player.ready())) {
        run.mode = 0;
        return;
    }
    char path[1024]{};
    MF_BuildPathnameR(path, sizeof(path)-1, "sound/%s", sound);
    if (g_engfuncs.pfnPrecacheSound && g_engfuncs.pfnEmitSound && mapio::openFile(path))
        run.audio = g_engfuncs.pfnPrecacheSound(sound) > 0;
}

void frame() {
    if (!run.mode || run.tick >= 1024) return;
    if (gpGlobals->frametime <= 0 || gpGlobals->frametime > 0.1f) return;
    run.intervals[run.tick++] = gpGlobals->frametime * 1000;
    if (run.mode == 7) return;
    const int waveTick = run.mode == 8 && run.tick > 90 ? run.tick - 90 : run.tick;
    if (waveTick == 5) {
        run.baseline = g_engfuncs.pfnNumberOfEntities();
        place();
    }
    if (run.bodies[0]) move(*run.bodies[0]);
    if (run.tick == 40 || run.tick == 41) contact();
    if (waveTick == 80) for (auto& body : run.bodies) if (body) body->remove();
    if (waveTick == 90) {
        int charged = 0;
        for (auto& body : run.bodies) if (body && body->charged()) ++charged;
        std::fprintf(stderr, "[trial] after removal count=%d charged=%d\n",g_engfuncs.pfnNumberOfEntities(),charged);
    }
}

void stop() {
    if (!run.mode && !run.registry) return;
    for (auto& body : run.bodies) if (body) body->remove();
    std::sort(run.intervals.begin(), run.intervals.begin() + run.tick);
    std::fprintf(stderr, "[trial] mode=%d frames=%d ms50=%.3f ms95=%.3f max=%.3f touches=%d sent=%d skipped=%d commands=%d edges=%d observations=%d contacts=%d sounds=%d\n",
        run.mode, run.tick, run.intervals[run.tick/2], run.intervals[run.tick*95/100],
        run.intervals[run.tick ? run.tick-1 : 0], run.touches, run.sent, run.skipped,
        run.commands, run.edges, run.observations, run.hits, run.cues);
    run = Run{};
}
} // namespace trial

void TrialTouch(edict_t* first, edict_t* second) {
    if (trial::run.mode && (trial::owned(first) || trial::owned(second))) {
        if (++trial::run.touches <= 16)
            std::fprintf(stderr, "[trial] touch receiver=%d other=%d\n", trial::id(first), trial::id(second));
    }
    RETURN_META(MRES_IGNORED);
}

int TrialPack(entity_state_s*, int, edict_t* ent, edict_t*, int, int, unsigned char*) {
    if (trial::run.mode && trial::owned(ent) && gpMetaGlobals->orig_ret) {
        if (META_RESULT_ORIG_RET(int)) ++trial::run.sent;
        else ++trial::run.skipped;
    }
    RETURN_META_VALUE(MRES_IGNORED, 0);
}

void TrialCommand(const edict_t* player, const usercmd_s* command, unsigned int) {
    auto& r = trial::run;
    if (r.mode && command && player && !(player->v.flags & FL_FAKECLIENT)) {
        int slot = trial::id(player);
        if (slot > 0 && slot <= 32 && r.commands < 4096) {
            if (!r.seen[slot] || r.serials[slot] != player->serialnumber) {
                r.clocks[slot] = {};
                r.buttons[slot] = 0;
                r.seen[slot] = true;
                r.serials[slot] = player->serialnumber;
            }
            r.clocks[slot].step(command->msec, command->buttons, (player->v.flags & FL_ONGROUND) != 0);
            const int edges = r.buttons[slot] ^ command->buttons;
            r.buttons[slot] = command->buttons;
            ++r.commands;
            // Count edges only. No player identifiers or raw command history.
            if (edges) ++r.edges;
        }
    }
    RETURN_META(MRES_IGNORED);
}

void TrialPlayer(edict_t* player) {
    if (trial::run.mode && player && !player->free && !(player->v.flags & FL_FAKECLIENT))
        ++trial::run.observations;
    RETURN_META(MRES_IGNORED);
}

void TrialDisconnect(edict_t* player) {
    if (trial::run.mode) {
        int slot = trial::id(player);
        if (slot > 0 && slot <= 32) {
            trial::run.seen[slot] = false;
            trial::run.clocks[slot] = {};
            trial::run.buttons[slot] = 0;
            trial::run.serials[slot] = 0;
        }
    }
    RETURN_META(MRES_IGNORED);
}

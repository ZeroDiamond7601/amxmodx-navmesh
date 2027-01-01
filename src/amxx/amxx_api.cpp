#include <cstdio>
#include <cstring>
#include "amxx_api.h"
#ifdef NAVMESH_HOST_PROBE
#include "../integration/engine/live_trial.h"
#endif

BSPFile g_bsp;
NavMesh g_nav;
std::unordered_map<int, NavPath> g_activePaths;
std::mutex g_activePathsMutex;
std::atomic<int> g_nextPathId(1);

int g_fwdMapLoaded = -1;
int g_fwdPathComputed = -1;

namespace {
bool attached = false;

#ifdef NAVMESH_HOST_PROBE
struct HostProbe {
    bool meta = false;
    bool plugins = false;
    bool active = false;
    unsigned frames = 0;
    unsigned polls = 0;
    unsigned deliveries = 0;
    unsigned registrations = 0;

    bool automatic() const { return attached && meta && plugins && active; }

    void record(const char* event) const {
        // AMXX logging is unavailable during early Metamod attach and late detach.
        std::fprintf(stderr, "[navmesh-probe %p] %s meta=%d amxx=%d plugins=%d active=%d "
            "frames=%u polls=%u deliveries=%u registrations=%u\n",
            static_cast<const void*>(this), event, meta, attached, plugins, active,
            frames, polls, deliveries, registrations);
    }
} probe;
#endif

void RegisterMapForwards() {
    g_fwdMapLoaded = MF_RegisterForward("nav_on_map_loaded", ET_IGNORE, FP_CELL, FP_CELL, FP_CELL, FP_DONE);
    g_fwdPathComputed = MF_RegisterForward("nav_on_path_computed", ET_IGNORE, FP_CELL, FP_CELL, FP_FLOAT, FP_CELL, FP_DONE);
#ifdef NAVMESH_HOST_PROBE
    probe.registrations += 2;
    if (g_fwdMapLoaded < 0 || g_fwdPathComputed < 0)
        probe.record("forward-registration-failed");
#endif
}

void ClearPaths() {
    std::lock_guard<std::mutex> lock(g_activePathsMutex);
    g_activePaths.clear();
}

void ClearWorld() {
    ResetMapState();
    ClearPaths();
    g_nav.Unload();
    g_bsp.Unload();
}
}

void OnAmxxAttach() {
    if (attached) {
        MF_Log("[%s] Duplicate AMXX attach ignored", MODULE_LOGTAG);
        return;
    }
    attached = true;
    RegisterBSPNatives();
    RegisterNavNatives();
#ifdef NAVMESH_HOST_PROBE
    probe.record("amxx-attach");
#endif
    AsyncPathManager::Get().Initialize();
    MF_Log("[%s] v%s initialized successfully.", MODULE_NAME, MODULE_VERSION);
}

void OnAmxxDetach() {
    if (!attached) return;
#ifdef NAVMESH_HOST_PROBE
    trial::stop();
#endif
    attached = false;
    g_fwdMapLoaded = g_fwdPathComputed = -1;
    AsyncPathManager::Get().Shutdown();
    ClearWorld();
#ifdef NAVMESH_HOST_PROBE
    probe.plugins = probe.active = false;
    probe.record("amxx-detach");
#endif
}

void OnPluginsLoaded() {
    if (!attached) return;
#ifdef NAVMESH_HOST_PROBE
    if (probe.plugins) return;
    probe.plugins = true;
#endif
    RegisterMapForwards();
#ifdef NAVMESH_HOST_PROBE
    probe.record(probe.meta ? "plugins-loaded" : "plugins-loaded-without-metamod");
#else
    ClearPaths();
#endif
}

void OnPluginsUnloaded() {
    if (!attached) return;
    g_fwdMapLoaded = g_fwdPathComputed = -1;
#ifdef NAVMESH_HOST_PROBE
    OnPluginsUnloading();
    probe.record("plugins-unloaded");
#endif
    AsyncPathManager::Get().ClearAndDrain();
    ClearWorld();
}

void FireMapLoadedForward(bool bspLoaded, bool navLoaded, int areaCount) {
    if (attached && g_fwdMapLoaded >= 0) {
        BeginMapBroadcast(0);
        MF_ExecuteForward(g_fwdMapLoaded, static_cast<cell>(bspLoaded),
            static_cast<cell>(navLoaded), static_cast<cell>(areaCount));
        EndMapBroadcast();
    }
}

void DispatchAsyncPathResult(const AsyncPathResult& result) {
    if (attached && g_fwdPathComputed >= 0) {
#ifdef NAVMESH_HOST_PROBE
        ++probe.deliveries;
#endif
        BeginMapBroadcast(result.pathId);
        MF_ExecuteForward(g_fwdPathComputed, static_cast<cell>(result.taskId),
            static_cast<cell>(result.pathId), static_cast<double>(result.length),
            static_cast<cell>(result.success));
        EndMapBroadcast();
    }
}

void PollAsyncFromPawn() {
    if (!attached || InMapBroadcast()) return;
#ifdef NAVMESH_HOST_PROBE
    ++probe.polls;
    if (!probe.plugins || probe.automatic()) return;
#endif
    AsyncPathManager::Get().ProcessCompleted();
}

#ifdef NAVMESH_HOST_PROBE
bool CanAttachMeta() {
    if (probe.meta) probe.record("duplicate-meta-attach-rejected");
    return !probe.meta;
}

void OnMetaAttach() {
    probe.meta = true;
    probe.record("meta-attach");
}

void OnMetaDetach() {
    trial::stop();
    probe.meta = probe.active = false;
    if (attached) {
        AsyncPathManager::Get().ClearAndDrain();
        ClearWorld();
    }
    probe.record("meta-detach");
}

void OnPluginsUnloading() {
    if (!probe.plugins) return;
    probe.plugins = false;
    g_fwdMapLoaded = g_fwdPathComputed = -1;
    probe.record("plugins-unloading");
}

int ObserveSpawn(edict_t* entity) {
    if (probe.meta && entity && g_engfuncs.pfnIndexOfEdict &&
        g_engfuncs.pfnIndexOfEdict(entity) == 0) {
        probe.record("worldspawn-pre");
        if (attached && probe.plugins) trial::precache();
    }
    RETURN_META_VALUE(MRES_IGNORED, 0);
}

void ServerActivate_Post(edict_t*, int, int) {
    // Observe only. A second load here would invalidate paths created by Pawn.
    probe.active = probe.meta;
    probe.record("server-activate");
    RETURN_META(MRES_IGNORED);
}

void ServerDeactivate() {
    trial::stop();
    AsyncPathManager::Get().ReportTiming();
    probe.active = false;
    if (attached) {
        AsyncPathManager::Get().ClearAndDrain();
        ClearWorld();
    }
    probe.record("server-deactivate");
    RETURN_META(MRES_IGNORED);
}

void StartFrame_Post() {
    if (probe.automatic()) {
        trial::frame();
        if (++probe.frames == 1) probe.record("first-frame");
        AsyncPathManager::Get().ProcessCompleted();
    }
    RETURN_META(MRES_IGNORED);
}
#endif

mapio::Input ResolveMap(mapio::Kind kind, const std::string& name, const mapio::Source* partner) {
    const auto enabled = [](const char* setting) {
        const char* value = MF_GetLocalInfo(setting, "0");
        return value && value[0] == '1' && !value[1];
    };
    char root[1024] = {};
    MF_BuildPathnameR(root, sizeof(root) - 1, "%s", ".");
    mapio::Policy policy;
    if (std::strlen(root) >= sizeof(root) - 2) {
        MF_Log("[%s] Game root exceeds path buffer", MODULE_LOGTAG);
        return {};
    }
    policy.gameRoot = root;
    policy.allowCrossGame = enabled("navmesh_allow_cross_game");
    auto input = mapio::resolve(kind, name, policy, partner);
    if (enabled("navmesh_verbose_loads")) {
        for (const auto& attempt : input.attempts)
            MF_Log("[%s] %s", MODULE_LOGTAG, attempt.c_str());
    }
    if (!input)
        MF_Log("[%s] Cannot resolve %s '%s': %s", MODULE_LOGTAG,
            kind == mapio::Kind::NAV ? "NAV" : "BSP", name.c_str(), input.error.c_str());
    return input;
}

#include <cstdio>
#include <cstring>
#include "../core/io/derived_cache.h"
#include "amxx_api.h"

namespace {
enum Pair { Standalone, Unverified, Compatible, Verified };
Pair active = Standalone;
mapio::CacheResult cache;
std::string attempt = "none", binding;
bool broadcasting = false, requested = false, release = false;
int pinned = 0;

std::string gameRoot() {
    char path[1024]{};
    MF_BuildPathnameR(path, sizeof(path)-1, "%s", ".");
    return mapio::canonicalRoot(path);
}

bool enabled(const char* key) {
    const char* value = MF_GetLocalInfo(key, "0");
    return value && std::strcmp(value, "1") == 0;
}

bool failed(const std::string& reason) {
    attempt = "rejected " + reason;
    MF_Log("[%s] %s", MODULE_LOGTAG, attempt.c_str());
    return false;
}
}

const BSPFile* CombinedBsp() { return active >= Compatible ? &g_bsp : nullptr; }
int PairStatus() { return static_cast<int>(active); }
bool InMapBroadcast() { return broadcasting; }

void ResetMapState() {
    active = Standalone;
    cache = {};
    binding.clear();
    attempt = "retired";
    requested = false;
}

void BeginMapBroadcast(int path) {
    broadcasting = true;
    pinned = path;
    release = false;
}

bool RequestReload() {
    if (!broadcasting || !pinned || requested || g_nav.GetSource().path.empty()) return false;
    requested = true;
    return true;
}

bool DeferDestroy(int id) {
    if (!pinned || id != pinned || release) return false;
    release = true;
    return true;
}

void EndMapBroadcast() {
    if (release) {
        std::lock_guard<std::mutex> lock(g_activePathsMutex);
        g_activePaths.erase(pinned);
    }
    broadcasting = false;
    pinned = 0;
    if (requested) {
        requested = false;
        const auto path = g_nav.GetSource().path;
        LoadMap(MapRequest::Nav, path);
    }
}

std::string MapStatus() {
    const auto& bsp = g_bsp.GetSource();
    const auto& nav = g_nav.GetSource();
    const char* names[] = {"standalone", "unverified", "compatible", "verified"};
    return "last=" + attempt + " generation=" + std::to_string(AsyncPathManager::Get().Generation()) +
        " pair=" + names[active] + " BSP=" + std::to_string(g_bsp.IsLoaded()) + " v" +
        std::to_string(bsp.version) + " bytes=" + std::to_string(bsp.bytes) +
        " NAV=" + std::to_string(g_nav.IsLoaded()) + " v" + std::to_string(nav.version) +
        " expected=" + std::to_string(g_nav.GetBspSize()) + " trailing=" +
        std::to_string(g_nav.TrailingBytes()) + " bsp_path=" + bsp.path + " nav_path=" +
        nav.path + " binding=" + binding + " cache=" + (cache.report.empty() ? "off" : cache.report);
}

bool LoadMap(MapRequest request, const std::string& name) try {
    if (broadcasting) return failed("busy during forward");
    const bool both = request == MapRequest::Pair;
    const bool loadBsp = both || request == MapRequest::Bsp;
    const bool loadNav = both || request == MapRequest::Nav;
    const bool unloading = request == MapRequest::UnloadNav;
    // Admission estimate covers active and staged primary bytes, decoded
    // NAV reservations and optional cache scratch. Also enforce parser caps.
    constexpr size_t limit = 384u * 1024 * 1024;
    size_t resident = g_bsp.GetFileSize() + g_nav.EstimatedBytes() + 4u * 1024 * 1024;
    BSPFile bsp;
    NavMesh nav, stagedLadders;
    if (loadBsp) {
        auto input = ResolveMap(mapio::Kind::BSP, name, both ? nullptr : &g_nav.GetSource());
        if (!input) return failed("BSP " + input.error + " " + name);
        resident += input.data.size();
        if (resident > limit) return failed("BSP staging budget");
        if (!bsp.Load(std::move(input))) return failed(name + ": " + bsp.LastError());
    }
    auto* world = loadBsp ? &bsp : &g_bsp;
    if (loadNav) {
        auto input = ResolveMap(mapio::Kind::NAV, both ? "" : name, &world->GetSource());
        if (!input) return failed("NAV " + input.error + " " + name);
        if (resident + input.data.size() + 96u * 1024 * 1024 > limit)
            return failed("NAV staging budget");
        if (!nav.Load(std::move(input))) return failed(name + ": " + nav.LastError() +
            " area=" + std::to_string(nav.ErrorArea()) + " offset=" + std::to_string(nav.ErrorOffset()));
    }
    auto* graph = loadNav ? &nav : &g_nav;
    const auto& b = world->GetSource();
    const auto& n = graph->GetSource();
    const bool present = !unloading && world->IsLoaded() && graph->IsLoaded();
    const bool drop = present && !mapio::sameName(b.name, n.name);
    if (both && (!present || drop)) return failed("pair name mismatch");
    Pair state = Standalone;
    std::string approval;
    if (present && !drop) {
        if (graph->GetBspSize() && graph->GetBspSize() != b.bytes)
            return failed("BSP mismatch expected=" + std::to_string(graph->GetBspSize()) +
                          " actual=" + std::to_string(b.bytes));
        state = graph->GetBspSize() ? Compatible : Unverified;
        approval = b.name + "/" + std::to_string(b.fingerprint) + "/" + std::to_string(n.fingerprint);
        const char* reviewed = MF_GetLocalInfo("navmesh_approved_pair", "");
        const auto root = gameRoot();
        const bool local = !root.empty() && mapio::sameName(root, b.root) && mapio::sameName(root, n.root);
        if (local && reviewed && approval == reviewed && state == Compatible && !graph->TrailingBytes())
            state = Verified;
        if (enabled("navmesh_strict") && state != Verified) return failed("strict pair requires approved inputs");
        if (state >= Compatible) stagedLadders.PrepareLadders(world, *graph);
    }
    mapio::CacheResult stagedCache;
    if (loadNav && enabled("navmesh_cache")) {
        const auto root = gameRoot();
        if (!root.empty()) stagedCache = mapio::prepareCache(nav, root + "/addons/amxmodx/data/navmesh-cache");
    }
    // No host callback or allocating construction in the publication boundary.
    AsyncPathManager::Get().ClearAndDrain();
    {
        std::lock_guard<std::mutex> guard(g_activePathsMutex);
        g_activePaths.clear();
    }
    if (loadBsp) g_bsp.Publish(std::move(bsp));
    else if (drop) g_bsp.Unload();
    if (loadNav) {
        g_nav.Swap(nav);
        cache = std::move(stagedCache);
    } else if (drop || unloading) {
        g_nav.Unload();
        cache = {};
    }
    g_nav.SwapLadders(stagedLadders);
    active = state;
    binding.swap(approval);
    attempt = unloading ? "unloaded" : "ok";
    if (!unloading)
        FireMapLoadedForward(g_bsp.IsLoaded(), g_nav.IsLoaded(), static_cast<int>(g_nav.GetAreaCount()));
    return true;
} catch (const std::bad_alloc&) {
    return failed("insufficient staging memory");
}

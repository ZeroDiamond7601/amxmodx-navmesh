// Exercise the actual shared library in a separate process. No server or game assets.
#include "../fixtures/map_fixture.h"
#include <cstdarg>
#include <map>
#include <thread>
#ifndef _WIN32
#include <dlfcn.h>
#endif
#include "amxxmodule.h"
#ifdef write
#undef write
#endif

namespace {
std::map<std::string, AMX_NATIVE> natives;
std::string argument;
cell memory[7]{};
int registrations = 0;
int completions = 0;
std::vector<std::vector<int>> loads;
const auto mainThread = std::this_thread::get_id();

cell call(const char* name, std::initializer_list<cell> args = {}) {
    std::vector<cell> params{static_cast<cell>(args.size() * sizeof(cell))};
    params.insert(params.end(), args);
    return natives.at(name)(nullptr, params.data());
}

int addNatives(const AMX_NATIVE_INFO* list) {
    for (; list->name; ++list) CHECK(natives.emplace(list->name, list->func).second);
    return 1;
}
char* getString(AMX*, cell, int, int* length) {
    *length = static_cast<int>(argument.size());
    return argument.data();
}
cell* getAddress(AMX*, cell index) { return memory + index; }
cell toCell(REAL f) {
    static_assert(sizeof(REAL) == sizeof(cell));
    cell value;
    std::memcpy(&value, &f, sizeof(value));
    return value;
}
REAL toReal(cell value) {
    REAL f;
    std::memcpy(&f, &value, sizeof(f));
    return f;
}
int registerForward(const char* name, ForwardExecType, ...) {
    ++registrations;
    return std::strcmp(name, "nav_on_map_loaded") == 0 ? 0 : 1;
}
int executeForward(int id, ...) {
    CHECK(std::this_thread::get_id() == mainThread);
    va_list args;
    va_start(args, id);
    const cell a = va_arg(args, cell);
    const cell b = va_arg(args, cell);
    if (id == 0) {
        const cell c = va_arg(args, cell);
        loads.push_back({a, b, c});
    } else {
        const double length = va_arg(args, double);
        const cell success = va_arg(args, cell);
        CHECK(id == 1 && a > 0 && b > 0 && success == 1 && length > 0);
        ++completions;
        // Head of a batch can retire every later result, including a nested poll.
        argument = "maps/room.nav";
        CHECK(!call("nav_load", {0}));
        CHECK(!call("nav_path_clear_all"));
        CHECK(call("nav_request_reload") && !call("nav_request_reload"));
        CHECK(call("nav_path_destroy", {b}));
        CHECK(call("nav_path_get_segment_count", {b}) > 0);
        CHECK(call("nav_process_async") == 1);
    }
    va_end(args);
    return 0;
}
char* buildPath(char* buffer, size_t length, const char*, ...) {
    CHECK(length > 1);
    std::strcpy(buffer, ".");
    return buffer;
}
std::map<std::string, std::string> settings;
const char* localInfo(const char* key, const char* fallback) {
    auto it = settings.find(key);
    return it == settings.end() ? fallback : it->second.c_str();
}
void logMessage(const char*, ...) {}
void logDeveloper(plid_t, const char*, ...) {}
void unexpected() { std::abort(); }
void* request(const char* name) {
    // Unused mandatory SDK slots are never callable in this fixture.
    static const std::map<std::string, void*> functions = {
        {"BuildPathnameR", reinterpret_cast<void*>(buildPath)},
        {"GetLocalInfo", reinterpret_cast<void*>(localInfo)},
        {"AddNatives", reinterpret_cast<void*>(addNatives)},
        {"GetAmxString", reinterpret_cast<void*>(getString)},
        {"GetAmxAddr", reinterpret_cast<void*>(getAddress)},
        {"Log", reinterpret_cast<void*>(logMessage)},
        {"RegisterForward", reinterpret_cast<void*>(registerForward)},
        {"ExecuteForward", reinterpret_cast<void*>(executeForward)},
        {"CellToReal", reinterpret_cast<void*>(toReal)},
        {"RealToCell", reinterpret_cast<void*>(toCell)}
    };
    auto it = functions.find(name);
    return it == functions.end() ? reinterpret_cast<void*>(unexpected) : it->second;
}

#ifdef _WIN32
using Library = HMODULE;
#else
using Library = void*;
#endif
template<class T> T entry(Library library, const char* name) {
#ifdef _WIN32
    auto symbol = GetProcAddress(library, name);
#else
    auto symbol = dlsym(library, name);
#endif
    if (!symbol) throw std::runtime_error(std::string("Missing export ") + name);
    return reinterpret_cast<T>(symbol);
}

void exercise(Library library) {
    fixture::Sandbox files;
    auto world = fixture::bsp();
    files.write("maps/room.bsp", world);
    files.write("maps/room.nav", fixture::nav(5, static_cast<uint32_t>(world.size())));
    enginefuncs_t engine{};
    engine.pfnCVarGetFloat = [](const char*) { return 0.0f; };
    engine.pfnIndexOfEdict = [](const edict_t*) { return 0; };
    globalvars_t globals{};
    entry<void (WINAPI*)(enginefuncs_t*, globalvars_t*)>(library, "GiveFnptrsToDll")(&engine, &globals);
    mutil_funcs_t utils{};
    utils.pfnLogDeveloper = logDeveloper;
    plugin_info_t* info = nullptr;
    CHECK(entry<META_QUERY_FN>(library, "Meta_Query")(META_INTERFACE_VERSION, &info, &utils));
    META_FUNCTIONS hooks{};
    meta_globals_t meta{};
    gamedll_funcs_t game{};
    auto attachMeta = entry<META_ATTACH_FN>(library, "Meta_Attach");
    auto detachMeta = entry<META_DETACH_FN>(library, "Meta_Detach");
    CHECK(attachMeta(PT_STARTUP, &hooks, &meta, &game));
    META_FUNCTIONS duplicate{};
    meta_globals_t otherMeta{};
    CHECK(!attachMeta(PT_STARTUP, &duplicate, &otherMeta, &game));
    CHECK(!duplicate.pfnGetEntityAPI2 && !duplicate.pfnGetEntityAPI2_Post);
    DLL_FUNCTIONS pre{}, post{};
    int version = INTERFACE_VERSION;
    CHECK(hooks.pfnGetEntityAPI2 && hooks.pfnGetEntityAPI2_Post);
    CHECK(hooks.pfnGetEntityAPI2(&pre, &version));
    CHECK(hooks.pfnGetEntityAPI2_Post(&post, &version));
    CHECK(!pre.pfnStartFrame && pre.pfnServerDeactivate);
    CHECK(post.pfnStartFrame && post.pfnServerActivate);
    auto frame = [&] {
        meta.mres = MRES_UNSET;
        post.pfnStartFrame();
        CHECK(meta.mres == MRES_IGNORED);
    };
    frame(); // No AMXX yet.
    edict_t worldEntity{};
    meta.mres = MRES_UNSET;
    CHECK(pre.pfnSpawn && pre.pfnSpawn(&worldEntity) == 0 && meta.mres == MRES_IGNORED);
    auto attach = entry<int (*)(PFN_REQ_FNPTR)>(library, "AMXX_Attach");
    auto loaded = entry<int (*)()>(library, "AMXX_PluginsLoaded");
    auto detach = entry<int (*)()>(library, "AMXX_Detach");
    CHECK(attach([](const char*) -> void* { return nullptr; }) == AMXX_FUNC_NOT_PRESENT);
    CHECK(natives.empty());
    CHECK(attach(request) == AMXX_OK && attach(request) == AMXX_OK);
    CHECK(loaded() == AMXX_OK && loaded() == AMXX_OK);
    CHECK(registrations == 2);
    meta.mres = MRES_UNSET;
    post.pfnServerActivate(nullptr, 0, 32);
    CHECK(meta.mres == MRES_IGNORED && loads.empty());
    CHECK(!call("nav_load"));
    argument = "room";
    CHECK(call("bsp_load_map", {0}));
    argument.clear();
    CHECK(call("nav_load"));
    CHECK(loads == std::vector<std::vector<int>>({{1,0,0}, {1,1,2}}));
    memory[0] = memory[1] = toCell(12);
    memory[3] = memory[4] = toCell(48);
    CHECK(call("nav_build_path", {0, 3, 6}));
    CHECK(call("nav_path_get_segment_count", {memory[6]}) == 2);
    files.write("maps/room.bsp", {30, 0, 0, 0});
    argument = "room";
    CHECK(!call("bsp_load_map", {0}));
    CHECK(call("bsp_is_loaded") && call("nav_path_get_segment_count", {memory[6]}) == 2);
    CHECK(loads.size() == 2);
    files.write("maps/room.bsp", world);
    argument = "maps/missing.nav";
    CHECK(!call("nav_load", {0}));
    CHECK(call("nav_is_loaded") && call("nav_path_get_segment_count", {memory[6]}) == 2);
    CHECK(loads.size() == 2);
    meta.mres = MRES_UNSET;
    pre.pfnServerDeactivate();
    CHECK(meta.mres == MRES_IGNORED && !call("bsp_is_loaded"));
    post.pfnServerActivate(nullptr, 0, 32);
    argument = "maps/room.nav";
    CHECK(call("nav_load", {0}));
    CHECK(loads.back() == std::vector<int>({0,1,2}));
    argument = "maps/room.bsp";
    CHECK(call("bsp_load_map", {0}));
    CHECK(loads.back() == std::vector<int>({1,1,2}));
    for (int i = 0; i < 8; ++i) CHECK(call("nav_build_path_async", {0, 3}) > 0);
    call("nav_process_async");
    call("nav_process_async");
    CHECK(completions == 0);
    for (int i = 0; i < 500 && !completions; ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
        frame();
    }
    frame();
    CHECK(completions == 1 && call("nav_is_loaded"));
    CHECK(loads.size() == 5 && loads.back() == std::vector<int>({1,1,2}));
    entry<void (*)()>(library, "AMXX_PluginsUnloading")();
    entry<void (*)()>(library, "AMXX_PluginsUnloaded")();
    frame();
    CHECK(detach() == AMXX_OK);
    frame();
    CHECK(detachMeta(PT_ANYTIME, PNL_COMMAND));
    // Reverse the order on the second lifetime.
    natives.clear();
    CHECK(attach(request) == AMXX_OK);
    CHECK(loaded() == AMXX_OK && registrations == 4);
    // AMXX alone must still be able to service legacy polling.
    argument = "maps/room.nav";
    CHECK(call("nav_load", {0}));
    CHECK(call("nav_build_path_async", {0, 3}) > 0);
    for (int i = 0; i < 500 && completions == 1; ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
        CHECK(call("nav_process_async") == 1);
    }
    CHECK(completions == 2);
    entry<void (*)()>(library, "AMXX_PluginsUnloading")();
    entry<void (*)()>(library, "AMXX_PluginsUnloaded")();
    CHECK(!call("nav_is_loaded") && !call("bsp_is_loaded"));
    CHECK(loaded() == AMXX_OK && registrations == 6);
    argument = "room";
    settings["navmesh_strict"] = "1";
    const auto unverified = call("nav_map_generation");
    CHECK(!call("nav_load_pair", {0}));
    auto authored = fixture::nav(5, 448);
    // Keep one lower floor and one unreachable upper floor. Remove both links.
    authored.erase(authored.begin() + 143, authored.begin() + 147);
    authored[139] = 0;
    authored.erase(authored.begin() + 70, authored.begin() + 74);
    authored[66] = 0;
    for (int field : {13, 25, 29, 33}) authored[86 + field + 3] = 0x43; // 128 units
    files.write("maps/room.nav", authored);
    auto fingerprint = [](const fixture::Bytes& bytes) {
        uint64_t h = 14695981039346656037ULL;
        for (auto value : bytes) h = (h ^ value) * 1099511628211ULL;
        return std::to_string(h);
    };
    CHECK(!call("nav_load_pair", {0}) && call("nav_map_generation") == unverified);
    settings["navmesh_approved_pair"] = "room/" + fingerprint(world) + "/" + fingerprint(authored);
    CHECK(call("nav_load_pair", {0}) && call("nav_pair_status") == 3);
    CHECK(!call("nav_get_adjacent_count", {0,1}) && !call("nav_get_adjacent_count", {1,3}));
    const auto approved = call("nav_map_generation");
    files.write("maps/room.bsp", fixture::bsp("B"));
    CHECK(!call("nav_load_pair", {0}) && call("nav_map_generation") == approved);
    settings.clear();
    files.write("maps/next.bsp", world);
    CHECK(call("nav_load_pair", {0}) && call("nav_pair_status") == 2);
    const cell generation = call("nav_map_generation");
    const auto events = loads.size();
    files.write("maps/room.nav", fixture::nav(5, 449));
    CHECK(!call("nav_load", {0}) && !call("nav_load_pair", {0}));
    files.write("maps/room.nav", {0,1});
    CHECK(!call("nav_load", {0}) && call("nav_map_generation") == generation);
    CHECK(call("nav_is_loaded") && call("nav_pair_status") == 2 && loads.size() == events);
    files.write("maps/room.nav", fixture::nav(5, 0));
    CHECK(call("nav_load", {0}) && call("nav_pair_status") == 1);
    CHECK(call("nav_map_generation") != generation && loads.size() == events + 1);
    argument = "next";
    CHECK(call("bsp_load_map", {0}) && !call("nav_is_loaded"));
    CHECK(attachMeta(PT_STARTUP, &hooks, &meta, &game));
    CHECK(detachMeta(PT_ANYTIME, PNL_COMMAND));
    CHECK(detach() == AMXX_OK);
}
} // namespace

int main(int argc, char** argv) try {
    CHECK(argc == 2);
#ifdef _WIN32
    auto library = LoadLibraryA(argv[1]);
#else
    auto library = dlopen(argv[1], RTLD_NOW | RTLD_LOCAL);
    if (!library) std::cerr << dlerror() << '\n';
#endif
    CHECK(library);
    exercise(library);
#ifdef _WIN32
    CHECK(FreeLibrary(library));
#else
    CHECK(dlclose(library) == 0);
#endif
    return 0;
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}

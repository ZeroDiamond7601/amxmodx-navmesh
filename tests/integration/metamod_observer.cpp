// Independent test neighbor. No gameplay operations or NavMesh state.
#include <cstdio>
#include "amxxmodule.h"

meta_globals_t* gpMetaGlobals = nullptr;
plugin_info_t Plugin_info{META_INTERFACE_VERSION, "Stage0 observer", "1", __DATE__,
                          "NavMesh Core", "", "S0TEST", PT_ANYTIME, PT_ANYTIME};
namespace {
unsigned before = 0, after = 0, suppressed = 0;

void beginFrame() {
    if (++before == 1) std::fprintf(stderr, "[neighbor] pre\n");
    RETURN_META(MRES_IGNORED);
}

void endFrame() {
    if (++after == 1) std::fprintf(stderr, "[neighbor] post\n");
    if (META_RESULT_STATUS == MRES_SUPERCEDE) ++suppressed;
    RETURN_META(MRES_IGNORED);
}

void deactivate() {
    std::fprintf(stderr, "[neighbor] pre=%u post=%u suppressed=%u\n", before, after, suppressed);
    before = after = suppressed = 0;
    RETURN_META(MRES_IGNORED);
}

int pre(DLL_FUNCTIONS* table, int* version) {
    if (!table || !version || *version != INTERFACE_VERSION) return 0;
    *table = {};
    table->pfnStartFrame = beginFrame;
    table->pfnServerDeactivate = deactivate;
    return 1;
}

int post(DLL_FUNCTIONS* table, int* version) {
    if (!table || !version || *version != INTERFACE_VERSION) return 0;
    *table = {};
    table->pfnStartFrame = endFrame;
    return 1;
}
}

// Allow the lab to vary the load order via modules.ini without installing
// NavMesh twice. The observer owns no natives or Pawn forwards.
C_DLLEXPORT int AMXX_Query(int* version, amxx_module_info_s* info) {
    if (!version || !info) return AMXX_PARAM;
    if (*version != AMXX_INTERFACE_VERSION) {
        *version = AMXX_INTERFACE_VERSION;
        return AMXX_IFVERS;
    }
    *info = {"Stage0 observer", "NavMesh Core", "1", 0, "S0TEST", "stage0_observer", ""};
    return AMXX_OK;
}
C_DLLEXPORT int AMXX_Attach(PFN_REQ_FNPTR request) { return request ? AMXX_OK : AMXX_PARAM; }
C_DLLEXPORT int AMXX_Detach() { return AMXX_OK; }
C_DLLEXPORT int AMXX_PluginsLoaded() { return AMXX_OK; }
C_DLLEXPORT void AMXX_PluginsUnloaded() {}
C_DLLEXPORT void AMXX_PluginsUnloading() {}

C_DLLEXPORT void WINAPI GiveFnptrsToDll(enginefuncs_t*, globalvars_t*) {}
C_DLLEXPORT int Meta_Query(const char*, plugin_info_t** info, mutil_funcs_t*) {
    *info = &Plugin_info;
    return 1;
}
C_DLLEXPORT int Meta_Attach(PLUG_LOADTIME, META_FUNCTIONS* table, meta_globals_t* globals, gamedll_funcs_t*) {
    if (!table || !globals) return 0;
    gpMetaGlobals = globals;
    *table = {};
    table->pfnGetEntityAPI2 = pre;
    table->pfnGetEntityAPI2_Post = post;
    return 1;
}
C_DLLEXPORT int Meta_Detach(PLUG_LOADTIME, PL_UNLOAD_REASON) { return 1; }

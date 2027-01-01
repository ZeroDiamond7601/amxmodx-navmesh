#pragma once

#include <unordered_map>
#include <mutex>
#include <atomic>
#include <vector>
#include <string>

// Parse portable declarations before the HLSDK defines CONTENTS_* macros.
#include "../bsp/bsp_file.h"
#include "../nav/nav_file.h"
#include "../nav/nav_path.h"
#include "../nav/async_pathfinder.h"
#include "amxxmodule.h"
#ifdef snprintf
#undef snprintf
#endif
#ifdef min
#undef min
#endif
#ifdef max
#undef max
#endif

extern BSPFile g_bsp;
extern NavMesh g_nav;
extern std::unordered_map<int, NavPath> g_activePaths;
extern std::mutex g_activePathsMutex;
extern std::atomic<int> g_nextPathId;

extern int g_fwdMapLoaded;
extern int g_fwdPathComputed;

enum class MapRequest { Bsp, Nav, Pair, UnloadNav };
bool LoadMap(MapRequest request, const std::string& name = {});
void ResetMapState();
const BSPFile* CombinedBsp();
std::string MapStatus();
int PairStatus();
bool InMapBroadcast();
void BeginMapBroadcast(int path);
void EndMapBroadcast();
bool RequestReload();
bool DeferDestroy(int id);
mapio::Input ResolveMap(mapio::Kind kind, const std::string& name, const mapio::Source* partner);
void RegisterBSPNatives();
void RegisterNavNatives();
void DispatchAsyncPathResult(const AsyncPathResult& result);
void FireMapLoadedForward(bool bspLoaded, bool navLoaded, int areaCount);
void PollAsyncFromPawn();

// Metamod Hooks
#ifdef USE_METAMOD
void ServerActivate_Post(edict_t *pEdictList, int edictCount, int clientMax);
void ServerDeactivate();
void StartFrame_Post();
#endif

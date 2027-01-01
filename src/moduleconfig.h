#ifndef _INCLUDE_MODULECONFIG_H
#define _INCLUDE_MODULECONFIG_H

#ifndef HAVE_STDINT_H
#define HAVE_STDINT_H
#endif

#ifndef HAVE_STRING_H
#define HAVE_STRING_H
#endif

#ifndef NO_ALLOC_OVERRIDES
#define NO_ALLOC_OVERRIDES
#endif

#ifndef NOMINMAX
#define NOMINMAX
#endif

#ifndef NO_MSVC8_AUTO_COMPAT
#define NO_MSVC8_AUTO_COMPAT
#endif

#define MODULE_NAME "NavMesh Core"
#define MODULE_VERSION "1.0.5"
#define MODULE_AUTHOR "Ziyad"
#define MODULE_LOGTAG "NAVMESH"
#define MODULE_LIBRARY "navmesh"
#define MODULE_LIBCLASS ""

#ifdef NAVMESH_HOST_PROBE
#define USE_METAMOD
#define MODULE_DATE __DATE__
#define MODULE_URL "https://github.com/ZeroDiamond7601/amxmodx-navmesh"
#define FN_META_CAN_ATTACH CanAttachMeta
bool CanAttachMeta();
#define FN_META_ATTACH OnMetaAttach
#define FN_META_DETACH OnMetaDetach
#define FN_AMXX_PLUGINSUNLOADING OnPluginsUnloading
#define FN_DispatchSpawn ObserveSpawn
#define FN_DispatchTouch_Post TrialTouch
#define FN_AddToFullPack_Post TrialPack
#define FN_CmdStart_Post TrialCommand
#define FN_PlayerPostThink_Post TrialPlayer
#define FN_ClientDisconnect_Post TrialDisconnect
#define FN_ServerActivate_Post ServerActivate_Post
#define FN_ServerDeactivate ServerDeactivate
#define FN_StartFrame_Post StartFrame_Post
#endif

#define FN_AMXX_ATTACH OnAmxxAttach
#define FN_AMXX_DETACH OnAmxxDetach
#define FN_AMXX_PLUGINSLOADED OnPluginsLoaded
#define FN_AMXX_PLUGINSUNLOADED OnPluginsUnloaded

// Forward declarations for amxxmodule.cpp
void OnAmxxAttach();
void OnAmxxDetach();
void OnPluginsLoaded();
void OnPluginsUnloaded();

#endif

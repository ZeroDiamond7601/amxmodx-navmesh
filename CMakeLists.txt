cmake_minimum_required(VERSION 3.15)
project(NavMeshCore VERSION 1.0.5 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(BUILD_AMXX_MODULE "Build AMX Mod X module library" ON)
option(NAVMESH_HOST_PROBE "Enable experimental Metamod hooks and lifecycle diagnostics" OFF)

# Force 32-bit target for Linux when building AMXX module
if(UNIX AND NOT APPLE)
    if(BUILD_AMXX_MODULE)
        set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -m32")
        set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -m32")
        set(CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS} -m32 -static-libgcc -static-libstdc++")
        set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -m32 -static-libgcc -static-libstdc++")
    endif()
    add_compile_options(-Wall -Wno-narrowing -Wno-write-strings -fPIC)
endif()

# Windows MSVC configuration
if(MSVC)
    add_compile_definitions(
        WIN32
        _WINDOWS
        _CRT_SECURE_NO_WARNINGS
        HAVE_STDINT_H
        NOMINMAX
        NO_MSVC8_AUTO_COMPAT
    )
    # Statically link MSVC runtime (/MT) for standalone portability on game servers
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

# Include directories for SDK
set(SDK_INCLUDES
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/sdk/amxmodx/public
    ${CMAKE_CURRENT_SOURCE_DIR}/sdk/amxmodx/public/sdk
    ${CMAKE_CURRENT_SOURCE_DIR}/sdk/metamod
    ${CMAKE_CURRENT_SOURCE_DIR}/sdk/hlsdk/common
    ${CMAKE_CURRENT_SOURCE_DIR}/sdk/hlsdk/engine
    ${CMAKE_CURRENT_SOURCE_DIR}/sdk/hlsdk/dlls
    ${CMAKE_CURRENT_SOURCE_DIR}/sdk/hlsdk/pm_shared
)

find_package(Threads REQUIRED)

# Core sources for BSP and NAV engines (pure algorithms & geometry, reusable by all targets)
set(CORE_SOURCES
    src/core/io/map_source.cpp
    src/core/io/derived_cache.cpp
    src/bsp/bsp_entity.cpp
    src/bsp/bsp_file.cpp
    src/bsp/loading/validation.cpp
    src/bsp/wad_file.cpp
    src/nav/nav_area.cpp
    src/nav/nav_grid.cpp
    src/nav/nav_path.cpp
    src/nav/nav_file.cpp
    src/nav/nav_generator.cpp
)

add_library(nav_core STATIC ${CORE_SOURCES})
target_include_directories(nav_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(nav_core PUBLIC Threads::Threads)

include(CTest)
if(BUILD_TESTING)
    add_executable(phase0_contracts tests/unit/phase0_contracts.cpp)
    target_link_libraries(phase0_contracts PRIVATE nav_core)
    add_test(NAME phase0.contracts COMMAND phase0_contracts)
    add_executable(cache_validation tests/unit/cache_validation.cpp)
    target_link_libraries(cache_validation PRIVATE nav_core)
    add_test(NAME n1.cache_validation COMMAND cache_validation)
    add_executable(nav_validation tests/unit/nav_validation.cpp)
    target_link_libraries(nav_validation PRIVATE nav_core)
    add_test(NAME n1.nav_validation COMMAND nav_validation)
    add_executable(bsp_validation tests/unit/bsp_validation.cpp)
    target_link_libraries(bsp_validation PRIVATE nav_core)
    add_test(NAME n1.bsp_validation COMMAND bsp_validation)
    add_executable(loading_baseline tests/unit/loading_baseline.cpp)
    target_link_libraries(loading_baseline PRIVATE nav_core)
    add_test(NAME n1.loading_baseline COMMAND loading_baseline)
endif()

# AMXX Module Target
if(BUILD_AMXX_MODULE)
    set(MODULE_SOURCES
        src/nav/async_pathfinder.cpp
        src/amxx/amxx_api.cpp
        src/amxx/map_runtime.cpp
        src/amxx/amxx_bsp_natives.cpp
        src/amxx/amxx_nav_natives.cpp
        sdk/amxmodx/public/sdk/amxxmodule.cpp
    )

    add_library(navmesh_amxx SHARED ${MODULE_SOURCES})
    if(NAVMESH_HOST_PROBE)
        target_sources(navmesh_amxx PRIVATE src/integration/engine/live_trial.cpp)
        target_compile_definitions(navmesh_amxx PRIVATE NAVMESH_HOST_PROBE)
        target_include_directories(navmesh_amxx PRIVATE src/integration/engine/compat)
        if(MSVC)
            target_link_options(navmesh_amxx PRIVATE "/EXPORT:GiveFnptrsToDll=_GiveFnptrsToDll@8")
        endif()
        if(BUILD_TESTING)
            add_library(stage0_observer SHARED tests/integration/metamod_observer.cpp)
            target_include_directories(stage0_observer PRIVATE ${SDK_INCLUDES} src/integration/engine/compat)
            target_compile_definitions(stage0_observer PRIVATE NAVMESH_HOST_PROBE)
            if(MSVC)
                target_link_options(stage0_observer PRIVATE "/EXPORT:GiveFnptrsToDll=_GiveFnptrsToDll@8")
            endif()
            add_executable(model_probe tests/integration/model_probe.cpp)
            target_include_directories(model_probe PRIVATE ${SDK_INCLUDES} src/integration/engine/compat)
            target_compile_definitions(model_probe PRIVATE NAVMESH_HOST_PROBE)
            add_test(NAME phase0.model_probe COMMAND model_probe)

            add_executable(entity_probe tests/integration/entity_probe.cpp)
            target_include_directories(entity_probe PRIVATE ${SDK_INCLUDES} src/integration/engine/compat)
            target_compile_definitions(entity_probe PRIVATE NAVMESH_HOST_PROBE)
            add_test(NAME phase0.entity_probe COMMAND entity_probe)

            add_executable(host_probe tests/integration/host_probe.cpp)
            target_include_directories(host_probe PRIVATE ${SDK_INCLUDES} src/integration/engine/compat)
            target_compile_definitions(host_probe PRIVATE NAVMESH_HOST_PROBE)
            target_link_libraries(host_probe PRIVATE ${CMAKE_DL_LIBS} Threads::Threads)
            add_dependencies(host_probe navmesh_amxx)
            add_test(NAME phase0.host_probe COMMAND host_probe $<TARGET_FILE:navmesh_amxx>)
            set_tests_properties(phase0.host_probe PROPERTIES TIMEOUT 15)
        endif()
    endif()
    target_include_directories(navmesh_amxx PRIVATE ${SDK_INCLUDES})
    target_link_libraries(navmesh_amxx PRIVATE nav_core)

    if(MSVC)
        target_compile_definitions(navmesh_amxx PRIVATE _USRDLL)
        set_target_properties(navmesh_amxx PROPERTIES
            OUTPUT_NAME "navmesh_amxx"
            PREFIX ""
            SUFFIX ".dll"
        )
    else()
        set_target_properties(navmesh_amxx PROPERTIES
            OUTPUT_NAME "navmesh_amxx_i386"
            PREFIX ""
            SUFFIX ".so"
        )
    endif()
endif()

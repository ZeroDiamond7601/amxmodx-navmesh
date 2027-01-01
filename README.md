# NavMesh Core

[![CI and build](https://github.com/ZeroDiamond7601/amxmodx-navmesh/actions/workflows/build.yml/badge.svg?branch=main)](https://github.com/ZeroDiamond7601/amxmodx-navmesh/actions/workflows/build.yml)
[![Latest release](https://img.shields.io/github/v/release/ZeroDiamond7601/amxmodx-navmesh?label=release)](https://github.com/ZeroDiamond7601/amxmodx-navmesh/releases)
[![License GPL v3](https://img.shields.io/badge/license-GPL--3.0-blue)](LICENSE)
[![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C)](CMakeLists.txt)

**BSP queries and NAV pathfinding for AMX Mod X.** Pawn plugins can inspect GoldSrc maps and request routes in Counter-Strike 1.6 and Condition Zero.

**[Download](https://github.com/ZeroDiamond7601/amxmodx-navmesh/releases)** · [Install](#installation) · [Pawn API](scripting/include/navmesh.inc) · [Demo](scripting/navmesh_test.sma) · [Roadmap](docs/implementation-sequence.md) · [Documentation](docs/README.md)

## Try a route

With the [demo installed](#installation), join a map with matching BSP and NAV files. While alive, aim at a walkable spot across a doorway and type these commands in chat.

| Command | What to look for |
| --- | --- |
| `/navinfo` | Check the loaded navigation data before requesting a route. |
| `/navpath` | The synchronous request draws the returned path in green and reports segment count and length. |
| `/navasync` | The background request returns a task ID. Look for the blue route when the result arrives. |

**How to read the route** · This diagram illustrates a path that stops short of the goal.

```mermaid
flowchart LR
    A["Player position"] --> B["Doorway"] --> C["Last returned point"]
    C -. "Remaining gap" .-> D["Requested crosshair target"]
    classDef path fill:#dcfce7,stroke:#15803d,color:#14532d
    classDef goal fill:#fef3c7,stroke:#b45309,color:#78350f
    class A,B,C path
    class D goal
```

Compare the last returned point with the requested target before treating a route as complete. If the two differ unexpectedly, [report a map or route failure](https://github.com/ZeroDiamond7601/amxmodx-navmesh/issues/new?template=02-map-route.yml) with the coordinates and travel direction.

## Current functionality

| Area | Available in this checkout |
| --- | --- |
| [BSP](src/bsp) | Version 30 map loading, entities, geometry, contents, ray and hull queries, potential visibility and audibility, lighting and surface data |
| [NAV](src/nav) | Versions 4 and 5, areas, spatial queries, directed connections, hiding spots, ladders and pathfinding |
| [Pawn bindings](src/amxx) | Synchronous and worker-based path requests, path handles, map queries and completion forwards |
| [Demo plugin](scripting/navmesh_test.sma) | Map loading, manual async polling and in-game inspection commands |

**Known limitations.** Current source builds prefer matching BSP and NAV files in one directory. See [selection rules and opt-in settings](docs/testing/stage-0-baseline.md#n12-map-selection-and-identity). Rejected BSP and NAV replacements preserve the active map. Use `nav_load_pair(name)` to publish both together. Static BSP traces and potential visibility alone cannot establish live movement clearance or actual sight. See the [loading](docs/navigation/phases/n01-loading-validation.md), [collision](docs/navigation/phases/n02-bsp-contents-collision.md) and [routing](docs/navigation/phases/n04-pathfinding-smoothing.md) plans for the proposed fixes.

## Planned work

The design calls for one Metamod-enabled AMXX module with portable BSP and NAV services, a shared runtime, autonomous NPCs that preserve player slots and optional learning from aggregate player observations. Pawn scripts would define game modes. These features are planned. The current module configuration uses [AMXX lifecycle callbacks](src/moduleconfig.h).

Start with the [architecture](docs/architecture/layered-architecture.md), [navigation roadmap](docs/navigation/roadmap.md) and [NPC roadmap](docs/npc/architecture.md). The [delivery sequence](docs/implementation-sequence.md) explains dependencies across the 23 phases. The [tracker](docs/implementation-status.md) records acceptance work separately from existing code.

## Requirements

- A GoldSrc server with AMX Mod X and the appropriate 32-bit module binary for Windows x86 or Linux i386.
- A matching BSP and NAV file for route testing. Place them in the active game's maps directory, for example `cstrike/maps/de_dust2.bsp` and `cstrike/maps/de_dust2.nav`.
- For the optional demo, the AMXX compiler, standard includes, Fakemeta and the matching NavMesh include.

## Installation

1. Obtain the appropriate binary from [Releases](https://github.com/ZeroDiamond7601/amxmodx-navmesh/releases) or build it below. Use the matching include and plugin version.
2. In the active game directory, copy `navmesh_amxx.dll` on Windows or `navmesh_amxx_i386.so` on Linux into `addons/amxmodx/modules/`.
3. Add a line containing `navmesh` to `addons/amxmodx/configs/modules.ini`. Copy [navmesh.inc](scripting/include/navmesh.inc) into the Pawn compiler's include directory.
4. For the demo, compile [navmesh_test.sma](scripting/navmesh_test.sma) or use its matching packaged plugin. Place `navmesh_test.amxx` in `addons/amxmodx/plugins/` and add its filename to `addons/amxmodx/configs/plugins.ini`.
5. Restart the server. Check `amxx modules`, `amxx plugins` and the map-load messages. With the demo enabled, use `/navinfo` in chat, then try `/navpath` and `/navasync`.

If no areas appear, check the BSP and NAV load messages separately. The demo loads the BSP first so the NAV loader can use its ladder data. If async results never arrive, check that the completion pump is running.

## Building from source

Use CMake 3.15 or newer with a C++17 toolchain. Run commands from the repository root. The [CMake project](CMakeLists.txt) builds the static core and enables the AMXX module by default. The [build workflow](.github/workflows/build.yml) also shows Pawn compilation and packaging.

### Linux i386

On Debian or Ubuntu with multilib support, install the build tools and configure the module.

```sh
sudo apt-get install gcc-multilib g++-multilib cmake make
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
```

Expected module path is `build/navmesh_amxx_i386.so`.

### Windows x86

Use a Visual Studio installation with the C++ desktop workload and Win32 tools.

```powershell
cmake -S . -B build -A Win32
cmake --build build --config Release
```

Expected module path is `build/Release/navmesh_amxx.dll`.

### Portable core

To build just the portable library, use a separate build directory.

```sh
cmake -S . -B build-core -DBUILD_AMXX_MODULE=OFF
cmake --build build-core --target nav_core --config Release
```

## Pawn usage

The following example reads the area count from an already loaded mesh. For startup and explicit loading, see [the demo](scripting/navmesh_test.sma).

```pawn
#include <amxmodx>
#include <navmesh>

public plugin_init()
{
    register_plugin("NAV status", "1.0", "Example")
    register_srvcmd("nav_status", "ShowNavStatus")
}

public ShowNavStatus()
{
    if (!nav_is_loaded())
    {
        server_print("No navigation mesh loaded")
        return PLUGIN_HANDLED
    }

    server_print("Navigation areas %d", nav_get_area_count())
    return PLUGIN_HANDLED
}
```

| Task | Pawn calls |
| --- | --- |
| Load the current map by name | `bsp_load_map`, then `nav_load` |
| Request a path immediately | `nav_build_path`, then inspect the returned handle |
| Request background work | Save the task ID from `nav_build_path_async` and match it in `nav_on_path_computed` |
| Inspect and release a path | `nav_path_get_segment_count`, `nav_path_get_point`, `nav_path_destroy` |

For the current AMXX setup, arrange one per-frame call to `nav_process_async()` as shown in the demo. Avoid duplicate polling when the demo already provides it. Release owned paths after use. The global clear operation affects other consumers too.

## Community and support

Search [existing issues](https://github.com/ZeroDiamond7601/amxmodx-navmesh/issues) first. Choose the form that fits your report.

| Form | Useful details |
| --- | --- |
| [Report a bug](https://github.com/ZeroDiamond7601/amxmodx-navmesh/issues/new?template=01-bug-report.yml) | Module and host versions, steps to reproduce and sanitized errors |
| [Report a map or route failure](https://github.com/ZeroDiamond7601/amxmodx-navmesh/issues/new?template=02-map-route.yml) | Map revision, start, goal, actual endpoint, hull and obstacles |
| [Propose a feature](https://github.com/ZeroDiamond7601/amxmodx-navmesh/issues/new?template=03-feature-proposal.yml) | Use case, expected behavior and a way to verify it |

Keep credentials, player identifiers and private logs out of public reports. Share only fixtures you have permission to redistribute.

## Development and testing

[Build from source](#building-from-source) · [Contribution guide](CONTRIBUTING.md) · [Pull request checklist](.github/PULL_REQUEST_TEMPLATE.md) · [Changelog](CHANGELOG.md)

Read [Contributing](CONTRIBUTING.md) for review expectations, the [source layout](docs/architecture/source-layout.md) for current and proposed paths, and [testing and replay](docs/testing/testing-replay.md) for planned verification. The first development stage pairs [NPC feasibility](docs/npc/phases/00-feasibility.md) with [map validation](docs/navigation/phases/n01-loading-validation.md).

Run `ctest --test-dir build -C Release --output-on-failure` after building with testing enabled. For a repeatable local run use `py scripts/test_stage0.py`. The [Stage 0 test guide](docs/testing/stage-0-automation.md) covers standalone loader tests and the experimental combined Metamod/AMXX build. The [Windows test report](docs/testing/stage-0-results.md) covers 21 isolated server scenarios, including strict map rejection, async reload and listener pause. Release builds keep manual polling by default.

## License and acknowledgments

Distributed under the [GNU General Public License v3.0](LICENSE). The project uses the AMX Mod X, Metamod and Half-Life SDKs and credits ReGameDLL. See the [bundled dependencies](sdk) for their respective notices.

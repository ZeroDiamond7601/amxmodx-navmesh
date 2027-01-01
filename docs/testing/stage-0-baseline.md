# Stage 0 baseline

**Historical snapshot.** These results predate the paired loader and the live trial driver. Use the [current test runner](stage-0-automation.md) and [latest evidence](stage-0-results.md) for the active build.

[Tracker](../implementation-status.md) · [N1](../navigation/phases/n01-loading-validation.md) · [NPC 0](../npc/phases/00-feasibility.md)

## Reproduce

Use separate build directories. These tests write only synthetic map files under a fresh temporary directory. No game installation is required.

```sh
cmake -S . -B build-core -DBUILD_AMXX_MODULE=OFF -DBUILD_TESTING=ON
cmake --build build-core --config Release
ctest --test-dir build-core -C Release --output-on-failure

cmake -S . -B build-host -DNAVMESH_HOST_PROBE=ON -DBUILD_TESTING=ON
cmake --build build-host --config Release
ctest --test-dir build-host -C Release -V
```

With Visual Studio add `-A Win32` to both configure commands. On Linux use a 32-bit multilib toolchain and add `-DCMAKE_BUILD_TYPE=Release`. The alternate Linux build command `make NAVMESH_HOST_PROBE=1` places the probe under `build-probe-make/`. Keep the probe separate from release artifacts.

Local run on Windows x86, MSVC 19.51.36248, Release, base `e8c4451` plus Stage 0 edits, bundled SDKs. Core-only and default module builds each passed 2/2 tests. The probe build passed 5/5. All three configurations passed ten consecutive runs with `--repeat until-fail:10`. Linux CI is configured and awaits a run. This evidence covers local development builds only.

## N1.1 loader baseline

The [fixture builder](../../tests/fixtures/map_fixture.h) writes little-endian fields independently of the production serializer. All offsets are decimal bytes, starting at zero.

| Fixture | Layout and expected values |
| --- | --- |
| BSP v30, revision A | 448 bytes. Version at 0, 15 offset/length pairs from 4. Entities at 124, plane at 212, node at 232, clipnode at 256, leaves at 264, models at 320 and 384. Two entities, world and brush model *1, solid and empty leaves separated at z=0. Parser fixture only. |
| NAV v4 | 142 bytes. Magic at 0, version at 4, BSP size at 8, area count at 12, areas 7 and 42 at 16 and 79. East and west links resolve reciprocally. |
| NAV v5 | 155 bytes. Place count at 12, length at 14, NUL-terminated Yard at 16, area count at 21, areas at 25 and 90. Place index 1. |
| Tactical variant | Add 47 bytes to the first area and shift the second by 47. Hiding spot 101, approach to area 42 and an encounter referring to 101. |

[Portable tests](../../tests/unit/loading_baseline.cpp) cover file and memory loads. Both NAV versions accept stored BSP sizes 0, 448 and 449, with and without tactical records. Truncating the last byte fails. Missing or stale adjacent metadata leaves the base NAV readable. The [ReGameDLL reference review](../navigation/reference-improvements.md#file-compatibility) distinguishes a sanity check rejecting zero and mismatched sizes from a normal load warning and continuing. This comparison uses source review, with no ReGameDLL execution.

- Explicit existing paths select the requested file. Relative `maps/` works alone. With all roots present, logical name `room` selects the CS BSP and CZ NAV. Empty NAV input inherits the BSP name without its root. Revisions A and B have equal length and different bytes.
- A missing replacement discards the old data. Failed NAV replacement invalidates an issued two-segment path handle without sending another success forward. Unload clears counts and identity.
- The simulated host observed map forward arguments (BSP loaded, NAV loaded, areas) of (1,0,0) then (1,1,2) for BSP first and (0,1,2) then (1,1,2) for NAV first. Empty NAV input without a BSP fails.

These observations describe the N1.1 run before the resolver changed. The current tests check the corrections below. NAV parse failures after selection still need the N1.5 transaction work.

## N1.2 map selection and identity

The [shared resolver](../../src/core/io/map_source.cpp) reads a regular file through one retained stream. The Pawn adapter uses AMXX BuildPathnameR to obtain the current game directory. The host harness supplies a simulated root.

- A bare name tries the loaded partner's directory, then the active game's maps directory, then sibling cstrike, czero and valve directories in that order. Without an active root or partner, conflicting candidates under the current directory are ambiguous. A named partner must match. A standalone load for a different name now drops the prior partner.
- Explicit filenames must end in the requested extension. Missing files never fall back. Both slash styles work. Windows folds ASCII case and Linux compares exact spelling. Inputs of 1024 bytes or longer fail. The current file input ceiling is 128 MiB per file pending resource admission measurements.
- Pairing different directories requires AMXX local info `navmesh_allow_cross_game` set to `1`. Set `navmesh_verbose_loads` to `1` to log attempts. Both switches default off. Empty NAV input inherits the named BSP. An unresolved request leaves the current world and handles intact and emits no success forward.
- Each parsed source records its origin, logical name, canonical path and root for files, byte count, format version and FNV-1a 64-bit fingerprint over the parser input. The identifier `fnv1a64-v1` distinguishes the algorithm. It detects ordinary edits and provides no authenticity guarantee. Memory callers may supply a logical name. Tests cover renaming, replacing equal-length bytes while restoring the timestamp, changing files after selection, and CS/CZ roots from a different working directory.
- At this checkpoint cache persistence and live root discovery were pending. See the [later loader results](stage-0-results.md#n1-loaders).

## N1.3 BSP candidate validation

[Validator](../../src/bsp/loading/validation.cpp) · [Test matrix](../../tests/unit/bsp_validation.cpp)

Each load validates a private candidate. A failed replacement preserves the active BSP and its source identity. The DLL test also checks the old route handle and the absence of a new success forward. A successful load moves the owning byte buffer and its views together.

- Synthetic disk and memory tests compare rejection reasons for truncated or overlapping lumps, partial records, cycles, invalid roots, leaf and contents encodings, nonfinite planes, bad brush references and broken entity syntax. A shared subtree passes.
- An external WAD texture and a triangle with a reversed edge pass. Bad texture offsets, invalid texinfo, edge and surfedge indices, face ranges and lighting or visibility offsets fail. Absent optional lumps are accepted where no record requires them. Malformed references currently reject the candidate. Detailed PVS and light decoding still belongs to N9.
- Initial admission limits include 128 tree levels, 65,536 nodes per tree table and 4 MiB of entity text. Confirm the limits against larger custom maps before general release.
- Win32 read-only local checks used `bsp_validation.exe <map.bsp>` on cs_assault, cs_italy, cs_office, de_aztec, de_dust, de_dust2, de_inferno, de_nuke and de_train. All nine files passed with matching fingerprints, model counts and leaf counts across both input paths. No game files are included in this repository.

## 0.1 combined host probe

The [host harness](../../tests/integration/host_probe.cpp) loads the compiled library and supplies simulated engine, Metamod and AMXX functions. The [compatibility header](../../src/integration/engine/compat/archtypes.h) supplies missing HLSDK integer types without editing the SDK. Win32 `dumpbin /exports` confirmed `GiveFnptrsToDll`, Meta and AMXX query, attach and detach exports, plus plugin lifecycle exports. Probe DLL SHA-256 for the recorded run was `35F32F3A4A11AC9F4D12BD45181CF3E3C755FA3D23CC1703A8128DE221A964F8`.

1. Meta attached first. Missing AMXX functions failed before native registration. Successful attach and plugins-loaded calls tolerated repetition with one native set and two forward registrations. The same probe identity appeared through detach.
2. Activation observed a simulated 32-client limit without loading maps. Deactivation cleared the first world. On the next activation, two manual polls delivered nothing. The post-frame hook delivered one of eight requests on the initiating thread. Its listener reloaded NAV and polled again. No stale callback followed. Pre-deactivation, post-activation and post-frame hooks returned ignored.
3. After plugin unloading, AMXX detached before Meta. On a second lifetime AMXX loaded first, manual polling delivered one completion without Meta, and Meta detached before AMXX. The library unloaded within the test timeout.

**Open evidence.** Run isolated Windows x86 and Linux i386 servers with identified engine, game DLL, Metamod and AMXX versions. Compare startup, precache, plugin initialization, activation, map changes and shutdown against probe logs with and without the Pawn demo. Check actual frame counts, early forward visibility, partial hook availability and worker retirement. The harness also observes a simulated pre-worldspawn hook returning ignored and a new map load after AMXX plugin teardown without Meta. It does not run the Pawn VM or prove live callback ordering. No live configuration is approved yet.

## 0.2 slot-free entity trial

[Entity test](../../tests/integration/entity_probe.cpp) · [Engine adapter](../../src/integration/engine/entity_probe.h)

This separate executable uses the SDK callback tables with a simulated world and 32 occupied client slots. No live spawn command is installed.

- With 36 slots including world, 33 were occupied at baseline. A reserve of three blocked allocation. A reserve of two allowed one info_target at index 33 after a standing hull trace found world ground. Game spawn preceded bounds and origin. Occupancy rose to 34 and returned to 33 after confirmed removal.
- Blocked placement, missing callbacks, client index, client flags, game rejection and serial changes during spawn failed. Deferred removal stayed charged. Repeated removal and external index reuse issued no duplicate removal. All simulated clients retained their original serial and flags.
- Live work still requires controlled operator activation, client hook counts, observer evidence with a full server, real deferred frees and a verified level transition. See the model trial below.

## 0.3 model trial

[Model test](../../tests/integration/model_probe.cpp) · [Studio metadata probe](../../src/integration/engine/model_probe.h)

The executable simulates one precache window per map. Reusing a path avoids a second registration. A missing idle sequence disables that profile. Missing movement falls back to idle. Truncated data, an out-of-range sequence table, an engine rejection and a late request do not invalidate the other profile.

A read-only run of `model_probe.exe <hostage.mdl> <gign.mdl>` inspected local studio v10 sequence metadata. Hostage resolved idle1 to 13 and walk to 0. GIGN resolved idle1 to 1 and walk to 3. The callback is simulated even when using real model files. These checks cover sequence discovery only. Full studio file validation and actual rendering are outside this executable.

Keep 0.3 open until the server confirms the precache window and two observers verify orientation, bounds, scale, eye and floor alignment, movement and visibility after reentry. No live model registration is enabled.

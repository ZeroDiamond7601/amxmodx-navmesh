# N12 — Compatibility, performance and release verification

Verify the combined module with NPC simulation disabled first. Repeat navigation smoke tests with NPCs active on the same binary when available. Record pending controller tests for NPC Phase 10. [Layered architecture](../../architecture/layered-architecture.md)

[NAV and BSP roadmap](../roadmap.md#goal-and-sequence) · [N11 diagnostics](n11-pawn-api-diagnostics.md) · [Evaluation guide](../modern-techniques.md#server-performance-and-evaluation) · [Player learning](../../learning/player-navigation-learning.md#work-sequence) · [NPC Phase 1](../../npc/phases/01-navigation.md)

**Planning only.** This is a release verification plan. No build, benchmark, server run or release is claimed. Begin adding fixtures with each earlier phase. N12 combines their evidence against the same proposed release candidate.

## Outcome

A maintainer can decide which features to ship on Windows x86 and Linux i386, reproduce a failure and revert a release. A server operator can tell which workloads were measured, what happens under overload and whether optional learning improved gameplay. NPC development receives a verified navigation contract with outstanding controller-dependent checks clearly identified.

## Current behavior to reproduce

| Source | Observation and verification gap |
| --- | --- |
| [CMake configuration](../../../CMakeLists.txt#L1) | C++17 and BUILD_AMXX_MODULE separate the core and module builds. Linux module builds add 32-bit flags. A host-width core run alone cannot establish module compatibility. |
| [Core and module sources](../../../CMakeLists.txt#L49) | nav_core is static. Async and AMXX sources join the shared module. The current target list has no standalone regression target. Include module-level lifetime tests in a separate lane. |
| [Makefile](../../../Makefile#L19) | The Linux build maintains its own source list and flags. Compare it with CMake when files, dependencies or compile definitions change. |
| [CI builds](../../../.github/workflows/build.yml#L13) and [Pawn compilation](../../../.github/workflows/build.yml#L80) | Existing jobs build Linux, Windows and Pawn artifacts. Compilation alone cannot verify a running server, movement semantics or callback ownership. |
| [Tagged release](../../../.github/workflows/build.yml#L159) | The release job depends on three build jobs. Packaging copies the include, plugin sources and README alongside artifacts. Plan verification of the exact assembled archive before publication. |
| [Install guide](../../../README.md#installation) and [module version](../../../src/moduleconfig.h#L25) | The guide expects platform-specific module names, a modules.ini entry and the include. Verify discovery, version consistency, upgrade and rollback from a clean installation. |

## Proposed release contract

Track each case as passed, failed, blocked, skipped with reason or inapplicable with rationale. Attach platform, commit, artifact digest, toolchain, server and AMXX versions, fixture identity, map fingerprints, settings, seed, run count, observations and expected result. A missing required result blocks the corresponding release claim.

| Gate | Required evidence | Failure response |
| --- | --- | --- |
| Core correctness | N1–N5 geometry, parsing, reference searches, actions and round trips on supported configurations | Block release for invalid routes, silent corruption or incompatible data reuse. |
| Server integrity | N6–N9 lifecycle, obstacle, export and observation tests under reload and pressure | Block on stale publication, unsafe cleanup, lost authored data or unbounded resource growth. |
| Public compatibility | N11 manifests, legacy plugins, runtime forwards and clean installs on both platforms | Resolve or explicitly version a breaking change before release. |
| Performance | Repeated representative workloads against an agreed baseline and recorded budgets | Investigate regressions. Disable an optional optimization if the baseline remains viable. |
| Experimental features | Separate evidence for each algorithm, learning mode and controller-dependent feature | Keep unproven features disabled or clearly unavailable. Never silently downgrade mandatory safety checks. |
| Distribution | Verified archive, migration notes, known limitations and rollback rehearsal | Withhold the candidate until the packaged files pass. |

## Player learning contract

Use [L6 evaluation](../../learning/player-navigation-learning.md#work-sequence), [N10 guidance](n10-tactical-queries-shared-routes.md#player-learning-contract) and [N11 controls](n11-pawn-api-diagnostics.md#player-learning-contract). Evaluate collection overhead, prediction quality and gameplay separately.

1. Partition evidence before tuning. Hold out later rounds for local evaluation and at least one participating server for community claims. Hold out maps when claiming transfer to unseen maps. Keep duplicated imports and related sessions in one partition.
2. Freeze the baseline, map and movement revisions, candidate policy and outcome measures. Compare off, observe, shadow and apply on matching scenarios. Keep human demonstrations separate from NPC runs influenced by earlier policies.
3. Measure timing error, verified discoveries, false links, route completion, failed actions, blocked time, doorway throughput, worst wait and route switching. Compare by profile and map. Include queue pressure, drops, CPU, storage growth and frame-time tails.
4. Replay identical permitted observations with different hidden opponent positions. Require the same tactical decision until new legitimate evidence arrives. Reject impossible transitions and unapproved topology changes regardless of speed gains.
5. Exercise sharing disabled, storage failure, incompatible imports, retention, per-source removal and reset. Verify that rollback restores deterministic decisions under identical current obstacles and clears dependent fields.

If live evidence is insufficient, publish only verified collection and replay results. Keep adaptive routing off by default until held-out improvement, resource cost and fairness are demonstrated together.

## Work sequence

### N12.1 — Define the build and evidence matrix

**Relevant files** — [CMake](../../../CMakeLists.txt), [Makefile](../../../Makefile), [workflow](../../../.github/workflows/build.yml).

- Separate fast portable core tests, target-width tests, module builds, Pawn compile checks, live server integration and long stress runs. Assign a required lane to each supported feature.
- Exercise MSVC Win32 and Linux i386 release artifacts. Check binary architecture, runtime dependencies, module identity and exported entry points. Include debug instrumentation where supported and distinguish it from release timing.
- Pin the candidate revision and record exact compiler, dependency and SDK versions. Compare CMake and Makefile module behavior. Keep platform-specific expected differences visible.

**Exit check** — A reviewer can trace every shipped binary to a build and required test set. A missing lane cannot produce an all-green report.

### N12.2 — Assemble the deterministic regression corpus

**Relevant files** — [BSP loader](../../../src/bsp/bsp_file.cpp), [NAV loader](../../../src/nav/nav_file.cpp), [generator](../../../src/nav/nav_generator.cpp), [N11 laboratory](n11-pawn-api-diagnostics.md).

| Coverage | Reference checks |
| --- | --- |
| N1–N2 | Invalid sections, same-name map replacement, cache corruption, point contents, hull contacts and ground support. |
| N3–N5 | Stacked slopes, portals, directed drops, partial paths, movement thresholds, smoothing and action preservation. |
| N6–N7 | Controlled queue ordering, replacement during search, changing passage permissions and obstacle invalidation. |
| N8–N9 | Generated grid connectivity, edit rollback, save failure, reload equivalence, PVS/PAS boundaries, materials and light styles. |
| N10–N11 | Shared costs against forward search, tactical rejection reasons, buffer lengths, plugin ownership and callback order. |

- Use redistributable synthetic fixtures with independently calculated answers. Reference locally available game maps by fingerprint. Exclude commercial assets and player histories from repository fixtures.
- Compare exact IDs, legal transitions, statuses and counts. Declare tolerances for floats before running. Permit equivalent optimal paths when ties are allowed. Preserve minimized failing scenarios and reviewed baseline changes.

**Exit check** — A deliberately altered expected direction, visibility bit or action fails the correct case on both target platforms.

### N12.3 — Validate engine and Pawn integration

**Relevant files** — [module lifecycle](../../../src/amxx/amxx_api.cpp), [include](../../../scripting/include/navmesh.inc), [demo](../../../scripting/navmesh_test.sma), [NPC consumer plan](../../npc/phases/01-navigation.md).

- Install one combined project module on clean local servers. Verify Metamod hooks and AMXX bindings share a runtime. Exercise automatic map setup and completion delivery with and without the legacy demo.
- Compile representative unchanged plugin sources. Run baseline compiled plugins where available and exercise new examples alongside them. Cover missing NAV, BSP-only observation, failure recovery, invalid handles and both forwards.
- Compare N2 traces with the engine on recorded positions, hulls and brush states. Check jumps, ladders, doors and lighting with controlled server scenarios. Record static versus live differences and unresolved assumptions.
- Verify which actions can be demonstrated with test clients. Keep execution claims for a future slot-free NPC controller pending until that controller exists.

**Exit check** — Both servers load their packaged module and plugins. Differences have reproducible inputs, an explanation and a disposition.

### N12.4 — Stress concurrency, lifecycle and recovery

**Relevant files** — [async implementation](../../../src/nav/async_pathfinder.cpp), [N6 lifecycle](n06-async-lifecycle.md), [N7 obstacles](n07-runtime-obstacles.md).

- Force completion during cancellation, map reload, plugin unload and shutdown. Exercise callback reentrancy, rapid goal changes, reused client slots and repeated manual polling.
- Run prolonged map rotations with obstacle updates, saturated queues, learning writes and cache eviction. Track live handles, jobs, threads, retained snapshots, allocator usage and file descriptors at comparable idle points.
- Inject interrupted export, unavailable storage and incompatible caches in disposable test directories. Verify previous files and active snapshots survive. Use supported memory and race diagnostics alongside real 32-bit process measurements.

**Exit check** — No retired consumer receives a result. Queues drain within declared bounds and retained resources stabilize after warm-up. Unexplained growth blocks release.

### N12.5 — Establish server budgets and horde benchmarks

**Relevant files** — [evaluation guide](../modern-techniques.md#server-performance-and-evaluation), [N10 field plan](n10-tactical-queries-shared-routes.md).

- Record hardware, server frame target, tick settings, map complexity, connected client load and background work. Measure the server without navigation traffic, then with the deterministic baseline. Derive available frame time and memory headroom before evaluating candidates.
- Run paired cold and warm trials with 1, 8, 16, 32 and 64 synthetic agents. Include shared goals, unrelated targets, mixed profiles, a sealed door, knockback, moving targets, opposing traffic and stacked floors. Increase load separately until admission or fallback activates.
- Record trial duration, warm-up, repetitions and variability. Measure load time, peak memory, expansions, median and p95 query time, queue age, p95 and p99 frame time, deadline misses, throughput and dropped work. Separate worker CPU from server-thread cost.
- Report simulated route throughput separately from live arrivals, collisions, stuck time and worst wait. Check instrumentation overhead with overlays off and on. Publish tested limits per platform without extrapolating NPC capacity.

**Exit check** — Each proposed default has a measured budget, overload behavior and reproducible workload. A faster average cannot conceal a frame-time or starvation regression.

### N12.6 — Decide which optional algorithms to enable

**Relevant files** — [N4 search](n04-pathfinding-smoothing.md), [N9 filtering](n09-visibility-surface-data.md), [N10 guidance](n10-tactical-queries-shared-routes.md).

- Compare scalar versus SIMD filtering, uncached versus cached queries, ordinary A* versus ALT, fresh searches versus repairs, and individual routes versus shared fields. Include preprocessing time, memory, rebuild frequency and break-even workload.
- Evaluate hierarchy, density guidance, assignments and local avoidance only where implementations and suitable consumers exist. Change one factor at a time before testing supported combinations.
- For exact methods require equivalent legal outcomes and costs. For approximations publish quality loss, worst cases, benefit and fallback. Disable options with inconclusive gains or incompatible hardware.

**Exit check** — Each option has an independent enable, disable or defer decision with supporting evidence. The deterministic fallback remains usable.

### N12.7 — Evaluate learning and rollback

**Relevant files** — [learning workflow](../../learning/player-navigation-learning.md), [N11 controls](n11-pawn-api-diagnostics.md).

- Run the held-out comparison above with sparse and high-traffic cohorts. Report uncertainty by server or round and retain negative outcomes. Check whether one server, a repeated loop or a particular profile dominates.
- Test identical inputs after disabling guidance, deleting an imported batch and restoring the baseline. Verify local-only operation and inspect exported fields for unwanted data.
- Separate decisions for observation, shadow comparisons, local application and community evidence. Record unavailable live cases as pending.

**Exit check** — Observation and shadow leave active routes unchanged. Applied changes are reversible, bounded and supported by independent evidence before enabling them.

### N12.8 — Verify the archive and hand off to NPC development

**Relevant files** — [release packaging](../../../.github/workflows/build.yml#L190), [module configuration](../../../src/moduleconfig.h), [README](../../../README.md#installation), [NPC Phase 1](../../npc/phases/01-navigation.md).

- Compare version, tag, module metadata and included API. Inspect archive paths for navmesh_amxx.dll, navmesh_amxx_i386.so, the include, plugin sources, compiled examples, applicable licenses and installation notes. Exclude local maps, personal settings and learning stores.
- Extract the exact candidate to clean test locations. Repeat installation, map load, route, callback, cleanup and restart checks. Rehearse an upgrade and downgrade using copies of existing configuration and evidence. Preserve incompatible persistent data for recovery.
- Attach compatibility results, performance envelopes, feature defaults, known limitations and migration steps. Require the verified artifact identity to match any later publication. Publication is a separate release action.
- Map evidence to NPC Phase 1. Record outstanding engine, entity, motion, perception and combat tests in the [NPC roadmap](../../npc/architecture.md#development-roadmap). Navigation readiness alone cannot certify an NPC controller.

**Exit check** — A clean user can install and revert the verified package on both platforms. The consumer handoff lists supported operations, limitations and required follow-up tests.

## Acceptance matrix

| Fixture | Required result |
| --- | --- |
| Host-width core passes, target module missing | Target gate remains incomplete. |
| Linux Makefile and CMake builds | Comparable supported behavior and documented differences. |
| Same-name map with different geometry | No stale cache, field or approval. |
| Directed drop after smoothing and reload | No illegal ascent or skipped action. |
| Malformed input or interrupted write | Explicit failure with prior revision intact. |
| Plugin unload during callback | No late publication or cross-owner cleanup. |
| Map rotation under queue saturation | Bounded backlog and stable idle resource counts. |
| Mixed profiles chasing a moving target | Legal paths and recorded fallback cost. |
| Optional optimization improves mean only | Tail latency and quality still determine eligibility. |
| Community duplicate and held-out server | No data leakage or duplicate contribution. |
| Off, observe, shadow, apply and reset | Mode-specific behavior and reproducible rollback. |
| Clean install and downgrade | Correct binaries, usable examples and preserved data. |

## Navigation release boundary

Run the [shared test matrix](../../testing/testing-replay.md) for portable code and combined-host navigation with NPC simulation disabled. Label synthetic actor counts explicitly. Include property checks, differential solvers, interrupted writes, limited memory, long idle sessions and server restart. Hand controller-dependent results to NPC 10 with their expected inputs and pending status. Repeat relevant checks when a shared dependency changes. [Delivery stages](../../implementation-sequence.md#delivery-stages)

## Independent release references

Freeze thresholds before optimization. Compare small directed graphs against independent exhaustive solutions, geometry against analytic fixtures and timed routes against bounded time expansion. Apply translation, reordering, clearance and doorway mutations with declared invariants.

Rotate maps through repeated cancellation, failed publication, restart and shutdown. Measure retained memory and worst individual service delay with diagnostics off. Pair server traces with controlled client observations and neighboring plugin runs. Publish the [admission envelope](../../runtime/resource-admission.md) and preserve first failures.

## N12 completion checklist

- [ ] A clean packaged run includes independent oracle results, fault recovery and maximum service delay by workload.
- [ ] Required target builds and deterministic regression reports match the candidate.
- [ ] Live engine and Pawn integration pass on both supported platforms.
- [ ] Stress, recovery and resource stability evidence meets declared limits.
- [ ] Performance budgets and optional feature decisions are published per workload.
- [ ] Learning evaluation distinguishes verified benefits from pending experiments.
- [ ] Archive, installation, migration, rollback and NPC handoff are reviewed.

**Start with N12.1 while implementing N1.** Capture the baseline before behavior changes. Reserve final release verification for the exact candidate assembled after the earlier phases.

# NavMesh Core — NAV and BSP roadmap

All 12 navigation phases target one Metamod-enabled AMXX module. NPC [Phase 0](../npc/phases/00-feasibility.md) verifies the engine boundary early. Keep portable tests and live integration evidence distinct. [Layered architecture](../architecture/layered-architecture.md)

Follow the [review decisions](../architecture/architecture-review.md#navigation-correctness-decisions) and [staged implementation order](../implementation-sequence.md). Define N5 capability inputs before finalizing N4, prove local area connectivity across N3 and N7, and publish N8 geometry independently of pending N9 analysis. Run N11 compatibility fixtures and N12 baselines with each owning milestone. NPC Phase 10 repeats affected checks on the integrated package.

**Status** — All 12 phases have detailed plans covering 94 milestones. The seven N1 milestones have [Windows test evidence](../testing/stage-0-results.md). Keep Linux verification open and capture N12 evidence throughout development.

## Integration checkpoints

| Work | Required handoff |
| --- | --- |
| N1–N3 alongside NPC 0 | Apply [geometry conventions](geometry-conventions.md) and [certify one authored room](certification.md). Compare live and analytic cases before strict placement. |
| N4–N6 with NPC 1–3 | Preserve viable timed arrivals through smoothing. Isolate traversal trials. Enforce [resource limits](../runtime/resource-admission.md) and [callback boundaries](../runtime/runtime-transactions.md). |
| N7–N10 with NPC 3–6 | Separate occupancy from leases, reopen negative results and test private knowledge. Run the small wave before generation and full field benchmarks. |
| N11–N12 throughout | Verify [host capabilities](../architecture/host-capabilities.md), independent references, failure recovery and [learning withdrawal](../learning/evaluation.md). Publish supported combinations only. |

Follow the [cross-phase sequence](../implementation-sequence.md). Keep N8 generation independent of early authored-map approval. Pass only [authorized observations](../runtime/information-boundaries.md) to tactical ranking.

## Goal and sequence

**Server feature — [Learning from player movement](../learning/player-navigation-learning.md).** Let live servers collect anonymous aggregate evidence for travel times, route choices, and missing connections even with NPC simulation disabled. N1 defines data compatibility, N6 budgets collection, N8 validates discoveries, N10 applies approved guidance, N11 exposes operator controls, and N12 tests whether it helps.

Use the [modern navigation guide](modern-techniques.md) to choose algorithms by workload. Treat advanced algorithms as experiments until measurements establish correctness, memory use, and gameplay benefits on the intended server.

Keep NavMesh Core independently testable and integrate it into the combined server module. Run [NPC Phase 0](../npc/phases/00-feasibility.md) alongside N1 baseline work. Use synthetic controllers for portable navigation tests and record live traversal evidence in NPC Phase 3. A Pawn plugin can query placement, request a profile-aware route and inspect failure reasons with NPC simulation disabled.

N1–N6 establish the correctness baseline. N7–N10 extend the system. N11 consolidates the public interface and tools. N12 verifies the release. Add tests, diagnostics, and compatibility checks within every phase.

See [navigation improvements from ReGameDLL ZBots and L4D2](reference-improvements.md) for the source locations, proposed GoldSrc adaptations, and individual acceptance tests. The first priorities are directed links, usable portal width, explicit traversal actions, and a progress cursor that cannot skip floors.

| Phase | Priority | Deliverable | Acceptance example |
| --- | --- | --- | --- |
| [N1](phases/n01-loading-validation.md) | Critical | Loading, validation, map identity, and derived caches | Same-named maps cannot silently mix. A stale cache is ignored. A failed same-world reload preserves the active data. |
| [N2](phases/n02-bsp-contents-collision.md) | Critical | BSP contents and collision | Point contents and hull traces agree with the engine on a recorded set of static geometry cases. |
| [N3](phases/n03-nav-geometry-connectivity.md) | Critical | NAV geometry, grid, connectivity, and player matching | Stacked floors, sloped areas, narrow portals, and directed links resolve correctly. Ambiguous observations cannot create false crossings. |
| [N4](phases/n04-pathfinding-smoothing.md) | Critical | A* correctness, route costs, and smoothing | A disconnected path stops at a reachable point or fails. Shortcuts preserve clearance and floor support. Learned costs agree with reference search. |
| [N5](phases/n05-movement-traversal.md) | Critical | Movement profiles and traversal | A walker avoids unsupported transitions. A capable agent receives explicit entry and exit actions. |
| [N6](phases/n06-async-lifecycle.md) | Critical | Async work, lifecycle, and learning budgets | Reloading or cancelling cannot publish stale routes. Observation overload leaves gameplay capacity available. |
| [N7](phases/n07-runtime-obstacles.md) | High | Runtime obstacles and interactions | A barricade changes the affected routes and removing it restores connectivity without rewriting the NAV file. |
| [N8](phases/n08-nav-generation-editing.md) | High | Generation, editing, and validation | A generated mesh survives save and reload, with validated links, ladders, and a reproducible quality report. |
| [N9](phases/n09-visibility-surface-data.md) | High | Visibility, audibility, lighting, and materials | Cached and uncached queries agree. Missing data and approximate results are explicit. |
| [N10](phases/n10-tactical-queries-shared-routes.md) | High | Tactical queries and shared flow fields | Compatible agents can share destination costs with results checked against individual searches. |
| [N11](phases/n11-pawn-api-diagnostics.md) | High | Pawn API and diagnostics | Existing plugins compile unchanged. Operators can inspect a failed route and its map and movement constraints. |
| [N12](phases/n12-release-verification.md) | Critical | Compatibility, performance, and release | Windows x86 and Linux i386 builds pass the same regressions, integration cases, and stress runs. |

## N1–N6 — Reliable map queries and routing

### N1 — Loading and validation

Specify [cache identity and dependencies](phases/n01-loading-validation.md#derived-data-cache-contract). Support a cold load with no cache directory and a warm load with independently validated static sections.

Use one resolver for map names, explicit files, and automatic loading. Validate BSP v30 and NAV v4/v5 before publishing a map, compare the stored BSP size with the selected file, and expose the reason a component or pair was rejected. See the [detailed N1 plan](phases/n01-loading-validation.md).

### N2 — BSP contents and collision

See the [detailed N2 plan](phases/n02-bsp-contents-collision.md) for trace semantics, engine comparisons, integration checks, and acceptance cases.

Evaluate [layered clearance fields](modern-techniques.md#geometry-and-runtime-data) against hull traces. Establish swept-trajectory checks for special links before authorizing generated jumps.

- Correct [GetContents](../../src/bsp/bsp_file.cpp) to follow the point hull's BSP nodes to a leaf. It currently uses the point root with clipnodes. Bound traversal and distinguish invalid geometry from empty space.
- Verify point, standing, crouching, and large hull traces. Return valid hit fraction, endpoint, plane, contents, face, texture, brush model, start-solid and all-solid information where available. Compare clear, grazing, embedded, and fully blocked traces against engine results.
- Define world-only, static brush, and live engine queries separately. Test transformed brush models. Reserve current entity state for N7.
- Build position clearance, stand/crouch, ceiling, ground distance and normal, slope, walkability, direct travel, water depth, and wall thickness queries on verified primitives. Never substitute a smaller hull for a requested body without reporting it.

### N3 — NAV geometry and grid

See the [detailed N3 plan](phases/n03-nav-geometry-connectivity.md) for query contracts, graph revisions, edit safety, and [matching player movement](phases/n03-nav-geometry-connectivity.md#player-learning-contract) without changing live routes.

Build a compact runtime graph with compressed sparse row (CSR) storage and a predecessor index. Compare hierarchical regions with unrestricted search on large maps.

Build an incoming-edge index alongside outgoing adjacency. Preserve one-way travel and distinguish portal geometry from the portion an agent can actually cross. See [directed links and portals](reference-improvements.md#directed-links-and-portals).

- Check [area interpolation](../../src/nav/nav_area.cpp), including recomputing center height from all four corners. Validate actual portal overlap on each axis before accepting a walk connection.
- Compare [grid lookups](../../src/nav/nav_grid.cpp) with exhaustive nearest-point results on edges, stacked levels, negative coordinates, and small distance limits. Apply the caller's height tolerance at lookup time.
- Keep stable file IDs distinct from runtime indices. Maintain fast lookups across edits, rebuild the spatial index when extents change, and reconcile adjacency, ladders, approaches, and encounters after deletion.

### N4 — Search and smoothing

See the [detailed N4 plan](phases/n04-pathfinding-smoothing.md) for endpoint rules, directed search, route reconstruction, and the [player learning cost contract](phases/n04-pathfinding-smoothing.md#player-learning-cost-contract).

Benchmark [ALT landmarks and dynamic corridors](modern-techniques.md#route-search-and-maintenance) after baseline A* passes. Test funnel smoothing and local route repair after knockback or target movement.

- Replace mutable queue priorities and shared search fields in [A*](../../src/nav/nav_path.cpp) with immutable queue entries and per-query records. Compare costs against Dijkstra on small directed graphs.
- Distinguish complete, partial, unreachable, invalid start or goal, unavailable map, and cancelled outcomes. Validate same-area paths and parent chains. Never append an unreachable destination to a partial route.
- Use hull sweeps and floor support checks for raw walk legs and shortcuts. Preserve required actions. Evaluate funnel smoothing over verified portals. Keep the original valid corridor when optimization fails.

### N5 — Profiles and traversal

See the [detailed N5 plan](phases/n05-movement-traversal.md) for profile limits, directed action records, ladder exits, and [validation of player demonstrations](phases/n05-movement-traversal.md#player-learning-contract).

Define off-mesh links with launch conditions, landing support, posture, and gravity assumptions. Compare movement, waiting, and action costs in equivalent seconds.

Represent a drop with separate departure and landing points. Test each ladder exit independently in each direction. Keep these actions intact when projecting progress along a route. See [route details and traversal](reference-improvements.md#route-details-and-traversal).

Describe standing and crouching bounds, speed where relevant, step and slope limits, jump height and distance, safe drop, allowed actions, and cost preferences. Separate impossible actions from expensive ones.

Start with walks, steps, crouches, jumps, crouch jumps, directed drops, and ladders. Verify ladder endpoints before adding directed graph edges. Extend the action vocabulary for swimming, doors, breakables, moving platforms, and teleports when the associated runtime checks exist. Keep extra metadata outside the standard NAV v4/v5 encoding. Movement execution belongs to the consumer.

### N6 — Async work and shared access

See the [detailed N6 plan](phases/n06-async-lifecycle.md) for request ownership, cancellation, main-thread delivery, reload tests, and the [player learning workload](phases/n06-async-lifecycle.md#player-learning-contract).

Add [budgeted scheduling](modern-techniques.md#server-performance-and-evaluation), age waiting requests, coalesce duplicates, and cap main-thread completion work. Let NPC simulation tiers supply urgency and deadlines.

The [current manager](../../src/nav/async_pathfinder.cpp) has one worker and search takes a global lock. Establish independent query state before adding workers. Carry map generation, request ID, and consumer identity from submission through delivery. Bound queues, prioritize urgent work, cancel superseded requests, and release abandoned results. Keep engine calls and Pawn callbacks on the main thread.

Verify one shared navigation service throughout combined startup, map replacement and teardown. Exercise profile-aware queries, tickets and results from Pawn and internal consumers. Benchmark worker counts and allocations before adding concurrency.

## N7–N10 — Runtime and advanced navigation

### N7 — Runtime obstacles

See the [detailed N7 plan](phases/n07-runtime-obstacles.md) for live entity tracking, route invalidation, conditional actions, and [obstacle-aware player learning](phases/n07-runtime-obstacles.md#player-learning-contract).

Prototype [reservable actions and safe intervals](modern-techniques.md#dynamic-interactions) for predictable crossings. Compare D* Lite with fresh searches for persistent goals. Expose passage capacity for queues and bounded priority inheritance.

Apply closures immediately and batch expensive recomputations. Keep movable crowds separate from structural changes. See [runtime changes and crowds](reference-improvements.md#runtime-changes-and-crowds).

Layer temporary area restrictions, edge blocks, and costs over the static graph. Bind obstacles to live entity identities and track movement, destruction, and removal. Cover doors, rotating doors, breakables, walls and toggles, ladders, trains, platforms, conveyors, water, hurt volumes, push triggers, and teleporters. A trigger can change movement without blocking a hull.

Compare a detour with the cost of interacting with a destructible barricade. Return an interaction action only for capable agents. Support caller-supplied access restrictions and invalidate affected paths when an obstacle changes.

### N8 — Generation, editing, and validation

See the [detailed N8 plan](phases/n08-nav-generation-editing.md) for full generation, local repairs, safe export, and [review of player discoveries](phases/n08-nav-generation-editing.md#player-learning-contract).

Generate clearance annotations and candidate jump, vault, and climb links. Validate trajectories against live physics. Invalidate affected derived sections after edits or changes to movement assumptions.

The [generator](../../src/nav/nav_generator.cpp) currently looks up drop destinations and links ladders before its final grid rebuild. [AddArea](../../src/nav/nav_grid.cpp) skips insertion when the grid has no cells. Test generated connectivity independently of loading an existing file.

1. Load validated geometry, seed walkable regions, and sample multiple floors, ramps, stairs, vents, and water.
2. Build areas and initialize the grid before spatial queries. Connect and merge compatible areas, then rebuild the index.
3. Resolve jumps, directed drops, ladders, doors, breakables, and teleports. Generate supported tactical metadata.
4. Report disconnected components, unreachable spawns, same-floor overlaps, floating or embedded areas, blocked portals, invalid heights, impossible jumps, dangling ladders, and suspect one-way edges. Distinguish intentional isolation from errors.
5. Support progress and cancellation. Validate edits, check write and close errors, reload the saved file, and compare geometry, IDs, flags, places, links, and tactical records. Document the current writer's conversion to v5.

### N9 — Visibility and surface data

See the [detailed N9 plan](phases/n09-visibility-surface-data.md) for query semantics, row caching, surface sampling, tactical handoffs, and [player learning limits](phases/n09-visibility-surface-data.md#player-learning-contract).

Batch spatial and visibility queries over contiguous arrays. Compare optional SIMD filtering with scalar results, including borderline hulls and vertically overlapping areas.

Verify PVS and PAS leaf indexing, decompression boundaries, and missing-data behavior in [BSPFile](../../src/bsp/bsp_file.cpp). Cache frequently used rows with a memory budget and invalidate them on replacement. Batch candidate filtering before direct traces. Potential visibility and audibility alone cannot establish sight or hearing. Keep sound attenuation configurable.

Verify face selection, texture coordinates, material mappings, transparency, breakable classification, lightmap styles, ambient light, and surface brightness against known samples. Allow custom material mappings and report unavailable light data.

### N10 — Tactical data and shared routes

See the [detailed N10 plan](phases/n10-tactical-queries-shared-routes.md) for directed fields, tactical selection, reinforcement checks and [learned route guidance](phases/n10-tactical-queries-shared-routes.md#player-learning-contract).

Evaluate [traffic guidance and local movement](modern-techniques.md#horde-routing-and-local-movement) alongside shared fields. Supply influence, travel-time, and occupancy data for ORCA, density control, interception, and attack-position assignment. NPC Core selects velocity and owns tactical claims. N7 arbitrates physical passage leases.

Keep objective progress separate from pursuit fields. Give game modes travel-time and visibility queries for selecting plausible reinforcement positions. See [horde navigation and tactical queries](reference-improvements.md#horde-navigation-and-tactical-queries).

Expose hiding spots, approaches, and encounter paths. Add reachable-area searches, cover, ambush, sniper, defender, choke point, escape, flank, surrounding, and alternate-route queries. Allow consumers to supply danger and occupancy costs.

Benchmark reverse Dijkstra for many walkers heading to one target. Traverse incoming edges so one-way drops stay directional. Key shared fields by destination, movement profile, map generation, and applicable obstacle costs. Compare with independent A* for moving goals and mixed profiles. Consider hierarchical search for large maps or incremental replanning only if profiling warrants it.

## N11–N12 — Developer tools and release

### N11 — Pawn API and diagnostics

See the [detailed N11 plan](phases/n11-pawn-api-diagnostics.md) for compatibility, result ownership, diagnostic views and [server learning controls](phases/n11-pawn-api-diagnostics.md#player-learning-contract).

Plan a standalone navigation laboratory linked to the core. Capture replay inputs, cost breakdowns, cache decisions, and heatmaps. Verify physics-sensitive results on a live server.

Audit [navmesh.inc](../../scripting/include/navmesh.inc) against native registrations, including defaults, coordinate conventions, error results, handle lifetime, and async forwards. Group proposed additions around extended hull traces, ground and ceiling, position and movement checks, traversal, obstacles, tactical data, and validation.

Extend the [demo](../../scripting/navmesh_test.sma) with optional admin diagnostics. Show areas, portals, connections, jumps, ladders, hiding spots, obstacles, islands, route endpoints, flow fields, collision hulls, normals, materials, lighting, leaves, and visibility. Include validation, statistics, and repeatable benchmarks. Use labels alongside colors so blocked, crouch, jump, ladder, drop, and partial routes remain distinguishable.

### N12 — Release criteria

See the [detailed N12 plan](phases/n12-release-verification.md) for the platform matrix, workload comparisons, [learning evaluation](phases/n12-release-verification.md#player-learning-contract), rollback and NPC handoff.

- Compare adaptive traversal costs with fixed costs on held-out scenarios. Record cold and warm load times, tail latency, traffic throughput, and route quality using the [evaluation plan](modern-techniques.md#server-performance-and-evaluation). Gate optional algorithms independently.

- Run parser, NAV round-trip, geometry, route, movement-profile, dynamic-obstacle, concurrency, reload, and Pawn compatibility tests in the relevant build configurations.
- Compare engine traces and visual route overlays on locally available maps. Record map identity, query inputs, expected results, and platform. Keep commercial assets out of repository fixtures.
- Measure load time, peak memory, route latency, queue depth, frame time, and leak behavior across repeated loads and shared-target workloads. Derive performance budgets from measurements on the intended server.
- Verify install packages, include files, sample plugins, migration notes, known limitations, and failure diagnostics on both supported platforms.

## Handoff to NPC development

Use [NPC Phase 1](../npc/phases/01-navigation.md) as the consumer acceptance plan. N1–N6 cover its navigation work and N11–N12 verify the public contract. Reuse those results when checking the NPC handoff. Keep entity creation, live movement, perception, combat, and animation in the [NPC roadmap](../npc/architecture.md#development-roadmap).

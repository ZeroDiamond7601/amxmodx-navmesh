# Phase 1 — Shared navigation and route correctness

Build on [Phase 0](00-feasibility.md)’s combined lifecycle trace. Exercise an in-process navigation consumer and a Pawn plugin against the same world generation, with independently owned tickets. [Layered architecture](../../architecture/layered-architecture.md)

[Back to the NPC architecture and roadmap](../architecture.md#development-roadmap)

**Planning only.** This document describes proposed work based on the current source. No tests described below have been run. Names for new types, functions, and files are provisional.

## Outcome

Given a zombie at the foot of a wall and a player on a disconnected rooftop, the navigation service must either return a reachable stopping point or report failure. It must never draw the last segment through the wall. A caller must know whether it reached the goal, which actions a route requires, and whether the result still belongs to the current map.

The first consumer is a standing melee walker. Give navigation its hull and movement limits, with no dependency on species, weapons, or faction. A human and an armed zombie with the same movement capabilities should get the same route for the same query.

**Scope boundary.** Phase 1 validates routes against the NAV graph and static BSP. Phase 2 owns entity creation and lifecycle. Phase 3 owns physical movement, live door and actor checks, jump execution, ladder climbing, and stuck recovery. Horde optimization belongs to Phase 6.

## Current execution paths

| Entry | What the code does today |
| --- | --- |
| [Pawn map setup](../../../scripting/navmesh_test.sma) | The demo loads BSP and NAV in `plugin_init` and polls `nav_process_async` in `server_frame`. [Module configuration](../../../src/moduleconfig.h) defines AMXX lifecycle hooks. Do not assume the conditional Metamod hooks in [amxx_api.cpp](../../../src/amxx/amxx_api.cpp) run in this build. |
| [Synchronous request](../../../src/amxx/amxx_nav_natives.cpp) | `nav_build_path` calls `NavPathFinder::BuildPath`, then stores a successful path in the global handle table. |
| [Asynchronous request](../../../src/nav/async_pathfinder.cpp) | One worker runs the same search, publishes a handle into that table and queues a completion. The main thread drains completions and fires the Pawn forward. |
| [Search and reconstruction](../../../src/nav/nav_path.cpp) | Resolve each endpoint within 1,000 units, search four directional adjacency lists, backtrack parents, compute portals, append the requested goal and optionally smooth. The same-area fast path skips most of these steps. |
| [Route storage](../../../src/nav/nav_types.h) | Segments contain raw area and ladder pointers. Replacing either backing collection can invalidate them. The Pawn area accessor returns an array index, distinct from the NAV file's area ID. |

## Proposed result contract

Decide this before changing search behavior. Keep the existing Pawn signatures, flag values, traversal enum numbers, and callback argument order in [navmesh.inc](../../../scripting/include/navmesh.inc).

| Outcome | Required invariant | Existing Pawn calls | New native consumer |
| --- | --- | --- | --- |
| Complete | Valid route to the accepted goal within documented tolerance | Success and a valid handle | Return route and resolved endpoint |
| Partial | Reachable endpoint makes meaningful progress but falls short of the goal | Failure and no handle | Return only when explicitly requested |
| Failed | No usable route, invalid input, missing data, or unsupported movement | Failure and no handle | Return a reason and no segments |
| Cancelled | Request or map generation expired | Suppress obsolete forwards across reloads | Invalidate the ticket, never publish stale segments |

**Compatibility decision for review.** Existing calls can currently report success for disconnected goals. The recommended correction makes those calls fail. Document this behavior change in release notes. Keep partial results opt-in through the new service. Add Pawn access to partial routes only if a plugin needs it. For a valid output reference, clear the synchronous path ID on every failure. An accepted async request that fails on the same map receives one failure callback with zero path ID and length.

Use ground-contact coordinates internally. Explicitly convert standing or crouching hull origins to feet at the caller boundary. Preserve the existing Pawn convention for player origins and crosshair targets through a compatibility adapter. Keep both requested and resolved coordinates for diagnostics. Separate horizontal snap distance, vertical tolerance, arrival tolerance, and minimum progress. Select values from fixtures and map trials, then record them alongside the profile. A large nearest-area search radius is never proof of arrival.

## Work sequence

### 1.1 Establish the baseline and verify combined startup

**Relevant files:** [CMakeLists.txt](../../../CMakeLists.txt), [Makefile](../../../Makefile), [CI workflow](../../../.github/workflows/build.yml), [AMXX SDK](../../../sdk/amxmodx/public/sdk/amxxmodule.h).

- Plan a CTest executable linked to the existing `nav_core` static target. Run core tests with `BUILD_AMXX_MODULE=OFF` and retain the existing 32-bit module and Pawn builds. Keep new module sources synchronized across CMake and Makefile.
- Construct small, deterministic graphs with `NavGrid::Initialize`, `NavArea::ConnectTo`, and `NavGrid::AddArea`. Include directed links, separate islands, stacked floors, slopes, and two routes with different costs. Use synthetic collision fixtures for automated tests. Keep commercial map files outside the repository.
- Capture the demo's current successful sync and async calls, segment indexing, length, interpolation, destruction, and invalid-handle behavior. Reproduce disconnected-goal and unsafe smoothing failures before changing them.
- Repeat the [Phase 0 startup probe](00-feasibility.md) with the internal navigation service and a Pawn consumer. Verify readiness before and after activation, availability of forwards, validity of forward ID zero and teardown with work queued.

**Exit check** — On both platforms one module instance serves internal and Pawn requests. A missing hook produces a diagnostic. Teardown retires both consumer paths before releasing map state.

### 1.2 Resolve endpoints and classify results

**Relevant files:** [nav_grid.cpp](../../../src/nav/nav_grid.cpp), [nav_file.h](../../../src/nav/nav_file.h), [nav_area.cpp](../../../src/nav/nav_area.cpp), [nav_path.h](../../../src/nav/nav_path.h), [nav_path.cpp](../../../src/nav/nav_path.cpp).

1. Clear prior output at the start of every query, including failures before `BuildPathBetweenAreas`. Reject non-finite inputs, missing geometry for strict queries, and invalid movement limits.
2. Check containment first, then evaluate nearby projections with `GetClosestPoint` and `GetZ`. Verify actual distance, floor, and clearance. The grid's direct hit uses a 50-unit vertical window before checking the requested radius. The Pawn area-at-point lookup applies its custom height limit after a default 40-unit lookup. Test both boundaries.
3. Run same-area and zero-length requests through the same endpoint and clearance rules. A nearby projection across a wall or onto another floor must not count as arrival.
4. Rank reachable fallback points by remaining distance to the goal, then route cost and stable area ID. Validate the last leg. Reject a fallback that makes no useful progress. Keep the requested goal out of partial segment lists.
5. Require the parent chain to reach the start. Reject cycles, missing parents, and truncated chains. Compute length and interpolation from the returned segments only.

**Exit check:** Complete, partial, and failed cases remain distinct with smoothing on or off. Reusing an output object after failure leaves no old route.

### 1.3 Isolate A* state and validate graph transitions

**Relevant files:** [nav_area.h](../../../src/nav/nav_area.h), [nav_path.cpp](../../../src/nav/nav_path.cpp), [nav_types.h](../../../src/nav/nav_types.h), [nav_file.cpp](../../../src/nav/nav_file.cpp).

- Move cost, parent, incoming action, and open/closed state into per-query records. The existing priority queue compares pointers whose costs change after insertion. Use immutable cost snapshots, skip obsolete entries, and tie-break deterministically. Compare route costs with a Dijkstra reference on small graphs. Remove the global search lock only after concurrent read tests pass. Keep the single async worker for now.
- Inspect portal overlap before accepting a walk edge. `ComputePortal` currently swaps disjoint bounds, which can manufacture a positive width. Evaluate floor heights on both sides of the crossing. Center-height differences alone can reject a walkable slope or miss a ledge.
- Define a movement profile with standing and optional crouching hulls, maximum step, jump and drop limits, and allowed actions. Start with walking and stepping. Treat unavailable actions as hard exclusions. Preserve `NAV_PATH_AVOID_JUMP` and `NAV_PATH_AVOID_CROUCH` as soft costs for capable profiles.
- Preserve direction separately from action and posture. Record takeoff, landing, crouch, and precise movement boundaries so smoothing cannot erase them. Respect `NAV_ATTR_NO_JUMP`. Reject unverified transitions rather than assuming an NPC can execute them.
- `BuildLadders` currently assigns nearest top and bottom areas within 200 units. Search only receives a grid. Provide a read-only adjacency view with validated directed ladder links, entry and exit positions, and map-local IDs. Exclude missing, same-area, obstructed, or ambiguous links. Keep ladder use disabled for walkers until physical climbing passes Phase 3.

**Exit check:** A walker takes a legal detour or fails. A synthetic ladder-enabled profile can use a verified link in the permitted direction. Concurrent searches with different profiles cannot affect one another.

### 1.4 Validate static clearance and smoothing

**Relevant files:** [bsp_file.cpp](../../../src/bsp/bsp_file.cpp), [bsp_types.h](../../../src/bsp/bsp_types.h), [nav_path.cpp](../../../src/nav/nav_path.cpp).

- First characterize `TraceModel` and `TraceClipnodeRecursive`. The latter returns false for both empty space and some invalid-node cases. The trace initializes `startsolid` and `allsolid` to false. Verify solid starts, full containment, and invalid geometry before relying on these fields. Distinguish unknown clearance from a clear sweep.
- Replace the current point ray at +18 units and 0.99 fraction threshold with a posture-specific hull sweep at the correct hull origin. Use the same checks for raw walk legs, final approaches, same-area routes, and smoothing candidates. Never fall back to a smaller hull to prove standing clearance.
- Check floor support along each shortcut, including portal crossings, slope changes, step limits, and gaps. Preserve the original validated legs if a shortcut fails. Reject or reroute an invalid original leg. Bound the number of shortcut probes per query.
- With no matching BSP, allow legacy NAV-only graph queries without smoothing. Report unavailable geometry for strict NPC queries. Static clearance cannot predict a closed door or a moving teammate.

**Exit check:** An open corridor simplifies, while a vent, pit, tight corner, late obstruction, or required action cannot be skipped. Compare fixture results against live engine hull traces on a local test map.

### 1.5 Make map changes and async delivery safe

**Relevant files:** [async_pathfinder.cpp](../../../src/nav/async_pathfinder.cpp), [amxx_api.cpp](../../../src/amxx/amxx_api.cpp), [NAV natives](../../../src/amxx/amxx_nav_natives.cpp), [BSP natives](../../../src/amxx/amxx_bsp_natives.cpp).

1. Centralize generation changes across BSP and NAV replacement, failed reloads, ladder rebuilds, map changes, plugin unload, and shutdown. Stop admission, increment the generation, drain work, invalidate dependent handles, then replace backing data. Verify BSP and NAV map identity before enabling strict queries.
2. Stamp requests at enqueue time and carry the stamp through completion. Today the worker reads the generation when popping a job and checks it before taking the result lock. A reload can occur between that check and insertion.
3. Queue owned result data and publish handles on the main thread only after validating generation and consumer ownership. Recheck before every callback, including when an earlier callback reloads the map. Never call Pawn under a service lock.
4. Separate NPC tickets from Pawn handles and forwards. Define `nav_path_clear_all` as affecting published legacy Pawn paths only. Release cancelled, abandoned, and undelivered results. Bound pending work and return a retryable busy response when full.
5. Verify automatic Metamod frame delivery without the demo. Poll twice from Pawn in the same frame. Confirm one shared delivery budget, one simulation step and one terminal delivery per eligible request.

**Exit check:** Force reloads while queued, calculating, publishing, and dispatching. No stale callback, invalid pointer, leaked handle, duplicate completion, or deadlock survives repeated cycles.

### 1.6 Publish the shared interface and compatibility checks

- Compose the navigation service inside `navmesh_amxx`. Expose internal readiness, generation, profile-aware point validation, synchronous queries, submission, cancellation, result access and release.
- Use scoped snapshot reads or owned results in C++. Transfer waypoints, actions, area IDs and generation through checked Pawn outputs. Return required capacity for short buffers. Keep raw area pointers private.
- Exercise the same query through the core, the internal service’s sync and async paths, and the existing Pawn demo. Compare outcomes, endpoints, action order, and lengths within a documented tolerance. The demo's fixed task tracking array only covers IDs below 256, so test longer runs independently of that assumption.
- Document ownership, coordinate conventions, errors, cancellation, reload behavior, and the intentional correction for unreachable goals. Verify the existing Pawn plugin still compiles unchanged.

**Exit check:** The test consumer and Pawn demo can query one loaded map concurrently. Releasing one consumer's routes leaves the other's valid. No NPC implementation is needed to prove this.

## Consumer readiness

Verify point validation independently of routing for supported ground, a low ceiling, stacked floors and an unverified map pair. Expose map, graph and profile revisions alongside readiness. Test service suspension with one outstanding actor request, one legacy Pawn path and one scoped plugin path. Check [ownership](../../architecture/system-ownership.md) and [implementation dependencies](../../implementation-sequence.md).

## Consumer capability gates

Expose independent findings for map availability, trusted pair, validated geometry, live restrictions, profile, controller action and tactical enrichment. Explain the first missing prerequisite and the supported subset to each caller. A stationary placement requires [live approval](../../navigation/certification.md). Walking additionally requires a certified walk action. An unchecked ladder stays absent from strict routes.

Disable encounter data, a weapon and all advanced actions independently. Verify that the basic walker keeps its route while a missing live restriction check prevents unsafe execution.

## Phase 1 completion checklist

- [ ] Degraded operation preserves approved walking and rejects unsupported actions with specific reasons.
- [ ] Core fixtures cover disconnected islands, no progress, same-area obstruction, stacked floors, asymmetric links, improved queue costs, and stale output.
- [ ] Hull and support tests cover a standing walker, crouch-only passage, stairs, gaps, solid starts, and missing BSP.
- [ ] Profile and traversal tests preserve mandatory actions and exclude unsupported links.
- [ ] Reload tests cover BSP-only replacement, NAV-only replacement, failure, callback reentry, unload, and task IDs beyond 255.
- [ ] Windows x86 and Linux i386 module builds, combined runtime startup, and the existing Pawn demo pass.
- [ ] Record the tested map pair, endpoint coordinates, profile, flags, status, path length, and segment overlay for each live case. Record timings and queue depth as a baseline for Phase 6.

Start with the disconnected-rooftop fixture and the Phase 0 frame trace. Compare the same request through the internal service and the existing Pawn bindings.

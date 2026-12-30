# Navigation improvements from ReGameDLL ZBots and L4D2

Apply reference algorithms inside the owning C++ service. Use the shared adapter for live comparisons and the AMXX layer for diagnostics. Validate each technique against the current server build. [Layered architecture](../architecture/layered-architecture.md)

Map reference behavior to the [engine compatibility matrix](../architecture/engine-integration.md#host-matrix). Verify movement with [command replay](../npc/movement-simulation.md) and use the [shared regression suite](../testing/testing-replay.md) to separate geometry, controller and host-specific differences.

[NAV and BSP roadmap](roadmap.md) · [N1 loading plan](phases/n01-loading-validation.md)

**Design review only.** These proposals extend N1–N12. The source references describe observed code. The adaptations and tests are recommendations for this repository. No implementation or gameplay results are claimed.

## Applying reference behavior

Translate each reference idea into an independently measurable fixture. Compare the same hull, floor, cost units and dynamic restrictions under [shared conventions](geometry-conventions.md). Use [isolated action trials](certification.md#isolated-action-trial) for new traversal. Record observed differences by build. Reference behavior alone cannot certify a host hook, a player-equivalent movement claim or an inferred link.

## Where to start

For the first zombie, test a route through an offset doorway, around a corner, and down a one-way ledge. For a horde, repeat with a moving target and a barricade. Those two scenarios expose problems that a successful A* return value and a line drawn between waypoints can hide.

| Order | Work | Why it matters |
| --- | --- | --- |
| 1 | N1–N3. Validate references, index incoming edges, and measure usable crossings. | A wrong floor or reversed drop makes every later decision unreliable. |
| 2 | N4–N5. Return action boundaries, travel distance, turn direction, and safe progress queries. | A follower needs to know when to slow down, commit to a drop, or stop advancing. |
| 3 | N6–N7. Control request bursts and invalidate affected routes. | One blocked doorway should not trigger a fresh search from every zombie in the same frame. |
| 4 | N8–N9. Diagnose broken links and preserve meaningful map boundaries. | Map authors need the exact failing crossing and the reason it failed. |
| 5 | N10–N12. Share travel fields and expose visibility, danger, and reinforcement queries. | The same graph can support horde pursuit, human positioning, and wave placement. |

## Reference guide

These are source-relative paths so the document remains usable on another workstation. Line numbers refer to the inspected copies. Use the symbol names if another revision moves them.

| Key | Local source root | Relevant files |
| --- | --- | --- |
| Z | `ReGameDLL_CS/regamedll/`, checkout `1540e26dfbfdd2607afed52c4227c3c7a3a5e6ae` | `game_shared/bot/nav_file.cpp`, `nav_area.cpp`, `nav_path.cpp` in that directory, plus `dlls/bot/cs_bot.h` and `dlls/bot/cs_bot_pathfind.cpp` |
| L | `left-4-dead-2-main/game/server/`, downloaded source tree without Git revision metadata | `nav_file.cpp`, `nav_area.cpp`, `terror/terrornav.cpp`, `terror/terrornavfile.cpp`, and `terror/terrornavchecker.cpp` |
| P | Same L4D2 tree under `game/server/nextbot/path/` | `nextbotpath.cpp`, `nextbotpathfollow.cpp`, `nextbotchasepath.h`, and `nextbotchasepath.cpp` |

Keep the existing GoldSrc v4/v5 format. Re-evaluate dimensions, timing, physics, collision masks, and budgets in CS 1.6. Source engine movement behavior and map formats cannot be assumed to match GoldSrc.

## File compatibility

### 1. Separate map diagnostics from permission to use a route · N1

**Reference.** Z `nav_file.cpp` lines 707–775 and 816–840. `SanityCheckNavigationMap` rejects zero or mismatched BSP sizes. The ordinary loader warns on mismatch and continues. L `terror/terrornavfile.cpp` lines 146–235 handles game-specific, versioned data in addition to base area records.

**Proposal.** Report file readability, graph validity, and suitability for combined BSP queries independently. Apply the stricter [N1 pairing policy](phases/n01-loading-validation.md#pairing-policy). If extra authored tags are needed, store them in an optional, versioned companion file keyed by map identity and stable area IDs. Validate that the mesh revision still matches before applying tags. Keep changing state such as crowds and danger in memory.

**Test.** Try a valid mesh with unknown BSP size, a known mismatch, and a valid pair with tags from a previous mesh revision. The last case should load the base mesh, ignore the stale tags, and explain why.

## Directed links and portals

### 2. Build incoming adjacency without creating reverse travel · N3, N10

**Reference.** L `nav_file.cpp` lines 1871–1942 collects incoming one-way connections after load. L `nav_area.cpp` maintains incoming connections during edits. Our [NavArea](../../src/nav/nav_area.h) exposes outgoing directional lists.

**Proposal.** Derive a complete predecessor index from validated outgoing edges. Reference each original edge once, including its forward action and cost. Update the index after connect, disconnect, merge, and deletion. Reverse searches must evaluate the cost of the original forward movement. Use the same index to explain which areas can reach a target.

**Test.** For a ledge A → B and a corridor B ↔ C, a walker allowed to drop can reach C from A. A reverse search targeting A must leave B and C unreachable. Removing the drop must immediately change the field targeting C.

### 3. Aim through the usable part of a doorway · N2–N4

**Reference.** Z `nav_area.cpp` line 2206, `ComputeClosestPointInPortal`, and Z `nav_path.cpp` line 25 choose a crossing relative to the previous point with margins at exposed edges. Our [path builder](../../src/nav/nav_path.cpp) uses the portal midpoint and discards its half-width.

**Proposal.** Retain portal endpoints and floor heights on both sides. Reject disjoint or corner-only walk links. Determine usable intervals with the requested hull and BSP sweeps. Account for clearance already baked into the mesh to avoid shrinking a doorway twice. Project the approach onto a verified interval and compare it with a midpoint or funnel candidate. Preserve precise crossings.

**Test.** Approach an offset doorway from both sides. A walker already aligned with a clear opening should avoid an unnecessary turn toward the center. A larger hull must detour when every crossing is blocked. Check a doorway precisely one hull wide.

## Route details and traversal

### 4. Represent drops and ladder exits explicitly · N4–N5

**Reference.** Z `nav_path.cpp` lines 35 onward inserts a separate point for a downward transition. Z `nav_area.cpp` lines 1646–1680 probes multiple upper ladder exits. Our [ladder builder](../../src/nav/nav_file.cpp) currently resolves a nearest bottom and top-forward area.

**Proposal.** Store approach, departure, landing or dismount, and required posture for special transitions. Classify drops from actual geometry. A missing reverse link alone does not prove a drop. Probe forward, side, and rear ladder exits using reachable floors, hull clearance, and a safe dismount. Validate ascent and descent separately. Restrict automatic smoothing across action boundaries.

**Test.** Block the forward ladder exit and leave the left exit open. Only a ladder-capable profile may use the verified side exit. Put a low ceiling above a drop landing and check the required posture. A same-height one-way link must remain a walk.

### 5. Give callers a stable route cursor · N4, N11

**Reference.** P `nextbotpath.cpp` lines 643 and 849, `PostProcess` and `MoveCursorToClosestPosition`. P `nextbotpathfollow.cpp` line 444, `CheckProgress`, limits shortcut attempts and checks turns and gaps. [NavPath](../../src/nav/nav_path.cpp) currently sums lengths and scans segments for distance queries.

**Proposal.** Finalize each route with segment length, cumulative distance, forward vector, signed turn, and next mandatory action. Keep a separate cursor per follower. Project the feet onto a bounded neighborhood of the current segment using height and area continuity. Allow explicit recovery after displacement. Expose remaining distance and a look-ahead point capped by corners, gaps, stance changes, and uncompleted actions. The follower chooses speed.

**Test.** On a switchback under a bridge, the closest point in XY lies on the later upper segment. The cursor must stay on the current floor. Test repeated points, a zero-length route, a shove backward, and a sharp turn before a drop.

### 6. Separate hard exclusions from route preferences · N4–N5, N10

**Reference.** Z `cs_bot.h` line 1574, `PathCost`, considers route intent, drop damage, ladder length, stance, and danger. Its zombie setting bypasses some penalties. The current [A* implementation](../../src/nav/nav_path.cpp) applies fixed multipliers and uses hiding-spot presence as a safety proxy.

**Proposal.** Apply capability, clearance, and survivability constraints before scoring. For legal edges, report travel time, action delay, exposure, crowd delay, and caller-supplied risk separately. Use consistent units and a compatible lower-bound heuristic. A reckless profile may ignore danger while retaining physical limits. Supply risk budgets as inputs so navigation has no dependency on health or weapon code.

**Test.** Compare a short exposed drop with a long ramp. Change only the risk preference, then prohibit the drop. Inspect the cost breakdown and verify optimality against Dijkstra under each policy.

## Runtime changes and crowds

### 7. Refresh pursuit routes only when useful · N6 and NPC Phase 3

**Reference.** Z `cs_bot_pathfind.cpp` line 1608 staggers path requests. P `nextbotchasepath.h` lines 150–259 distinguishes target changes, ladder commitment, valid-route refresh, and failed retries. P `nextbotchasepath.cpp` line 22 clips predicted destinations against traversability.

**Proposal.** Let the consumer decide when a target has moved materially and cap prediction by reachable space. Keep only the newest pending destination per follower. Spread refreshes over frames, back off repeated failures, and retry early after relevant topology changes. Preserve a safe route while its replacement is pending. During a committed ladder or jump, defer ordinary retargeting while still honoring safety invalidation.

**Test.** A player strafes behind a wall and then changes floors. Predicted points must stay reachable. Record submitted, replaced, cancelled, and completed requests. A late reply for the previous target cannot replace the current route.

### 8. Close blocked edges immediately and batch field rebuilds · N6–N7

**Reference.** L `terror/terrornav.cpp` lines 3996–4184 tracks breakables and schedules flow updates when blocking changes. Z `cs_bot_pathfind.cpp` lines 1096–1160 and 1499–1510 distinguishes a teammate in the way from a need to reroute.

**Proposal.** Index which crossings depend on each blocker. A closed door invalidates those crossings immediately. Coalesce repeated expensive field updates and publish the revised costs together. Recheck the next edge against current obstacles before using a cached field. Treat a moving actor as a short-lived local wait. Escalate persistent queues to a bounded congestion cost, with decay and a minimum benefit before switching routes.

**Test.** Toggle one door repeatedly while another corridor stays usable. No route may step through the closed edge using stale data. Count rebuilds and route switches. A teammate pausing briefly should not disconnect the graph.

### 9. Measure passage capacity and reserve approach positions · N7, N10

**Reference.** L `terror/terrornav.cpp` line 2244, `IsBottleneck`, considers narrow geometry and opposing connections. P `nextbotpathfollow.cpp` lines 778 and 859 separates detecting a blocker from avoiding one. Reservations are a proposed extension.

**Proposal.** Estimate how many hulls can pass abreast from measured clear intervals and approach space. Expose passage width and recent traffic to the caller. The NPC manager owns short-lived queue slots and distinct reachable approach positions around the target. Release them on cancellation, displacement, death, or lost access.

**Test.** Send a group through a single-file opening toward one player. Measure time to pass, blocked time, and oscillations. Removing the lead zombie must free its reservation. A wider parallel entrance should absorb overflow when the detour is worthwhile.

## Mesh quality and diagnostics

### 10. Preserve gameplay boundaries during generation · N8

**Reference.** L `terror/terrornav.cpp` line 182, `IsAbleToMergeWith`, compares saved spawn attributes and player clipping before merging.

**Proposal.** Extend [generation and merging](../../src/nav/nav_generator.cpp) with a compatibility check for posture, movement permissions, precise edges, authored tags, and dynamic door boundaries. Preserve a split when one side can change independently. Rebuild adjacency and remap dependent metadata after accepted merges.

**Test.** Adjacent flat rectangles straddle a door or a no-spawn boundary. They must remain separately addressable. Equivalent open patches should still merge.

### 11. Make validation reports actionable · N8, N11

**Reference.** L `terror/terrornavchecker.cpp` lines 1151–1175 groups checks by trouble type, including corner contacts, stair climbs, long links, and disconnected ladders.

**Proposal.** Report a stable issue code, area IDs, direction, profile, world position, observed measurement, and allowed limit. Include isolated and unreachable areas, duplicate connections, corner-only links, stair-to-climb transitions, blocked dismounts, and unusually short one-way drops. Allow an operator to select and draw the affected geometry. Differentiate structural errors from intentional design choices.

**Test.** Seed one fixture per issue. Verify that each report identifies the intended edge and that an intentionally directed link needs no automatic repair. Compare reports before and after a save and reload.

## Horde navigation and tactical queries

### 12. Separate objective progress from pursuit fields · N10

**Reference.** L `terror/terrornav.cpp` lines 2945–3359 computes directed flow relative to scenario endpoints. A shared field targeting a moving player is a separate proposal in our roadmap.

**Proposal.** On linear maps, optionally calculate progress between authored starts and objectives for ahead/behind queries. On arena maps, allow multiple source regions or omit that metric. For pursuit, run a reverse search from one or more valid approach areas using each original edge's forward cost. Key reusable results by map, connectivity revision, destination set, profile, and cost policy. Keep the precise final approach local to each agent.

**Test.** A survivor doubles back through a loop. Objective progress retains its map-defined meaning while pursuit directions change. Compare reachable sets and costs against individual searches on one-way drops and asymmetric ladders.

### 13. Select plausible reinforcement areas · N9–N10

**Reference.** L `terror/terrornav.cpp` lines 483, 1902, 1965, 4363, and 5397 onward combine population eligibility, team visibility, cleared areas, active regions, and a boundary spread based on travel time.

**Proposal.** Expose reachable-area bands, multi-source arrival times, and potential visibility. A wave plugin supplies allowed entry regions, excluded zones, recent clear times, and the players to consider. Reject areas a walker cannot leave toward the target. Delay reuse of a cleared area until an infected could plausibly travel there from an allowed entry. Finish with current player sight traces and live hull occupancy checks. Return no candidate when all fail.

**Test.** Two rooms share a wall but connect through a long corridor. Clearing one should suppress immediate repopulation despite short straight-line distance. Close the only connecting door and verify that the room stays ineligible. A second player's line of sight must veto a spawn hidden from the first.

### 14. Retain directional encounters and decaying danger · N9–N10

**Reference.** Z `nav_area.cpp` lines 2876–3002 samples when cover becomes visible along a crossing. Lines 3010–3082 track danger over time. [NavArea](../../src/nav/nav_area.h) already stores approaches and encounters, while the [Pawn bindings](../../src/amxx/amxx_nav_natives.cpp) expose hiding spots.

**Proposal.** Return encounter records keyed by entry and exit, including spot ID and normalized distance. Distinguish missing analysis from an analyzed crossing with no encounters. Maintain transient danger per caller-defined group, with bounded propagation over permitted links and time decay. Capture immutable cost snapshots for workers. Human NPCs may use the result to watch a corner, while zombies may prefer a less defended flank.

**Test.** Traverse a blind corner in both directions. The reveal order should reflect the approach. A temporary danger report should affect the requesting group, fade, and leave the saved mesh unchanged.

## Verification and ownership

Keep static geometry, directed travel, costs, and immutable query results in NavMesh Core. Keep target tracking, queue ownership, steering, and animation in NPC Core. Let the game mode decide who may spawn, how often, and what constitutes danger.

For N12 compare identical recorded scenarios at 1, 8, 16, 32, and 64 agents. Record path cost, successful arrivals, time blocked, request count, stale results rejected, field rebuilds, frame-time percentiles, and memory. Establish a single-agent correctness baseline before evaluating any shared optimization. These are test populations, not promised server capacities.

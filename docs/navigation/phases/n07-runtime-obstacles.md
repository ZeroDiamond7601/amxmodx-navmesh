# N7 — Dynamic obstacles and runtime navigation

Metamod supplies entity observations. N7 maintains one obstacle overlay and one passage reservation registry. NPC controllers acquire and release leases through it. Test contention between a Pawn consumer and an NPC, including owner loss. [Layered architecture](../../architecture/layered-architecture.md)

[NAV and BSP roadmap](../roadmap.md#goal-and-sequence) · [N5 movement contract](n05-movement-traversal.md#proposed-movement-contract) · [N6 request contract](n06-async-lifecycle.md#proposed-request-contract) · [Player learning](../../learning/player-navigation-learning.md#work-sequence)

**Planning only.** Source observations describe the current checkout. The runtime layer, tests, and measurements below are proposals. N1–N6 describe prerequisites for full integration. No live obstacle tracking or player collection is required to review this plan.

## Outcome

A player builds a barricade across half a doorway. A walker can still use the remaining gap, while a tank needs a detour. A second barricade closes the gap. A zombie capable of breaking it can compare the time to attack with the time to walk around. Removing one object restores only the space it occupied. Neither obstacle changes the saved NAV file or teaches the server that the doorway is permanently slow.

N7 owns current passage conditions, action availability, reservations, and route invalidation. N2 supplies static collision. N3 supplies directed crossings and spatial queries. N4 supplies route search and repair. N5 defines actions and profile constraints. N6 supplies snapshot lifetime and delivery. The game mode owns access rules, damage, and changes to entities. NPC Core executes interactions and local steering. N10 will use the resulting costs for shared fields.

## Current behavior to reproduce

| Source | Observation and consequence |
| --- | --- |
| [BSP entity queries](../../../src/bsp/bsp_file.h#L51) and [Pawn bindings](../../../src/amxx/amxx_bsp_natives.cpp#L1327) | Classname, target, targetname, and brush model queries describe file records. A BSP entity index cannot identify a live entity after spawning, destruction, or slot reuse. |
| [World and model traces](../../../src/bsp/bsp_file.cpp#L1023) | World traces use model zero. A selected model trace receives a model index and coordinates without a live entity pose. Neither query follows a player-built barricade. |
| [Seeded flood fill](../../../src/nav/nav_generator.cpp#L744) | A local helper combines world and selected brush traces while skipping trigger classes. Its generation-time filter cannot express a moving support, a locked door, or a non-solid hazard. |
| [Ladder binding](../../../src/nav/nav_file.cpp#L407) | Ladder endpoints come from BSP model bounds and nearby areas. A later obstruction at a mount or dismount has no live update path. |
| [Path expansion](../../../src/nav/nav_path.cpp#L145) and [smoothing](../../../src/nav/nav_path.cpp#L242) | Search reads static adjacency and area penalties. Smoothing checks the world only. No live restriction is tested along the final leg, inside one area, or across skipped portals. |
| [Async manager](../../../src/nav/async_pathfinder.cpp#L91) | Workers read shared map data. Results have no obstacle revision or affected-crossing list. A door can change during a search without a map reload. |
| [Module configuration](../../../src/moduleconfig.h#L31) and [conditional callbacks](../../../src/amxx/amxx_api.cpp#L77) | The configured AMXX lifecycle does not establish a live obstacle registry. Verify the actual frame and entity hooks before promising automatic tracking. |

## Proposed runtime contract

Keep one immutable base graph. Publish a separate runtime overlay containing temporary restrictions, remaining portal intervals, support availability, interaction alternatives, and wait estimates. Preserve legacy static BSP queries. Explicitly label static, runtime-aware, and unavailable results. Never silently answer a strict live query with stale static data.

| Record | Required information |
| --- | --- |
| Obstacle | Generation-safe handle, source and owner, world generation, optional edict index and serial, shape, pose, previous bounds, effect, permissions, and expiry policy |
| Affected geometry | Area or directed crossing ID, usable interval, affected height range, approach or landing region, and independent contributing obstacle IDs |
| Hard revision | Changes to physical feasibility, support, permissions, or required actions. Reject invalidated route sections before use. |
| Soft revision | Queue time, congestion, and estimated action duration. Freeze per N4 search and refresh on a budget. |
| Interaction | Target identity, preconditions, entry and exit, capacity, expected duration, safe wait location, completion check, and failure outcome |
| Route dependency | World and graph revision, profile, access context, traversed cells and edges, required actions, and obstacle snapshot revision |

### Passage decisions

| Decision | Appropriate use |
| --- | --- |
| Clear | A supported crossing remains for the requested hull and direction. |
| Restricted | Only part of the opening or a permitted posture remains available. Return the verified interval. |
| Conditional | The caller can open, break, activate, ride, or wait. Return the required action and a safe approach. |
| Blocked | No legal crossing or interaction remains. Search another edge or return the N4 failure or partial result. |
| Unknown | Binding, pose, support, or observation freshness is insufficient. Recheck or defer strict use. |

A player standing in a doorway ordinarily creates a local wait. A solid barricade changes available space. A non-solid trigger can affect travel even when a hull sweep is clear. Keep these cases distinct.

## Player learning contract

Use [N3 match states](n03-nav-geometry-connectivity.md#player-learning-contract), [N4 cost rules](n04-pathfinding-smoothing.md#player-learning-cost-contract), [N5 demonstration checks](n05-movement-traversal.md#player-learning-contract), and [N6 sample-loss handling](n06-async-lifecycle.md#player-learning-contract).

1. Associate each observed crossing with its directed identity, physics and movement class, relevant obstacle state at departure and arrival, and any intervening local changes. Use simulation time and ordered events. A change elsewhere on the map should not discard a clean sample.
2. Separate free travel, queue waiting, activation, destruction, and platform riding when observable. If those intervals cannot be separated, retain a conditional diagnostic and exclude the sample from free-travel estimates. Never add a learned total wait to a route already charging that wait.
3. A player traversing an open door demonstrates the open state only. A barricade boost, breakable floor, teleport, or moving-platform ride cannot certify an ordinary walk or jump. A retreat from a locked door is not proof that the base connection is broken.
4. Treat a missing update, dropped sample, reused entity slot, ambiguous interaction, or stale binding as incomplete evidence. If the state history has expired before matching, report unknown context. Never infer success from two endpoints alone.
5. Persist only supported aggregate categories tied to compatible map, topology, action, and rules revisions. Keep current obstacles, reservations, live IDs, and round-specific congestion out of permanent geometry, the static cache, and shared exports. Keep NPC outcomes separate from human demonstrations.
6. Off and observe use the same runtime obstacles. Shadow compares costs privately. Apply can adjust bounded estimates for a compatible action. Every mode obeys current physical restrictions and permissions. Resetting learning must not open a blocked edge.

**Example fixture.** A crossing takes 2 seconds of walking and 6 seconds waiting for a door. With reliable timestamps the free-travel sample is 2 seconds and the door wait is 6 seconds. Without reliable timestamps the 8-second observation cannot become a free-travel sample. An open door must not inherit the wait after the queue clears.

## Work sequence

### N7.1 — Build a controlled runtime baseline

**Relevant files:** [engine callbacks](../../../sdk/amxmodx/public/sdk/amxxmodule.h#L449), [edict identity](../../../sdk/hlsdk/engine/edict.h#L21), [live entity fields](../../../sdk/hlsdk/engine/progdefs.h#L67).

- Extend the proposed core fixtures with a fake simulation clock and ordered obstacle events. Use two routes to one target, a wide doorway, a same-area wall, a stacked bridge, and a ladder with two exits.
- Record baseline routes and static queries with an empty overlay. Add scripted creation, motion, rotation, solidity changes, destruction, and edict reuse. Keep these independent of a running server.
- On supported servers, verify map activation, spawn, use, blocked, removal, private-data release, and frame callbacks against direct inspection. Determine which changes require periodic reconciliation. Test with the demo plugin absent.
- Separate the engine adapter from the pure query layer. Test explicit Pawn registration for custom barricades where engine discovery lacks game-mode semantics. Document when automatic tracking is unavailable.

**Exit check:** The harness reproduces an open route in the static graph while a live barrier occupies it. Every supported build identifies its source of authoritative updates and reports missing integration.

### N7.2 — Track entities, ownership, and lifecycle

**Relevant files:** [BSP records](../../../src/bsp/bsp_entity.h), [module lifecycle](../../../src/amxx/amxx_api.cpp), [N6 lifecycle plan](n06-async-lifecycle.md#work-sequence).

1. Scan existing objects at activation and register later spawns. Use brush references, class, pose, and target relationships as matching evidence. Keep the BSP submodel number, engine model index, and edict index separate. Reject ambiguous bindings.
2. Support entity-bound shapes and explicit game-mode volumes. Associate a source, owner lifetime, and generation with each record. Deduplicate the same object reported through hooks and a plugin, while retaining independent restrictions.
3. Capture engine fields on the main thread. Use events to mark dirty objects and a bounded sweep to reconcile missed movement or state changes. Observe collision and support after an event. A use or damage notification alone cannot prove an opening.
4. On removal, verify the serial before touching an entity. Drop obsolete bindings without affecting replacements. On owner loss remove owned policy records and rediscover surviving physical obstructions. Never delete a game entity merely because registration ends.
5. On a round reset, discard reservations and temporary costs, then reconcile restored doors and breakables. On same-world NAV replacement, reproject surviving obstacles onto the new graph before live readiness. Retire all world-bound records on actual map change.

**Exit check:** Duplicate registration, late removal, plugin unload, round restart, and reused edict indices cannot leave phantom blockers or clear an unrelated object.

### N7.3 — Map dynamic geometry to affected routes

**Relevant files:** [spatial grid](../../../src/nav/nav_grid.cpp#L57), [portal geometry](../../../src/nav/nav_area.cpp#L137), [N2 trace contract](n02-bsp-contents-collision.md#proposed-query-contract).

- Use previous, current, and swept bounds to find affected cells. Include the swept arc of a rotating door. Filter candidates by vertical overlap and supported floor before precise tests.
- Intersect obstacles with complete swept route legs, portal intervals, approach zones, jump arcs, landings, mounts, and exits. A barrier in the middle of a large area can block a route even if every surrounding portal remains open.
- Verify residual openings against the requested hull and posture. Avoid expanding already inset boundaries twice. Preserve disjoint usable intervals. If the direct leg is blocked inside an area, test a bounded supported bypass or request a different corridor. Do not approve a straight shortcut.
- Track independent contributions per crossing. Removing one blocker requires recomputing the union of remaining restrictions. Recheck floor support when an object disappears. Breaking a floor may remove connectivity.
- Keep separate fast spatial candidate tests and authoritative live checks. When geometry is dirty and precise work cannot finish this frame, mark affected strict queries unknown until confirmed.

**Exit check:** A partial barricade admits only profiles that fit. A second barricade closes the passage. Removing the first restores only its portion. A moving door cannot affect the unrelated floor above it.

### N7.4 — Resolve doors, breakables, and game-mode rules

**Reference points:** bundled SDK [doors](../../../sdk/hlsdk/dlls/doors.cpp#L32), [breakables](../../../sdk/hlsdk/dlls/func_break.h#L23), [toggle walls](../../../sdk/hlsdk/dlls/bmodels.cpp#L86), and [target queries](../../../src/amxx/amxx_bsp_natives.cpp#L1327). Verify behavior against the active game DLL and installed plugins.

| Object | Runtime checks and proposed response |
| --- | --- |
| Sliding or rotating door | Check clearance at its actual pose, direction of swing, access, and closing motion. Wait outside the sweep or return an activation action. |
| Locked or remotely controlled door | Require a reachable, permitted control and known effect. Bound dependency searches and detect cycles. A targetname match alone cannot prove access. |
| Barricade, breakable wall, or floor | Ask the game mode whether destruction is permitted and feasible. Verify a safe approach and the expected post-destruction support. Recheck after the game reports the result. |
| Static or toggle wall | Reconcile actual solidity and shape. Visibility alone does not establish collision. |
| Ladder | Check mount and dismount availability independently. Preserve a valid alternate exit when one is obstructed. |
| Custom restriction | Apply owner-scoped access by faction, profile, or direction. An allow rule cannot override a physical obstruction. |

Compare an open detour with approach, wait, interaction, crossing, and recovery time in seconds. For example, a 7-second break-and-cross option beats a 10-second detour only when destruction is permitted and the exit is usable. If the estimated total rises to 12 seconds, prefer the detour. An incapable walker always excludes the break action. The navigation service never damages or activates an entity during search.

**Exit check:** The same barricade produces a detour, a conditional break action, or no route under different capabilities. A failed interaction cannot turn a blocked edge into a clear path.

### N7.5 — Handle timed passages, triggers, and reservations

**Reference points:** [platforms and trains](../../../sdk/hlsdk/dlls/plats.cpp#L628), [conveyors](../../../sdk/hlsdk/dlls/bmodels.cpp#L147), [push and teleport triggers](../../../sdk/hlsdk/dlls/triggers.cpp#L1786), and [safe intervals](../modern-techniques.md#dynamic-interactions).

- For lifts, trains, and platforms, verify safe waiting, arrival, boarding, capacity, ride support, and exit. Prototype Safe Interval Path Planning only for predictable schedules. Bound the horizon. A delayed or interrupted platform invalidates its predicted window.
- Treat conveyor and push effects as directed movement changes. Validate destination, landing, and control authority. Require an eligible swimming profile for water traversal. Price or forbid hurt volumes using game-mode rules. Verify teleport activation, destination, direction, and safe exit before planning through one.
- Give constrained actions a reservable resource and an expiry. Search estimates availability without claiming it. Claim near the action, recheck before committing, and release intent on exit, interruption, timeout, owner loss, or reset. Verify physical clearance separately before regranting. Never issue conflicting claims for one slot.
- Age waiting priorities and test alternating directions at single-file crossings. Evaluate bounded priority inheritance only where verified yielding positions exist. Keep physical avoidance and actual boarding with the controller.
- Treat ordinary moving players as local traffic. Escalate sustained delays to a bounded, decaying wait cost. A short queue cannot erase connectivity or rewrite a permanent edge.

**Exit check:** Two agents cannot reserve the same ladder slot. A missed lift leads to a safe wait or detour. A non-solid hazard changes a route even though a hull trace passes through it.

### N7.6 — Publish restrictions and invalidate affected searches

**Relevant files:** [current path builder](../../../src/nav/nav_path.cpp#L145), [completion queue](../../../src/nav/async_pathfinder.cpp#L147), [N6 delivery rules](n06-async-lifecycle.md#proposed-request-contract).

1. Publish immutable obstacle snapshots for workers. Keep engine queries, claims, and gameplay callbacks on the main thread. Apply observed hard closures before further strict use. Batch field rebuilds and soft-cost updates separately.
2. Index dependencies by affected cells, crossings, and resources, including smoothed legs and endpoint connectors. A newly spawned object has no previous obstacle ID on a route. Its spatial overlap must still invalidate that route.
3. At completion compare all relevant hard changes since submission. Recheck before each callback and before executing the next action. If change history has expired, revalidate the route or discard it. Unrelated changes should not cancel valid routes.
4. Apply the same restrictions to A*, same-area paths, local repairs, funnel shortcuts, partial endpoints, and future shared fields. A stale field may suggest a direction but cannot authorize a closed edge. Opening a cheaper shortcut requires checking the N4 heuristic assumptions.
5. Preserve a valid prefix up to a safe stop, then request a bounded repair or fresh solve. Do not interrupt a committed jump by moving its goal midair. The controller handles emergency recovery. Report the exact invalidation reason.
6. Benchmark D* Lite against fresh A* for stable objectives with localized changes. Compare cost, expansions, memory, latency, and repair failures. Keep the simpler baseline for moving goals unless measurements justify reuse.

**Exit check:** Close a door while a request is queued, running, awaiting delivery, and already held by a follower. No affected result authorizes entry. A second route in another corridor survives. Repeated toggles cannot produce an unbounded replanning burst.

### N7.7 — Replay player learning with changing obstacles

**Relevant documents:** [Learning modes](../../learning/player-navigation-learning.md#operating-modes) and [N6 observation workload](n06-async-lifecycle.md#player-learning-contract).

- Replay the same directed crossing while clear, queued, locked, opening, and destroyed. Include a player who turns back for an unrelated reason. Verify which observations contribute to movement time, conditional action time, temporary congestion, or diagnostics only.
- Replay a jump from a temporary crate, a ride on a platform, a push trigger, and a teleport. Remove the supporting object and confirm that observations cannot create a permanent walk or solo jump.
- Drop an obstacle event, delay matching beyond retained history, and reuse an edict slot. Confirm the matcher refuses unsupported attribution. A distant unrelated toggle should leave a clean observation usable.
- Compare off, observe, shadow, and apply with identical obstacle timelines. Import a summary from a server with different barricade rules. Keep incompatible data isolated. Test round reset and learning rollback independently.

**Exit check:** The 2-second walk and 6-second wait remain distinct. No stale wait, obstruction, or temporary support is learned as permanent geometry. A highly popular human crossing cannot bypass a current restriction.

### N7.8 — Define operator controls and verify integration

**Relevant files:** [Pawn include](../../../scripting/include/navmesh.inc), [demo](../../../scripting/navmesh_test.sma), [N6 service boundary](n06-async-lifecycle.md#work-sequence).

- Specify optional Pawn and native operations for registering, updating, inspecting, and releasing obstacles. Separate permission to alter an owned record from permission to query a route. Preserve existing static calls. Restrict runtime-aware legacy results to actions the caller can represent.
- Expose route validity, relevant revisions, remaining portal intervals, blocker reasons, estimated wait, and reservation state. Draw affected cells, swept bounds, blocked directions, and safe waiting positions with labels. Keep diagnostics free of identifiable player histories.
- Run scripted bursts of creation, motion, removal, and callbacks using the N6 budgets. Measure event-to-restriction delay, time until reopening, affected routes, false invalidations, queue age, peak memory, and p95/p99 frame time. Compare empty-overlay behavior with the static baseline.
- Repeat the controlled cases on Windows x86 and Linux i386. Record game DLL, map fingerprints, movement profile, hooks, obstacle timeline, expected route, and observed results. Verify cleanup after owner unload, failed reload, successful replacement, and world change.

**Exit check:** A server operator can explain why a route closed and how it reopened. Removing the last temporary restriction restores the verified baseline without editing or resaving NAV data.

## Acceptance matrix

| Fixture | Required observation |
| --- | --- |
| Empty overlay | Same legal paths and costs as the static baseline |
| Half-blocked doorway | Only compatible hulls can use the remaining interval |
| Two overlapping barricades | Removing one cannot reopen space occupied by the other |
| Same-area wall or obstruction on a smoothed leg | An affected direct path is rechecked even without a portal crossing |
| Rotating door under a bridge | Sweep affects the lower passage only |
| Locked door with unreachable button | No unsupported activation action |
| Breakable wall versus breakable floor | Loss of solidity may open a passage or remove support |
| Temporary ladder queue | Capacity is respected and released without deleting the link |
| Missed platform window or changed schedule | No step into unsupported space |
| Non-solid hurt, push, or teleport trigger | Travel consequences are evaluated independently of hull collision |
| Closure during async delivery | Stale passage is rejected and unrelated routes remain usable |
| Reused edict or unloaded plugin | No stale binding clears or owns the replacement object |
| Temporary crate boost or unexplained state change | No permanent shortcut or free-travel sample |
| Saturated event queue | Uncertain affected passages remain unavailable until reconciled |
| Round reset, reload, or world change | Correct claims and costs expire. Surviving physical objects are rediscovered where applicable. |

## Local repair for a split area

1. Intersect the swept bounds of a moved obstacle with affected floors. Derive blocked intervals or polygons for each supported hull. Apply clearance once and preserve other overlapping restrictions.
2. Rebuild only affected walkable regions and their directed portal connections. Start with conservative local subdivision. Compare a bounded occupancy grid or local visibility graph when complex arrangements exceed the baseline.
3. Resolve the actual start and goal regions before allowing a same-area shortcut. Publish the replacement adjacency and hard revision together. Invalidate dependent routes, fields and passage leases. Keep a safe stop while repair is pending.
4. Test a wall spanning a room, a partial wall with a usable side gap, a second floor at identical XY, two overlapping props and restoration in both removal orders. Include a closing crush hazard and displaced rider. Verify that only reachable actors take the remaining gap.

N7 owns physical leases under the [ownership contract](../../architecture/system-ownership.md). A lease expires on displacement, teleport, loss of owner or world retirement. Inspect queue age and conflicting claims during each test.

## Entry, occupancy and reopening

Follow the [passage contract](../../runtime/runtime-transactions.md#passage-ownership). After timeout with a body on the ladder, reject new entry until live clearance. Regrant with a fresh token and ignore the previous release. Test a dead rider, human blocker, stopped lift, closing door, destroyed attack target and two actors acquiring adjacent resources in opposite orders.

Track validity separately from optimality. Closing an edge fences affected execution immediately. Opening an unused shortcut dirties affected reachability, negative results and reverse fields even when no existing route references it. Use conservative region invalidation or refresh the whole affected field if the affected set is unknown. Keep a safe route during bounded improvement and compare against a fresh solve.

## N7 completion checklist

- [ ] Physical clearance survives lease expiry and opening a shortcut repairs cached failures and suboptimal fields.
- [ ] Live entity and explicit plugin sources have verified ownership, freshness, and cleanup behavior. Static queries remain available independently.
- [ ] Geometry accounts for partial blockages, overlapping contributors, vertical separation, moving supports, and route interiors.
- [ ] Permission and action checks precede cost comparisons. Unverified interactions cannot authorize a crossing.
- [ ] Hard changes take effect before strict use. Soft updates, reservations, and repairs respect N6 budgets.
- [ ] Player evidence separates walking, waiting, and interaction time. Temporary geometry and stale observations cannot enter permanent routing.
- [ ] Both platforms pass scripted lifecycle and compatibility checks. Performance reports include event latency, worst waits, and false invalidations.
- [ ] N8 receives obstacle-sensitive mesh boundaries. N10 receives directional costs and capacity. NPC Core receives explicit interaction and revalidation rules.

Start with a half-blocked doorway, a second overlapping barricade, and a door closing during callback delivery. These three cases establish the geometry, ownership, and timing guarantees before adding timed platforms or advanced replanning.

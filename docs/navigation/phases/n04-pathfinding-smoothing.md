# N4 — Pathfinding, route costs, and smoothing

Use a single search implementation for Pawn and NPC callers with separate per-request state. Compare costs and reached endpoints on the same snapshot, including independent cancellation and partial-route permissions. [Layered architecture](../../architecture/layered-architecture.md)

[NAV and BSP roadmap](../roadmap.md#goal-and-sequence) · [N3 spatial queries](n03-nav-geometry-connectivity.md#proposed-spatial-query-contract) · [NPC route contract](../../npc/phases/01-navigation.md#proposed-result-contract) · [Player learning](../../learning/player-navigation-learning.md#operating-modes)

**Planning only.** Current behavior comes from source inspection. All contracts, experiments, and acceptance checks below are proposals. N1–N3 describe prerequisites that still need implementation and verification.

## Outcome

A walker pursuing a player on a disconnected rooftop must stop at a useful reachable point or receive a failure. If experienced players routinely jump from a nearby crate, that observation may identify a future link for review. It cannot grant the walker a jump. Where two legal corridors reach the same target, reliable travel times may change which corridor wins.

N4 should explain the chosen route, its endpoint, each required crossing, and how much learned evidence affected the decision. A route must remain valid when smoothing is disabled. A successful search means the declared destination was reached under the requested validation mode.

**Scope boundary.** N1 supplies map lifetime and identity. N2 supplies static clearance and floor support. N3 supplies directed edges, portal intervals, and revision-safe area identities. N4 consumes those inputs to search and refine routes. N5 defines movement capabilities and special actions. N6 owns worker scheduling and live collection budgets. N7 owns changing obstacles. N8 validates proposed links. N10 decides when to apply learned guidance. Use synthetic cost snapshots in N4. No live server observation or NPC movement is required.

## Current behavior to reproduce

| Source | Observation and consequence |
| --- | --- |
| [BuildPath and BuildPathBetweenAreas](../../../src/nav/nav_path.cpp#L71) | Both endpoints use a 1,000-unit nearest-area search. Failure before the inner call can leave an older output intact. The same-area branch accepts a straight leg without a clearance check. |
| [Queue comparator](../../../src/nav/nav_path.cpp#L65) and [area search fields](../../../src/nav/nav_area.h#L74) | The heap compares mutable area costs. An improvement changes an existing entry's priority and pushes the same pointer again. Popped duplicates have no stale-entry check. Parent and marker writes require a global search mutex. |
| [Neighbor expansion](../../../src/nav/nav_path.cpp#L145) | Search reads four directional adjacency lists. Center-height differences above 58 or below −200 units exclude edges. Center distance, a jump threshold of 18 units, crouch flags, and hiding-spot presence drive costs. These are poor proxies for crossing geometry and elapsed time. |
| [Reconstruction](../../../src/nav/nav_path.cpp#L201) | A failed search selects the closest visited center, backtracks at most 10,000 areas, and appends the original goal anyway. A nonempty chain is accepted without proving it reaches the start. Portal half-width is discarded. |
| [Smoothing](../../../src/nav/nav_path.cpp#L242) | Routes of more than three segments can skip intervening points using a point ray raised by 18 units. A false trace result or fraction of at least 0.99 is accepted. Missing floor, posture, and mandatory actions are not checked. |
| [NavPath](../../../src/nav/nav_path.h#L21) and [distance accessors](../../../src/nav/nav_path.cpp#L21) | Validity means a nonempty segment list. Length and interpolation traverse the waypoint vector. Segments can retain map-owned area and ladder pointers. |
| [Pawn request](../../../src/amxx/amxx_nav_natives.cpp#L427) and [async worker](../../../src/nav/async_pathfinder.cpp#L125) | Both consume a boolean plus a nonempty path. The worker inserts a handle before callback delivery. Neither route interface identifies partial progress, cost policy, or geometry validation level. |

## Proposed route contract

Capture the requested endpoints, coordinate convention, movement permissions, flags, partial-route preference, validation mode, search budget, and immutable map, topology, and cost revisions. Use feet internally. Keep requested, resolved, and actually reached points distinct. Report the result status, reason, corridor, travel polyline, physical length, graph cost, and validation level separately.

| Outcome | Invariant | Existing Pawn behavior |
| --- | --- | --- |
| Complete | Valid route to the accepted goal within documented tolerances, including the final leg | Success with a handle |
| Partial | Explicitly requested, meaningful progress to a verified stopping point after goal failure | Failure with no handle. Reserve partial data for an opt-in detailed interface. |
| Invalid start or goal | No acceptable endpoint under the supplied limits | Failure with no handle |
| Unreachable | Valid endpoints, exhaustive search, no route and no accepted fallback | Failure with no handle |
| Unavailable or invalid data | Missing required geometry, incompatible snapshot, or invalid chain | Failure with no handle |
| Budget exhausted | Search stopped before proving the result | Report incomplete work separately from unreachable |
| Cancelled or stale | Request withdrawn or map or topology changed before delivery | Never publish obsolete handles or cross-map callbacks |

**Validation modes.** Keep legacy NAV-only graph queries available without BSP smoothing. Identify them as graph-only in diagnostics. Strict consumers require a verified BSP/NAV pair and supported movement profile. Missing geometry, ambiguous floor selection, or an inconclusive sweep cannot establish a strict route. Existing Pawn signatures, enum values, flags, and callback order remain stable. Disconnected requests previously reported as successful are an intentional correction.

## Player learning cost contract

Keep geometry, permission, and preference separate. Only edges that passed the requested feasibility checks enter cost evaluation. A popular jump, unsupported boost, closed passage, or unapproved shortcut remains unavailable when its requirements are unmet.

1. **Match evidence precisely.** Require the correct map fingerprints, topology revision, original directed crossing identity, movement rules, and compatible action and posture. Keep human measurements distinct from NPC execution times. A human sprint time cannot become a walker's expected speed without a validated conversion.
2. **Use comparable samples.** Accept confirmed L2 crossings with sufficient independent support under L3. Exclude interruptions, ambiguous transitions, knockback, and unrelated waiting. Track congestion separately. A rarely used route may still be fast.
3. **Bound the adjustment.** Begin with a positive baseline movement time. Blend toward a compatible robust estimate using confidence and a documented cap. Add action duration, queue delay, and nonnegative risk penalties once each. If observations already include an action, separate it or reject the sample. Keep every cost finite and nonnegative.
4. **Freeze a revision per request.** Stamp the query before submission. Keep the same weights through expansion, reconstruction, and diagnostics. A new soft-cost revision may leave an older result usable under its original label only while the policy remains authorized. A changed hard restriction invalidates it. Invalidate incompatible heuristic tables before starting another search.
5. **Separate modes.** Off and observe use identical baseline decisions. Shadow computes a comparison without replacing the active route or issuing a second gameplay callback. Apply uses only approved evidence. Disabling guidance restores the baseline for new searches and retires learned route caches.

**Cost fixture.** Route A takes 6 seconds plus a 2-second door action. Route B takes 9 seconds on foot. A wins at baseline. Supply compatible synthetic evidence that reduces B's blended estimate to 7 seconds. Shadow reports B while serving A. Apply selects B. Reverse-direction observations, stale evidence, or disabling learning restore A. If B becomes forbidden, even a near-zero observed time cannot admit it.

## Work sequence

### N4.1 — Establish reference searches and replay fixtures

**Relevant files:** [path API](../../../src/nav/nav_path.h), [graph fixtures](n03-nav-geometry-connectivity.md#work-sequence), [N2 acceptance cases](n02-bsp-contents-collision.md#acceptance-matrix).

- Extend the proposed core test target with an independent Dijkstra reference over explicit directed edges. Hand-calculate costs for a few small graphs so a shared cost bug cannot hide behind algorithm agreement.
- Include a node first discovered through an expensive edge and later improved, equal-cost alternatives, unreachable islands, directed drops, a path longer than the current parent cap, and multiple entry portals into one area.
- Record start and goal projections, graph and cost revisions, flags, expanded states, stale queue pops, graph cost, final distance, action sequence, and trace count. Compare exact costs within a declared numeric tolerance. Allow distinct equal-cost routes unless the deterministic tie-break is under test.
- Run geometry fixtures with smoothing on and off. Include a same-area obstruction, stacked floors, an offset doorway, an unsupported gap, and an obstacle in the final 1% of a sweep.

**Exit check:** Baseline replays expose the false final leg, stale output after failed lookup, and point-only shortcut. The reference solver and hand-calculated fixture costs agree.

### N4.2 — Resolve endpoints and classify partial progress

**Relevant files:** [entry points](../../../src/nav/nav_path.cpp#L71), [grid queries](../../../src/nav/nav_grid.cpp#L111), [N3 matching rules](n03-nav-geometry-connectivity.md#player-learning-contract).

1. Reset all outputs before any return. Reject non-finite coordinates, invalid limits, or stale graph references. Resolve nearby candidates using separate horizontal, vertical, and arrival tolerances. Document the Pawn origin conversion.
2. Check support and clearance between the requested and resolved endpoint where required. A 1,000-unit search radius cannot authorize a snap across a wall or floor. Test exact, projected, same-position, and same-area requests through the same validation path.
3. If a same-area direct leg is blocked, evaluate permitted exits and re-entry where the state model supports it. Otherwise return a precise validation failure. Never treat area membership as proof of a clear segment.
4. For opt-in partial results, evaluate reachable stopping points on visited surfaces. Rank by remaining distance to the requested goal, then graph cost and stable identity. Require safe stopping space, validated access from the corridor, and meaningful improvement over the start. Record the residual distance.
5. Keep budget exhaustion distinct from proven disconnection. Never append a requested point that was not reached. A partial endpoint must not fire a destination-reached event.

**Exit check:** The rooftop fixture yields a verified partial route or a failure. Its last point, length, and interpolation never include the inaccessible rooftop.

### N4.3 — Isolate search state and correct A*

**Relevant files:** [open list and relaxation](../../../src/nav/nav_path.cpp#L109), [NavArea state](../../../src/nav/nav_area.h#L74), [N3 directed graph](n03-nav-geometry-connectivity.md#work-sequence).

- Move best-known costs, predecessor edges, visit state, and queue storage into each query. Use dense indices local to the captured graph. Retain the exact incoming edge so parallel crossings do not collapse into one direction.
- Decide when one state per area is sufficient. If legality or cost depends on entry, posture, or incoming action, distinguish those states. Test an inexpensive entry that cannot reach the exit and a more expensive one that can.
- Push immutable queue records containing the state, cost at insertion, and estimated total. Discard superseded records before goal checks. Reopen an expanded state after a genuine improvement when heuristic consistency is not guaranteed. Resolve ties deterministically and prevent equal-cost cycles.
- Start with a zero heuristic. Enable a stronger bound only when its units and lower-bound assumptions match the active graph. Model endpoint connection costs explicitly and require zero remaining estimate at the accepted goal.
- Check work limits and cancellation during expansion. Remove the global search lock only after snapshot lifetime and concurrent query isolation pass. N6 retains responsibility for worker count and scheduling.

**Exit check:** Baseline A* matches the reference optimum on fixed and seeded graphs. Concurrent searches with different goals or policies leave no search state on shared areas.

### N4.4 — Define costs and exercise learning modes

**Relevant files:** [existing modifiers](../../../src/nav/nav_path.cpp#L151), [path flags](../../../src/nav/nav_path.h#L10), [learning milestones](../../learning/player-navigation-learning.md#work-sequence).

- Record a compatibility policy for the existing distance-based flags. Define a separate time-based policy for comparable movement and learned duration data. Never add seconds directly to GoldSrc distance units.
- Replace center-height assumptions in strict mode with N3 crossing evidence and explicit permissions. Preserve avoid-jump and avoid-crouch as preferences for agents that can perform those actions. Keep hiding-spot presence labeled as a proxy for cover.
- Apply the player learning contract to synthetic summaries. Report baseline time, accepted adjustment, action duration, wait, risk, and the reason any evidence was ignored. Compare both active and shadow searches against their own Dijkstra results.
- Test a weight update during a queued request, a stale map revision, an edited portal, a different movement class, and rollback. No player identifiers or raw histories belong in a path result.

**Exit check:** The two-corridor fixture changes route only in apply mode with compatible evidence. A forbidden edge never enters the search. Observe mode reproduces the baseline route and cost.

### N4.5 — Reconstruct a validated corridor

**Relevant files:** [parent chain](../../../src/nav/nav_path.cpp#L201), [segment representation](../../../src/nav/nav_types.h#L150), [directed portal contract](../reference-improvements.md#directed-links-and-portals).

- Backtrack to the exact start state. Detect cycles, missing parents, inconsistent edge directions, and truncated chains. Bound reconstruction by the actual state count and explicit memory budget. Reject incomplete chains before producing waypoints.
- Keep ordered area and edge IDs, usable portal intervals, source and destination heights, and required posture or actions. Distinguish endpoints from movement direction internally. Preserve legacy enum mapping in the Pawn adapter.
- Choose an approach-aligned crossing inside each usable interval. Validate every raw walking segment against N2 support and the requested hull. Preserve separate departure and landing or dismount points for action fixtures. Unknown actions remain disabled for strict callers.
- If a selected crossing fails, try another verified interval or a bounded search alternative. Avoid blacklisting a whole area because one approach failed. Report exhausted validation work separately from graph disconnection.

**Exit check:** Every complete or partial polyline is supported before optional smoothing. No broken parent chain produces a route. Multiple distinct actions between the same areas retain their identities.

### N4.6 — Smooth corridors without changing route meaning

**Relevant files:** [current shortcut loop](../../../src/nav/nav_path.cpp#L242), [N2 strict queries](n02-bsp-contents-collision.md#proposed-query-contract), [funnel and repair proposal](../modern-techniques.md#route-search-and-maintenance).

1. Split walk sections at mandatory actions, posture changes, precise crossings, and the accepted endpoint. Orient portal sides consistently along travel. Handle collinear corners, repeated vertices, and narrow intervals explicitly.
2. Compare the existing unsmoothed baseline with funnel-generated corners inside each compatible section. Verify the ordered corridor, height continuity, hull clearance, and floor support in 3D. A clear XY shortcut across another floor is invalid.
3. Reject shortcuts that bypass a required interaction, cross a disallowed area, or silently substitute a different priced route. Keep learned costs attached to the original directed crossings. Keep graph cost distinct from the physical length of the smoothed polyline.
4. Cap smoothing probes. On failure or exhausted optimization budget, retain the validated original legs. Never substitute point rays for unsupported hull checks. Without compatible geometry, skip strict smoothing.

**Exit check:** Open corridors simplify while corners, vents, pits, and ledges remain safe. Smoothing preserves goal status, directed crossings, mandatory actions, and the cost revision.

### N4.7 — Finalize distance queries and local corridor repair

**Relevant files:** [NavPath accessors](../../../src/nav/nav_path.cpp#L21), [route cursor reference](../reference-improvements.md#route-details-and-traversal).

- Build cumulative lengths, segment directions, turn information, and the next mandatory action after finalizing the path. Test zero length, repeated points, exact segment boundaries, and distances beyond either endpoint. Keep `nav_path_get_length` in world units.
- Keep a per-follower cursor separate from the immutable route. Restrict projection by floor, supported connectivity, recent progress, and remaining actions. Do not skip a ladder because its top is close in XY.
- After knockback, repair a short entrance section. For small target motion, repair the tail. Revalidate joins, recompute affected distances and costs, and keep the result tied to its revision. Label repaired routes separately from fresh optimal searches.
- Reject repairs across changed topology, unknown actions, incompatible costs, or an invalidated edge. Request a fresh solve when the repair cannot be justified within budget.

**Exit check:** A shove beneath a bridge cannot move the cursor onto the bridge. Small legal repairs preserve the untouched corridor and correct distances. A target moving behind a wall requires a validated alternative or a fresh search.

### N4.8 — Benchmark ALT and verify delivery

**Relevant files:** [landmark proposal](../modern-techniques.md#route-search-and-maintenance), [async manager](../../../src/nav/async_pathfinder.cpp), [Pawn bindings](../../../src/amxx/amxx_nav_natives.cpp#L427), [public path API](../../../scripting/include/navmesh.inc#L888).

- Compare zero, admissible geometric, and directed ALT landmark bounds. Test disconnected landmarks and sparse IDs. Use optimistic costs that include every legal shortcut. Skip undefined distance differences. A cheaper learned edge or newly enabled link requires a still-valid bound, a rebuild, or immediate fallback to zero.
- Key tables by graph and cost floor dependencies under N1. Benchmark preprocessing, peak memory, expansions, and median and tail latency with cold and warm tables. Retain baseline search if acceleration fails to justify its footprint.
- Verify sync and async delivery against the same frozen request. Clear a valid Pawn output ID on every synchronous failure, including unavailable NAV. An accepted current-map async failure receives one failure callback with zero handle and length. Reject superseded results before publication and release undelivered resources.
- Compile the unchanged demo and compare segment lookup, traversal enum values, interpolation, flags, callback order, handle destruction, and reload behavior on Windows x86 and Linux i386. Document intentional corrections and distinguish search cost from the existing length output.

**Exit check:** Every enabled heuristic matches the reference cost under baseline and learned policies. Sync and async calls agree on outcomes. A failed, cancelled, or stale request cannot expose a usable old path.

## Acceptance matrix

| Fixture | Required observation |
| --- | --- |
| Invalid lookup after a successful request | No stale segments, length, or output handle |
| Same position on valid ground | Complete zero-distance result with defined interpolation |
| Same area with an internal obstruction | Valid detour or explicit failure |
| Rooftop on a disconnected island | No fictitious last segment. Partial progress is opt-in. |
| Early search budget exhaustion | Incomplete work remains distinct from unreachable |
| Expensive discovery followed by a cheaper route | Stale queue entries cannot win. Cost matches Dijkstra. |
| Two entries with distinct exit permissions | Search retains the viable state and its exact crossing |
| Invalid or cyclic predecessor chain | No route is published |
| Offset doorway, gap, or near-end obstruction | Strict raw legs and shortcuts respect the body and floor |
| Mandatory jump, crouch, or ladder | Optimization cannot erase the action |
| Repeated waypoints or stacked switchback | Distance queries stay defined and follower progress remains on the correct floor |
| Compatible lower learned cost | Shadow preserves baseline delivery. Apply may change ranking. ALT stays admissible or is disabled. |
| Reverse, stale, contaminated, or forbidden observation | No change to legal edges or baseline ranking |
| Cost update during search and later rollback | One revision per search. New baseline queries ignore retired learned data. |
| Reload while a completion is pending | No obsolete handle or callback reaches a new map |

## State and time dependencies

Freeze the N5 action vocabulary before choosing search keys. Start with region, entry portal, posture and movement mode wherever these change future cost or eligibility. For a timed crossing also track the applicable safe interval. Merge states only when the legal continuations and all future cost assumptions agree.

Use a fixed cost snapshot for ordinary routes. For scheduled passages, test whether later departure can yield earlier arrival and whether waiting is legal. Preserve competing arrivals when a single label would discard a viable route. If timing cannot be modeled, return a conditional safe stop or an explicit unsupported status. Compare against a small time-expanded reference. Benchmark bounded approximations separately and disclose suboptimality. [Execution sequence](../../implementation-sequence.md)

## Timed search acceptance

Use ordinary query-local A* for static work. For predictable scheduled crossings keep bounded nondominated arrival and score labels per equivalent region, entry, posture and safe interval. An earlier arrival dominates a later one only if legal waiting can reproduce its continuations at no higher accumulated score, including wait cost and exposure. Compare against exhaustive time-expanded fixtures.

A lift leaves at four seconds. A three-second path with five risk units must survive beside a six-second path with zero risk. Recompute preparation, approach angle, exposure, arrival and reservation windows after smoothing. Restore the unsmoothed route or replan on failure. Report horizon, label or work exhaustion as incomplete with a reason. Recheck [policy authorization](../../learning/evaluation.md#revision-and-revocation) before delivery.

## N4 completion checklist

- [ ] The lift fixture survives smoothing and pruning. A bounded search cannot manufacture proof of disconnection.
- [ ] Hand-calculated fixtures and independent Dijkstra runs agree with every enabled A* policy on the same state graph.
- [ ] Complete, partial, unreachable, invalid, unavailable, exhausted, and cancelled outcomes have separate tests.
- [ ] Validated raw corridors, smoothed paths, and repairs respect the same supported crossings and movement permissions.
- [ ] Learning modes, frozen weights, heuristic fallback, and rollback pass synthetic replays without live collection.
- [ ] Physical distance, cost breakdown, endpoint residual, validation level, and revision remain independently inspectable.
- [ ] Pawn, async, and concurrent query checks pass on both supported platforms. Performance claims include measured memory and latency.
- [ ] N5 receives action-preserving corridors. N6 receives cancellable, isolated queries. N10 receives a tested interface for approved travel-time evidence.

Start with the disconnected rooftop, the improved queue entry, and the two-corridor learning fixture. Together they test whether the route is real, whether the search found the cheapest legal option, and whether learned evidence can change that decision safely.

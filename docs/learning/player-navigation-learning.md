# Learning from player movement on live servers

Learning Core owns aggregate evidence and policy revisions. Metamod supplies observations, AMXX exposes owner-scoped controls and Pawn sets mode policy. Verify collection with NPC simulation disabled. [Layered architecture](../architecture/layered-architecture.md)

Use [Learning Core](architecture.md) for classification, source-level aggregates, uncertainty and rollback. [Configuration](../architecture/configuration.md#learning-defaults) defines the defaults. The [shared scheduler](../runtime/simulation-scheduling.md) budgets capture and the [evaluation suite](../testing/testing-replay.md) keeps controlled command traces out of production evidence.

[NAV and BSP roadmap](../navigation/roadmap.md) · [Modern navigation techniques](../navigation/modern-techniques.md)

**Feature proposal only.** A server running NavMesh Core should be able to learn useful navigation information from normal human play, including on maps with incomplete NAV coverage. Collection should work without NPC Core installed. No data collection, file writing, or network sharing has been implemented.

## Evidence from live servers

Follow [learning evaluation](evaluation.md) for capture without NPCs, anonymous cohort separation and policy withdrawal. Record opportunity and eligible alternatives alongside outcome. Separate NPC-exposed rounds by policy and population band. Exclude unknown interventions from movement reliability estimates.

A frequent jump, failed ladder approach or recovery route can nominate a [controlled traversal trial](../navigation/certification.md#isolated-action-trial). Compare held-out prediction, controlled execution and approved live results separately. Revoke affected fields and pending preferences when an operator withdraws a source.

## First use case

Players regularly jump from a crate to a balcony that the current NAV graph treats as unreachable. The server groups similar takeoffs and landings, separates ordinary jumps from boosts and knockback, and reports a possible missing link. A validator checks the arc against BSP geometry and the movement profile. An administrator can inspect the result before enabling it.

An ordinary walker still takes the stairs if it cannot jump. A hunter can use the shortcut once its controller has demonstrated the required movement. Observing a human reach the balcony establishes a reason to investigate, not permission for every agent to cross.

## What a server can learn

| Observation | Useful output | Limit |
| --- | --- | --- |
| Time between directed portal crossings | Typical travel time and variation by movement class | Separate free movement from combat, waiting, and slow walking |
| Repeated crossings outside known links | Candidate shortcuts, one-way drops, vents, jumps, and ladder exits | Validate the actual transition and floor before connecting areas |
| Repeated motion through unmapped space | Local coverage gaps and proposed generation seeds | Sparse traces cannot establish a walkable polygon |
| Entry and exit choices at intersections | Likely exits for search and interception after sight is lost | Use historical frequencies only, never a hidden player's current location |
| Occupancy and queues at narrow passages | Expected delay by direction and crowd level | Separate temporary barricades from permanent geometry |
| Sustained occupancy near defensible positions | Possible hold spots and candidate approach routes | Exclude spawns, freeze time, idle players, and forced waiting |
| Failed attempts and repeated corrections | Suspect edges and map-author diagnostics | A death, disconnect, or change of goal is not evidence of an impossible crossing |

## Operating modes

| Mode | Behavior |
| --- | --- |
| Off | No observation or learned routing. Use as the control for comparisons. |
| Observe | Collect local summaries and display reports. Routes remain unchanged. Recommended first deployment. |
| Shadow | Compare proposed costs and routes with the active policy without steering NPCs. |
| Apply | Use bounded, validated guidance and individually approved links. Support immediate rollback. |

Sharing is a separate opt-in setting, disabled by default. A production server can collect evidence without changing gameplay or sending data elsewhere. Give operators notice text, storage limits, retention periods, inspection, export, reset, and per-map disable controls.

## Work sequence

### L1 — Capture reliable movement · N1, N6

Use the [N6 player learning contract](../navigation/phases/n06-async-lifecycle.md#player-learning-contract) for main-thread sampling, bounded queues, loss reporting, and separation from live route requests. The same lifecycle rules apply to L3 aggregation and L5 persistence.

Use the combined module’s [Metamod hooks](../../sdk/amxmodx/public/sdk/amxxmodule.h) for post-movement observation. The [current configuration](../../src/moduleconfig.h) still needs hook wiring. Accept supplemental Pawn events only for declared gaps. Deduplicate by source event and actor lifetime. Verify one sample stream with the demo absent and NPC simulation disabled.

- Observe living human players only. Exclude fake clients, spectators, replay proxies, NPCs, and plugin-controlled movement. Let the game mode label class, speed, gravity, boost, and special movement where known.
- Sample server-observed foot position, velocity, stance, movement category, grounded state, and simulation time. Start by testing 5–10 samples per second for ordinary travel. Capture takeoff, landing, ladder, and posture transitions at simulation resolution in a short bounded memory buffer. Never reconstruct a precise jump from sparse samples alone.
- Split observations at spawn, teleport, disconnect, long frame gaps, map change, physics changes, or uncertain movement. Separate knockback, boosts, surfing, bunny hopping, and plugin abilities from ordinary walking. Unknown causes remain diagnostic.
- Use temporary slot generations for continuity. Discard raw movement buffers after summarization or disconnect. Persist no names, Steam IDs, IP addresses, chat, raw commands, or complete player trajectories.

**Exit check:** A player reconnecting into a reused slot cannot create an imaginary cross-map jump. An ordinary run, boost, and teleport produce distinct outcomes. Run with NPC simulation disabled.

### L2 — Match movement to the graph · N2, N3

Use the [N3 player learning contract](../navigation/phases/n03-nav-geometry-connectivity.md#player-learning-contract) for candidate selection, ambiguous transitions, and evidence invalidation after edits.

Use [NavGrid](../../src/nav/nav_grid.h) to find candidate areas, then score floor height, stance clearance, portal crossings, velocity, and continuity with the previous area. Hold ambiguous changes briefly at seams. Compare simple hysteresis with a short sequence of candidate areas if stacked floors still cause errors.

Keep an explicit unmatched state. For travel outside the mesh, aggregate coarse floor-aware cells and directional entry and exit regions. When no NAV is loaded, permit BSP-backed coverage reports only. Keep new coverage separate from the active graph.

**Exit check:** Walking beneath a bridge cannot create a bridge connection. Crossing a seam repeatedly while stationary cannot inflate traffic counts. A genuine off-mesh shortcut remains visible in the report.

### L3 — Accumulate evidence without rewarding repetition · N6, N9, N10

Use the [N9 player learning contract](../navigation/phases/n09-visibility-surface-data.md#player-learning-contract) to tag crossings with verified surface and exposure context. Movement alone cannot establish what a player saw or heard.

Use the [N7 obstacle context](../navigation/phases/n07-runtime-obstacles.md#player-learning-contract) to separate free movement, waiting, and interaction time. Exclude unresolved state changes from ordinary crossing estimates.

Use the [N4 cost contract](../navigation/phases/n04-pathfinding-smoothing.md#player-learning-cost-contract) to test how approved summaries affect pathfinding. N4 uses synthetic evidence to verify ranking, heuristic safety, and rollback before live collection begins.

Bucket measurements by BSP and NAV fingerprints, movement rules, profile, direction, and observation version. For unmatched coverage use BSP identity and the sampling grid revision. Store mergeable counts, travel-time histograms, takeoff and landing regions, success and confirmed failure counts, and coarse round coverage. Keep human observations separate from NPC execution results.

- Count attempts at an identifiable start, then classify success, failure, or interruption. Exclude interrupted attempts from success-rate estimates and track them separately. Calculate typical transit times from completed comparable crossings.
- Cap repeated contributions per temporary session and edge. Require evidence across multiple sessions and rounds. Apply conservative confidence estimates and decay stale data. A busy server or one skilled jumper should not dominate every profile.
- Keep popularity, speed, danger, and feasibility separate. An uncommon route may still be optimal. Estimate waits separately to avoid charging congestion twice. Never infer that an unused link is blocked.
- Start each learned cost near its validated baseline. Bound adjustments, freeze weights during a search, and publish changes at round boundaries. If a reduced cost breaks a landmark lower bound, rebuild that table or fall back to a safe heuristic.

**Exit check:** A single player repeating a shortcut cannot approve it. A crowded passage changes waiting estimates without permanently changing free-walk speed.

### L4 — Validate discovered links · N5, N8

Follow the [N8 review workflow](../navigation/phases/n08-nav-generation-editing.md#player-learning-contract) for missing areas, candidate links, approval, and rollback.

Use the [N5 traversal contract](../navigation/phases/n05-movement-traversal.md#player-learning-contract) to separate a demonstrated crossing from an action a particular controller can execute. N8 owns discovery, deduplication, and review of new links.

1. Group similar directed crossings by floor, departure region, landing region, stance, and movement class. Identify whether the gap is a missing link, missing area, or bad map match.
2. Check for an existing equivalent connection. Verify support, body clearance, direction, run-up, trajectory, and landing against the [N2 query contract](../navigation/phases/n02-bsp-contents-collision.md#proposed-query-contract).
3. Reject unexplained movement and isolate transitions requiring custom abilities or dynamic objects. Require a controller-specific execution test before an NPC profile may use a special action.
4. Show operators the candidate, confidence, evidence distribution, required abilities, expected benefit, and rejection reasons. Use the states discovered, validated, approved, active, and disabled. Keep approval separate from automatic cost tuning.
5. Publish approved links in a removable overlay. Rebuild affected incoming edges and invalidate dependent route and field caches. Preserve stock NAV v4/v5 files and authored metadata.

**Exit check:** A human boost does not become a solo jump. An approved one-way drop does not create an ascent. Disabling the overlay restores baseline graph behavior.

### L5 — Persist locally and combine community evidence · N1, N6, N11

Follow the [N11 operator workflow](../navigation/phases/n11-pawn-api-diagnostics.md#player-learning-contract) for permission checks, review, retention, import and rollback.

Keep learning summaries in a versioned store separate from the [disposable preprocessing cache](../navigation/phases/n01-loading-validation.md#derived-data-cache-contract). A cache rebuild must not erase accumulated observations. Start with manual export and import of aggregate files. Consider scheduled synchronization only after operators can inspect and reject imports.

- On the main thread, capture the minimum required state into bounded buffers. Move aggregation and file work off the frame loop where safe. Under load drop low-priority samples and expose dropped counts. Never block a game frame waiting on disk or a network service.
- Merge compatible histogram bins and counts rather than averaging server averages. Use deduplicated batch IDs, per-source contribution limits, minimum support for exported groups, and quarantine for mixed map revisions or physics settings. Never exchange raw traces or player identifiers.
- Validate imported summaries locally. Imported link suggestions cannot carry approval into another server. Keep a local baseline and separate community contributions so an operator can discard one source or revert a batch.
- Track persistent evidence separately from active map generations. On a mesh edit, quarantine area-based statistics until a geometry-aware remap succeeds. On a gravity change, isolate affected movement classes. A failed import leaves current routing unchanged.

**Exit check:** Importing a batch twice has no effect. Two servers running different jump settings cannot pool incompatible jump evidence. A server can remain fully local and continue operating through storage or synchronization failure.

### L6 — Verify gameplay value · N10–N12

Compare [N10 guidance](../navigation/phases/n10-tactical-queries-shared-routes.md#player-learning-contract) against the baseline using the [N12 evaluation plan](../navigation/phases/n12-release-verification.md#player-learning-contract). Decide separately whether to enable collection, local guidance and shared evidence.

Compare off, observe, shadow, and apply modes on identical map scenarios. Hold out later rounds and at least one participating server when evaluating shared weights. Avoid training on NPCs following their own learned routes.

| Question | Measure |
| --- | --- |
| Are discoveries real? | Verified candidates, false links, rejected boosts, and unmapped regions recovered |
| Are routes better? | Arrival time, stuck rate, failed actions, route switching, and successful detours |
| Does the horde improve? | Doorway throughput, blocked time, worst wait, and approach diversity |
| Is pursuit fair? | Decisions use only permitted perception and historical aggregate tendencies |
| Can a live server afford it? | p95 and p99 frame time, memory, disk growth, dropped samples, and queue age |

**Exit check:** Observe mode leaves routes unchanged. Applied guidance improves a measured workload without granting impossible traversal or hidden player knowledge. Resetting learning restores the original policy and removes its dependent caches.

## Recommended first release

After explicit local enablement, collect directed crossing times, intersection choices, and missing-link reports on live servers in observe mode. Provide local heatmaps and a review queue first. Enable bounded travel-time adjustments only after shadow comparisons. Keep automatic topology edits, raw movement archives, individual player profiling, and neural training outside the initial scope.

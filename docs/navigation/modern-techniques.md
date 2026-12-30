# Modern navigation techniques for GoldSrc

Benchmark portable algorithms through the core harness. Run live comparisons through the combined module’s frame coordinator so worker costs and engine calls share one measured budget. [Layered architecture](../architecture/layered-architecture.md)

Evaluate dynamic local regions before global remeshing, bounded belief maps for lost contacts, and incremental repair for repeated local changes. Compare timing wheels, hot-state arrays and spatial hashing under the [shared workload](../testing/testing-replay.md#population-and-network-matrix). Gate experimental guidance on [held-out evaluation](../learning/architecture.md).

[NAV and BSP roadmap](roadmap.md#goal-and-sequence) · [N1 loading and cache plan](phases/n01-loading-validation.md) · [ZBot and L4D2 reference review](reference-improvements.md)

**Status — proposed designs and experiments.** The target is a CPU-only, 32-bit CS 1.6 server. The first workload is a horde pursuing moving players through narrow, changing routes. Keep the same navigation services usable by human NPCs, armed zombies, and independent Pawn plugins. No throughput or population figures are verified.

## Experiment priorities

| Priority | Experiment and baseline | Adoption condition |
| --- | --- | --- |
| First | Independent small graph oracles, generated properties and metamorphic mutations | Expose deliberate breakage in geometry, timed search and lifecycle fixtures. |
| First | Cost-aware scheduling against request counts | Lower worst service delay under [admission limits](../runtime/resource-admission.md) without more missed deadlines. |
| High | Bounded arrival and score labels against static A* and time expansion | Preserve feasible boarding after smoothing with explicit incomplete outcomes. |
| High | Sparse [target beliefs](../runtime/information-boundaries.md) and counterexample-guided NAV validation | Improve search coverage or reduce repeated traversal failures without hidden inputs. |
| High | Contiguous hot actor state and urgency scheduling against uniform updates | Improve measured clustered throughput with unchanged contacts and attack deadlines. |
| Later | Incremental repair, bounded bottleneck coordination and hierarchical planning | Beat fresh search and simple queues on measured recurring workloads. |
| Experimental | Learned ranking and contextual bandits | Require [independent evaluation](../learning/evaluation.md), explicit approval and safe withdrawal. |

Keep the initial runtime CPU-based and deterministic. Avoid dependencies on a general ECS, server GPU, production reinforcement learning or continuous global planning. Retain simple fallbacks for each experiment.

## Choosing a technique

| Situation | Start with | Experiment when the baseline struggles | Measure |
| --- | --- | --- | --- |
| One agent, one goal | A* with a validated corridor | ALT landmarks or hierarchical A* | Nodes expanded, route cost, latency |
| Many compatible agents, one target | Reverse Dijkstra from reachable approach areas | Shared fields with traffic guidance | Searches avoided, arrival times, queue length |
| Target moves a short distance | Repair the end of the corridor | Predict a reachable interception point | Replans and failed interceptions |
| Door or barricade changes | Invalidate affected edges and reroute | D* Lite for persistent objectives | Repair work versus fresh searches |
| Predictable platform or trap | Timed link with a waiting area | Safe Interval Path Planning (SIPP) | Missed crossings and total travel time |
| Dense local traffic | Neighbor filtering, separation, and queueing | ORCA and density-aware steering | Contacts, stalls, throughput, steering cost |
| Many agents surround a target | Greedy reservation of reachable positions | Auction, Hungarian assignment, or min-cost flow | Position conflicts and switching frequency |

Keep A* and Dijkstra as reference implementations. Adopt extra machinery only when it improves a reproducible workload without losing required movement constraints. Compare identical inputs and cost policies.

## Geometry and runtime data

### Compact graph and hierarchy · N1–N3

Keep editable NAV records and build an immutable runtime graph after validation. In compressed sparse row (CSR) storage, consecutive offsets identify each area's range of edges in flat arrays. Store destination indices, portal geometry, action IDs, and base costs contiguously. Maintain a predecessor index referencing the same directed edges. Keep stable file IDs separate from dense indices and from Pawn handles.

Store changing blockers, danger, and traffic in independently versioned overlays. Publish read-only snapshots to workers. Reuse only compatible static preprocessing through the [N1 cache contract](phases/n01-loading-validation.md#derived-data-cache-contract).

For large maps, test a hierarchy of regions, rooms, portals, and local corridors. Hierarchical A* can choose entrances at long range and refine nearby segments. Preserve one-way connections, validate the refined route, and fall back to full search on failure. Compare route cost against unrestricted A* to quantify any detour.

### Layered distance and clearance fields · N2, N3, N8

Sample distance to static obstacles in sparse tiles near walkable surfaces. Keep floors separate where a bridge crosses a corridor. Use signed distances where inside/outside classification is reliable. Otherwise store clearance plus an explicit unknown state. Record ceiling height, available width, slope, turning room, and landing space at relevant crossings.

Use these samples to rank spawn candidates, estimate wall proximity, and reject obviously unsuitable links for larger bodies. Check final movement and placement with the supported hull on the correct floor. A cached field cannot certify clearance through a moving door. Compare memory and false rejection rates across tile resolutions using a vent, stairs, a narrow door, and stacked floors.

### Generated off-mesh links · N2, N5, N8

Find exposed edges, sample departure and landing positions, solve for candidate launch velocities, and sweep the hull along each simulated trajectory. Verify run-up, headroom, flight clearance, landing support, and recovery space. Validate both directions independently. Store required speed, posture, gravity assumptions, action duration, and an explicit failure reason.

Start with drops, standing jumps, crouch jumps, and gaps. Test vaults, climbs, and hunter leaps only with a corresponding movement controller. Keep unverified candidates disabled. A gravity or hull change invalidates affected results. Replay borderline trajectories against live GoldSrc physics before enabling them.

## Route search and maintenance

### ALT landmarks · N4

Precompute distances to and from selected landmarks on the directed graph. Combine finite triangle-inequality bounds with an admissible baseline. For area U, goal G, and landmark L, candidates are `d(L,G) − d(L,U)` and `d(U,L) − d(G,L)`. Take the maximum valid lower bound and zero. Skip terms involving unreachable endpoints.

Use a graph with optimistic costs and every allowed shortcut for the query. Removing an edge or increasing cost preserves that lower bound. Adding a cheaper edge can invalidate it. Fall back to a safe heuristic when assumptions change. Begin with 8, 16, and 32 landmarks. At 5,000 areas, 16 landmarks, two directions, and four bytes per distance, the tables alone occupy 625 KiB. Verify optimal costs against Dijkstra. [ALT research](https://www.microsoft.com/en-us/research/publication/computing-the-shortest-path-a-search-meets-graph-theory-2/)

### Funnel paths and corridor repair · N4–N5

Retain the ordered areas and usable portal intervals alongside the final waypoints. Run funnel smoothing on compatible walk sections. Split at posture changes, drops, jumps, ladders, and interactions. Validate floor support and hull clearance after smoothing.

After knockback, project feet onto a nearby reachable section, repair the corridor entrance, and preserve the remaining suffix. For a small target move, repair the end instead. Reject a repair that crosses floors, skips mandatory actions, or enters a closed edge. Bound repair work and request a fresh route if continuity is lost. Test a shove near a switchback under a bridge. [Detour path corridors](https://recastnav.com/classdtPathCorridor.html)

### Travel time and incremental repairs · N4–N7

First exclude physically impossible or forbidden edges. Compare legal alternatives in equivalent seconds.

```text
route cost = movement time + action duration + expected wait
           + danger penalty + congestion penalty
```

Keep the components inspectable. Avoid charging the same queue delay twice. Compare breaking a barricade with taking a detour using the caller's estimated action time. Preserve an admissible search heuristic when adding unusually fast links such as teleporters.

Test D* Lite when the objective persists and localized edge costs change repeatedly. Reuse previous search state only within its graph, goal, and cost-policy lifetime. Limit retained state and measure repair cost against fresh A*. Prefer shared fields or local repairs for rapidly moving targets unless benchmarks show otherwise. [D* Lite](https://www.cs.cmu.edu/~maxim/files/dlite_tro05.pdf)

## Dynamic interactions

### Reservable actions and safe intervals · N5, N7

Represent an interaction with entry and exit positions, preconditions, capability requirements, capacity, expected duration, availability, reservation expiry, and failure outcomes. Examples include calling an elevator, mounting a ladder, breaking a window, waiting for a door, and traversing a teleporter. Navigation returns a proposed action. The live controller claims it, executes it, and verifies the exit. Release claims on interruption, timeout, removal, or world change. [Smart Object reservations](https://dev.epicgames.com/documentation/unreal-engine/smart-objects-in-unreal-engine---quick-start?lang=en-US)

For predictable hazards or moving platforms, evaluate states that combine location and a safe occupancy interval. Include arrival time, a safe place to wait, boarding time, and sufficient time to exit. Keep the search horizon bounded. If the schedule becomes unreliable, invalidate the prediction and check the live object again. Compare a timed crossing with a longer permanent route. [SIPP](https://www.cs.cmu.edu/~maxim/files/sipp_icra11.pdf)

## Horde routing and local movement

### Shared flow fields and guidance graphs · N7, N10

Run multi-source reverse Dijkstra from legal positions around a target. Follow incoming edges while evaluating the original forward action and cost. Share a field only across compatible destination sets, profiles, permissions, and graph and cost revisions. Handle exact final approach separately. Keep objective progress independent of pursuit direction.

Add traffic guidance through bounded directional costs based on measured waits, capacity, opposing traffic, and occupancy. Smooth observations, stagger updates, and require a meaningful improvement before switching routes. Apply hard closures immediately. Reduce congestion penalties gradually after a queue clears. Test parallel passages and a sudden barricade. Count arrivals, route oscillations, and the worst individual wait so average throughput cannot conceal starvation.

Start with deterministic weights. Consider offline or online optimization only after recording representative workloads. [Guidance graph optimization](https://ijcai.org/proceedings/2024/35) · [Online guidance](https://arxiv.org/abs/2411.16506)

### Predictive avoidance and density · N7, N10, NPC Phase 3

Use a local spatial index to select neighbors with overlapping height ranges. Compare simple separation with a short-horizon velocity solver based on Optimal Reciprocal Collision Avoidance (ORCA). Constrain proposals to the route corridor, achievable acceleration, and safe floor. Validate the next displacement through the engine.

Full reciprocity assumes cooperation. Give human-controlled players room without expecting them to yield. Let smaller zombies yield to a tank, and allow attackers to approach their assigned engagement range. Adjust desired speed and spacing with local density. In tight queues, avoid lateral oscillation and reserve scarce passages. Treat weighted responsibility and physics constraints as experimental adaptations requiring their own collision tests. [ORCA](https://gamma-web.iacs.umd.edu/ORCA/) · [Density-aware crowd movement](https://gamma-web.iacs.umd.edu/DenseSense/)

### Bottlenecks and priority inheritance · N7, N10

Record usable width, capacity, opposing queues, crossing time, and blocked duration per constrained crossing. Reserve a ladder or landing before entering, with a verified exit and an expiry. Age waiting priorities, alternate opposing queues, and test short periods of directional traffic.

For persistent conflicts, try a bounded priority inheritance with backtracking (PIBT) policy over a few discrete waiting positions. Let a blocking agent inherit priority while finding a legal place to yield. Undo tentative claims if the chain has no exit. Continuous GoldSrc movement still needs collision checks and a safe wait fallback. Test two groups meeting in a vent with and without a passing bay. [PIBT preference research](https://arxiv.org/abs/2505.12623)

### Interception and surrounding · N10, NPC Phase 4

Predict a few possible exits from observed target motion, recent history, and reachable connections. Compare pursuer and target arrival times. Limit prediction as observations age. Give a pursuer no hidden knowledge of an unseen player's current position.

Generate reachable positions for melee, waiting, interception, and alternate approaches. Check hull fit, travel time, attack reach, line of sight, occupancy, and crossing conflicts. Compare greedy claims with auction-style bidding, Hungarian matching for small stable groups, and min-cost flow when positions have multiple slots. Penalize unnecessary reassignment. If a target stands against a wall, leave invalid positions unused and queue excess attackers outside melee range.

## Server performance and evaluation

### Budgeted work and simulation detail · N6, N9, N12

Batch neighbor filtering, scoring, distance checks, and visibility candidates over contiguous data. Profile scalar code first. Compare SIMD results with the scalar reference on supported CPUs. Keep engine traces, entity writes, and Pawn callbacks on the main thread. [Data-oriented crowd example](https://dev.epicgames.com/documentation/unreal-engine/city-sample-project-unreal-engine-demonstration?lang=en-US)

Prioritize urgent recovery, close threats, invalid routes, ordinary refreshes, then background analysis. Age lower priorities and cap per-frame delivery. Coalesce duplicate requests. Example trials include two workers, a 1 ms main-thread budget, 256 pending requests, 16 completions per frame, and 16 MiB of field cache. Test each independently against the single-worker baseline before choosing defaults.

| Consumer simulation tier | Experimental decision cadence |
| --- | --- |
| Immediate combat | 30–60 Hz, capped by server frames |
| Nearby pursuit | 15–30 Hz |
| Distant pursuit | 5–10 Hz |
| Remote movement planning | 1–5 Hz |
| Dormant | Event-driven |

Choose tiers using distance, visibility, arrival time, recent damage, sounds, and committed actions. NPC Core owns tier changes. Keep collision, physics, critical deadlines, and invalidation responsive at every tier.

### Adaptive costs and offline analysis · N10–N12

See [learning from player movement](../learning/player-navigation-learning.md) for the proposed server-side observation, validation, and optional cross-server workflow. Keep player demonstrations separate from NPC traversal outcomes.

Record per-edge attempts, successful completions, durations, and failures by profile. Separate bad geometry from a temporary crowd, abandoned order, or closed door. After enough relevant samples, apply a capped penalty with decay and occasional retries. Reset on topology changes. Never turn a prohibited action into an allowed one through learning.

Use aggregate replay data offline to identify stuck points, reliable jumps, suspected gaps, repeated barricades, common escape paths, and reinforcement opportunities. Evaluate tuned weights on held-out maps and waves. Keep deterministic costs as the fallback. Runtime neural inference is outside the baseline.

### Navigation laboratory and release gates · N11–N12

Plan a standalone tool linked to `nav_core` for recorded queries, synthetic agents, obstacle placement, algorithm comparisons, and replay. Display clearance, reachability by profile, field direction, travel time, visibility, danger, congestion, spawn quality, and failure heatmaps. Repeat physics-sensitive cases on a live server.

1. Check individual routes, directed drops, and dynamic costs against the reference search. Exercise cached and uncached results.
2. Replay identical 1, 8, 16, 32, and 64-agent scenarios with fixed inputs. Include knockback, a sealed door, a moving target, opposing traffic, and two floors sharing XY coordinates.
3. Compare node expansions, median and p95 query time, p95 and p99 server frame time, queue age, memory, successful arrivals, collisions, blocked time, and route switches. Record hardware, server build, map identity, and settings.
4. Reject changes that enable forbidden crossings, use stale geometry, or leak resources. For approximate methods, publish the route-quality tradeoff and measured benefit before enabling them.

**First zombie experiments, in priority order:** shared flow fields, corridor repair, predictive avoidance, traffic guidance, attack-position assignment, generated jumps, dynamic barricades, density-aware steering, interception, and adaptive costs. Implement prerequisite correctness checks in roadmap order.

# N10 — Tactical queries and shared routes

NPC Core requests candidate positions and fields from Navigation Core. NPC controllers own final claims and choices. Partition shared results by permitted knowledge as well as costs and capability. [Layered architecture](../../architecture/layered-architecture.md)

[NAV and BSP roadmap](../roadmap.md#goal-and-sequence) · [N4 search](n04-pathfinding-smoothing.md) · [Horde algorithms](../modern-techniques.md#horde-routing-and-local-movement) · [Player learning](../../learning/player-navigation-learning.md#work-sequence) · [N11 diagnostics](n11-pawn-api-diagnostics.md)

**Planning only.** The observations describe the current checkout. The field solver, tactical queries, learning and experiments below depend on the planned N1–N9 contracts.

## Outcome

A wave of walkers can share travel costs to several reachable attack positions around a survivor. A heavy zombie that cannot fit through a vent gets a compatible route. A rifle user can request cover with a clear firing line. A closed barricade immediately disqualifies affected crossings even when the cheaper route was just computed.

NavMesh Core supplies reachable positions, costs, evidence and alternatives. NPC Core selects goals, owns tactical claims, requests passage leases from N7, drives local movement and executes attacks. Before NPCs exist, use synthetic consumers and scripted obstacle snapshots to test the same decisions.

## Current behavior to reproduce

| Source | Observation and planning consequence |
| --- | --- |
| [Area adjacency and tactical records](../../../src/nav/nav_area.h#L45) | Each area exposes directional neighbors, hiding spots, approaches and encounters. Build incoming edges from validated actions. A stored spot still needs a reachability and exposure check. |
| [Search state](../../../src/nav/nav_area.h#L74) and [path builder](../../../src/nav/nav_path.cpp#L88) | Search costs live on areas. A shared field needs independent storage so unrelated searches cannot overwrite it. |
| [Neighbor expansion](../../../src/nav/nav_path.cpp#L146) | Current expansion uses center height limits and center distance with crouch and jump modifiers. Prefer-safe penalizes areas without hiding spots. This cannot measure current danger or cover relative to a threat. |
| [Path interpolation](../../../src/nav/nav_path.cpp#L42) | A point along a single path does not tell another agent which portal or action to take from a different start. Preserve N4 corridor reconstruction and N5 action metadata. |
| [Pawn queries](../../../scripting/include/navmesh.inc#L842) | Hiding spots, ladders and individual paths are exposed. Plan separate read access for encounter direction, ranked positions and shared field samples in N11. |

## Proposed query contract

- **Inputs.** Freeze graph and BSP revisions, start state, destination set and terminal costs, movement profile, permissions, group, cost policy, obstacle and guidance revisions, knowledge available to the caller, time horizon and work limit.
- **Eligibility.** Resolve support, body fit, action requirements, one-way direction and N7 restrictions before scoring. Model stance or incoming direction as part of the state when it changes future legality or cost. Reject unsupported time-dependent queries from static field reuse.
- **Costs.** Report physical travel time separately from weighted score. Show action duration, queue delay, exposure, danger and learned adjustment. Keep edge costs finite and nonnegative. Compare arrival times using time fields, never a danger-weighted score.
- **Results.** Return status, revision, reachable candidates, selected goal, next directed action and portal, score components, rejection counts and remaining uncertainty. Distinguish unreachable, incomplete, stale, unsupported and no eligible candidate. Use stable tie breaks.
- **Sharing.** Key fields by every input affecting legal successors or costs, including terminal weights and group restrictions. Keep exact start and final approach checks per consumer. A field guides the next route segment. N5 and N7 revalidate execution.
- **Lifetime.** Publish immutable results through N6. Bound queued builds, resident bytes and retained revisions. Expire obsolete requests and discard late results. Handle a cache miss with an individual N4 search or a visible deferred result.

## Player learning contract

Follow [L3 and L6](../../learning/player-navigation-learning.md#work-sequence), [N4 cost rules](n04-pathfinding-smoothing.md#player-learning-cost-contract) and [N9 evidence limits](n09-visibility-surface-data.md#player-learning-contract). Dedicated servers can accumulate directional times and intersection choices before NPCs exist.

| Evidence | Proposed use | Guardrail |
| --- | --- | --- |
| Completed comparable crossings | Blend a robust travel-time estimate toward the profile baseline as independent support grows. | Bound the change, decay old support and keep N4 lower bounds valid. Separate waiting from free travel. |
| Exit frequencies after a junction | Rank plausible exits from a last observed position. | Smooth sparse counts, expire predictions and exclude hidden current coordinates. |
| Repeated waits or failed actions | Investigate a choke or propose a temporary penalty. | Separate live closures, interruptions and crowds. Human success cannot grant a capability. |
| Damage or threat events supplied by a mode | Add bounded, group-specific danger with expiry. | Traffic alone means neither danger nor safety. Avoid using the same event in multiple cost terms. |
| New crossing or unmatched movement | Forward to [N8 review](n08-nav-generation-editing.md#player-learning-contract). | No learned shortcut enters the graph through a cost update. |

Keep player aggregates separate from NPC outcomes. Off uses deterministic costs. Observe collects only. Shadow computes a separate result without steering. Apply accepts versioned, approved summaries and refreshes affected fields. Reset removes learned influence and dependent results while retaining current physical restrictions. N11 owns controls and N12 evaluates held-out outcomes.

## Work sequence

### N10.1 — Establish tactical and routing baselines

**Relevant files** — [path builder](../../../src/nav/nav_path.cpp), [area records](../../../src/nav/nav_area.h), [N3 graph](n03-nav-geometry-connectivity.md).

- Build small directed fixtures with two exits, unequal reverse costs, a drop, ladder, unreachable island, narrow vent and stacked floors. Include targets in the same area with different final approach costs.
- Record independent forward Dijkstra results from each legal start to each goal. Compare N4 A* against that reference under identical profiles and costs.
- Inventory authored tactical records. Preserve entry and exit directions, spot IDs and normalized reveal positions. Distinguish unavailable analysis from an analyzed empty crossing.

**Exit check** — Every fixture has expected reachability, cost, allowed first actions and tactical evidence before introducing shared work.

### N10.2 — Build reachable-area and tactical position queries

**Relevant files** — [area geometry](../../../src/nav/nav_area.h), [N5 movement](n05-movement-traversal.md), [N9 sight](n09-visibility-surface-data.md).

- Run bounded forward searches for reachable areas, travel-time bands and escape exits. Use reverse reachability for positions that must reach a target. Report frontier truncation.
- Sample supported positions from portals, hiding spots and area interiors. Test crouched and standing cover relative to a supplied threat, peek clearance, sight lines, arrival time and escape options.
- Rank ambush, sniper and defender positions by caller range, exposure and approach direction. Identify choke candidates using capacity and detour cost. Score flank and alternate routes by shared corridor length and added travel time.
- Return a bounded, spatially diverse list with score explanations. Verify the selected point again after occupancy changes.

**Exit check** — A nearby spot behind a one-way barrier loses to reachable cover. Two alternatives sharing the same blocked doorway do not qualify as independent escapes.

### N10.3 — Solve shared destination fields

**Relevant files** — [N4 search](n04-pathfinding-smoothing.md), [N5 actions](n05-movement-traversal.md), [N6 scheduling](n06-async-lifecycle.md).

- Seed multi-source reverse Dijkstra with legal goal states and their final approach costs. For each incoming edge u → v, evaluate the original forward action from u and relax the cost at u using that edge plus the settled cost at v.
- Store the winning terminal, forward edge, action and remaining cost. Resolve equal costs deterministically and prevent zero-cost successor cycles with settlement order. Leave unreachable states explicit.
- Reconstruct corridors using the chosen portals. Check exact endpoint fit and current occupancy. Fall back to individual search when consumer-specific constraints invalidate the shared choice.

**Exit check** — All reachable starts agree with independent forward search within a documented numeric tolerance. Following successors always terminates at a legal goal.

### N10.4 — Manage moving goals and changing costs

**Relevant files** — [async manager](../../../src/nav/async_pathfinder.cpp), [N7 obstacles](n07-runtime-obstacles.md).

- Coalesce compatible requests and separate agent profiles, abilities and cost revisions. Track active readers, memory, build time, reuse count and stale discards.
- Recompute terminal candidates when the target changes position. Reuse a coarse field only while its goal set and terminal costs remain valid. Resolve the precise approach independently.
- Apply hard block vetoes immediately. Stagger soft updates and use a bounded fallback while rebuilding. Recheck newly opened shortcuts on the next eligible refresh.
- Compare full rebuilds against individual A* for moving targets. Evaluate incremental repair for localized changes and hierarchy for large maps only after measuring a bottleneck. Verify repairs against fresh search.

**Exit check** — Closing a door during a build cannot publish a usable crossing through it. A moving target cannot cause unbounded queued builds.

### N10.5 — Add danger, density and traffic guidance

**Relevant files** — [N7 passages](n07-runtime-obstacles.md), [traffic guidance](../modern-techniques.md#horde-routing-and-local-movement).

- Maintain separate layers for transient group danger, exposure, occupancy and directional queue delay. Propagate influence over permitted connections with bounded range and decay. Keep objective progress independent of mobile pursuit targets.
- Estimate capacity from usable width, profile spacing and measured service time. Smooth opposing traffic counts, limit penalties and require meaningful improvement before rerouting. Measure worst wait alongside throughput.
- Supply desired portal, local density, legal waiting positions and reservation requirements to NPC Core. Evaluate ORCA and priority inheritance there with human non-cooperation, narrow queues and no-yield fallbacks.

**Exit check** — Parallel passages distribute traffic without repeated switching. Removing congestion restores baseline costs. An expired group warning cannot affect another team.

### N10.6 — Evaluate interception and surrounding positions

**Relevant files** — [tactical references](../reference-improvements.md#horde-navigation-and-tactical-queries), [NPC architecture](../../npc/architecture.md).

- Generate plausible exit hypotheses from permitted observations and historical choices. Compare target and pursuer arrival intervals. Widen uncertainty with age and stop predicting when evidence expires.
- Sample reachable melee, ranged, waiting and intercept positions around a target. Reject wall intersections, bad floors, impossible attack ranges and conflicting approaches. Return capacity and reassignment cost.
- Compare greedy assignment with auction methods, Hungarian matching for small stable groups and min-cost flow for multi-slot positions. Keep actual claims and expiry in NPC Core.

**Exit check** — A survivor against a wall leaves invalid slots empty. Excess attackers receive legal waiting positions or an explicit failure. Hidden target movement cannot change a prediction with identical permitted inputs.

### N10.7 — Select plausible reinforcement locations

**Relevant files** — [N9 tactical checks](n09-visibility-surface-data.md), [N7 restrictions](n07-runtime-obstacles.md).

- Accept mode-defined entry regions, exclusion zones, objective direction, travel-time bands, last-cleared times and relevant observers. Keep this query separate from NPC target knowledge.
- Require a directed path from an allowed entry and onward to the objective. Suppress repopulation until travel from an entry is plausible. Check the final hull, occupancy and current concealment from every relevant observer.
- Record rejection reasons so the mode can wait or choose a different wave. Never silently relax visibility or physical constraints.

**Exit check** — A nearby sealed room stays ineligible. A second observer can veto a point hidden from the first. Exhausted trace budgets defer the decision.

### N10.8 — Replay learning and choose algorithms by workload

**Relevant files** — [learning evaluation](../../learning/player-navigation-learning.md#work-sequence), [N12 release plan](n12-release-verification.md).

- Replay fixed and moving goals with 1, 8, 16, 32 and 64 consumers. Mix ordinary zombies, heavy units and armed profiles. Compare independent searches, shared fields and guidance separately.
- Measure build and sample latency, break-even reuse, memory, arrivals, collisions, blocked time, worst wait, route switches and approach diversity. Mark movement-dependent metrics pending until a suitable controller exists.
- Compare all learning modes with frozen inputs and held-out rounds. Publish fallback rules and disable optional methods without demonstrated benefit.

**Exit check** — Guidance can change a legal route ranking. It cannot enable a forbidden action, leak hidden state or survive reset.

## Acceptance matrix

| Fixture | Required result |
| --- | --- |
| One-way drop and asymmetric ladder | Forward costs and directions survive reverse expansion. |
| Equal-cost goals and zero-cost links | Stable terminal selection without loops. |
| Mixed hulls at a vent | Separate compatible fields and correct reachability. |
| Cover across a wall | Reachability and threat-specific sight both checked. |
| Two routes sharing a choke | Shared exposure to blockage reported. |
| Door closes mid-build | Old crossing vetoed immediately. |
| Rapidly moving goal | Bounded backlog and valid final approach. |
| Opposing queues | Worst wait and oscillation visible in the report. |
| Temporary group danger | Correct scope, decay and reset. |
| Cornered target | Valid capacity and overflow behavior. |
| Two observers at spawn | Any visible or unresolved case prevents approval. |
| Sparse or incompatible player data | Deterministic fallback and no invalid shortcut. |

## Field admission and information boundaries

Bound concurrent fields, scratch memory and retained generations within the [shared budget](../../runtime/simulation-scheduling.md). A partial field may answer settled states only. Route unsettled starts through an individual search or defer. Compare repairs against fresh search and invalidate changed hard dependencies before sampling.

Share a goal field only among consumers authorized to know the destination and its contributing evidence. Give an unaware walker the objective field until a permitted report arrives. Test revocation after faction changes, squad splits and report expiry. For a lift or lease-dependent crossing use a time-aware individual solver when supported. Otherwise stop at the verified waiting point. Test both a missed lift and a full waiting zone.

## Private knowledge and changing reachability

Run [paired hidden occupancy trials](../../runtime/information-boundaries.md#paired-acceptance-trials) across individual and shared selection. Change an unseen player at a remote attack slot. Compare candidate lists, rankings, rejection hints, response timing and issued intents. Restrict inputs before scoring and keep privileged spawn vetoes out of tactical feedback.

After a split, merge or newly opened shortcut, recompute affected terminal assignments, negative answers and successor chains. Compare every small fixture with individual searches under the same authorized knowledge and profile.

## N10 completion checklist

- [ ] Field reuse cannot disclose a hidden occupant or retain stale negative reachability after reopening.
- [ ] Tactical results explain eligibility, ranking and missing evidence.
- [ ] Shared costs and actions agree with independent directed searches.
- [ ] Invalidation, resource limits and fallback behavior pass moving-goal tests.
- [ ] Historical guidance is reversible and independent of hidden live state.
- [ ] N11 receives diagnostic fields, N12 receives workloads and NPC Core receives execution boundaries.

**Start with N10.1.** Use the asymmetric drop fixture to prove search direction before measuring horde speedups.

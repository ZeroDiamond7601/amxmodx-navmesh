# Phase 4 — Perception, intelligence and pursuit

Metamod captures verified stimuli, N9 supplies evidence and NPC Core owns beliefs. Deduplicate supplemental Pawn events at ingestion and preserve the original observation time. [Layered architecture](../../architecture/layered-architecture.md)

[NPC roadmap](../architecture.md#development-roadmap) · [Phase 2 entities](02-entity-lifecycle.md) · [Phase 3 movement](03-movement-traversal.md#proposed-controller-contract) · [Player learning](../../learning/player-navigation-learning.md#work-sequence)

**Planning only.** The controller, event sources, tuning values and acceptance runs below are proposals. The first playable scenario uses a walker and a human player on a full server.

## Outcome

A zombie hears a footstep behind a wall, turns toward the sound, and walks to a reachable investigation point. When the player crosses a doorway, the zombie recognizes a hostile, tracks the player while moving, and closes the distance. The player breaks sight at a fork. The zombie checks the last sighting, searches plausible exits, then resumes its wave objective if the search fails.

A second zombie can cover another exit when the game mode permits coordination. A human guard can use the same observations to hold a doorway. The profile controls sensory limits and reaction speed. The behavior policy chooses what to do with the evidence.

Phase 4 delivers movement orders, view commands and attack intent. Phase 3 executes movement and traversal. Phase 5 validates attacks at execution time and owns weapon timing, hit detection, damage and death. Phase 6 measures horde capacity.

## Current repository and phase handoffs

| Source | Consequence for Phase 4 |
| --- | --- |
| [Point queries](../../../src/bsp/bsp_file.cpp#L280) and [visibility fallback](../../../src/bsp/bsp_file.cpp#L145) | The point helpers test leaf pairs. Missing visibility data can produce a positive answer. Use potential sets to prioritize candidates and verify current sight with live traces. |
| [Engine functions](../../../sdk/hlsdk/engine/eiface.h#L138) and [module hooks](../../../src/moduleconfig.h#L31) | The SDK lists sound emission and tracing functions. Verify actual event capture on the selected module configuration. Document which sounds require a game-mode adapter. |
| [Phase 2 lifecycle](02-entity-lifecycle.md#proposed-ownership-and-state-contract) | Bind observations to an entity lifetime. Reuse of a player slot or NPC entity index must never transfer an old target, order or reservation. |
| [Phase 3 follower](03-movement-traversal.md#proposed-controller-contract) | Supply a reachable goal and independent facing direction. Consume waiting, partial progress, traversal commitment and failure before issuing another order. |
| [N9 perception evidence](../../navigation/phases/n09-visibility-surface-data.md#proposed-query-contract) and [N10 tactics](../../navigation/phases/n10-tactical-queries-shared-routes.md#proposed-query-contract) | Request ray evidence, sound estimates, approach slots and arrival times. NPC Core owns recognition, beliefs, decisions and tactical claims. N7 grants passage leases. |
| [NPC scheduling](../architecture.md#scheduling-and-performance) | Vision, decisions and aiming have different update rates. Preserve observation timestamps across those rates and expire stale work. |

## Proposed decision contract

| Record | Required state |
| --- | --- |
| Observer | NPC generation, map revision, eye position, stance, view direction, faction, sensory profile, current order and decision sequence. |
| Observation | Source type, observation time, expiry, perceived position or region, uncertainty, optional verified identity, sampled points and reason for the result. |
| Contact memory | Last confirmed sighting, velocity inferred from visible samples, last audible region, recognition progress, confidence, last searched locations and expiry. |
| Decision | Active behavior, eligible alternatives, score components, selected contact or search region, switch reason, minimum commitment and next review time. |
| Intent | Order revision, destination and tolerance, facing point, desired spacing, optional attack request, claim lifetime and evidence timestamp. |
| Feedback | Route status, obstruction, current action commitment, aim error, lost claim, interruption and completion reason. |

Capture live events and traces on the server thread. Feed decisions a bounded snapshot of observations. Keep engine handles inside the adapter and resolve identity again before acting. Workers may rank locations from immutable data. Discard late results when the owner, map, order or relevant evidence changes.

Use the server clock for reaction delay, memory decay, cooldowns and claim expiry. A deferred sight check leaves the last observation timestamp intact. When its freshness window closes, suspend direct tracking and attack intent. A later memory deadline ends the search.

### First walker decision order

| Condition | Action | End or interrupt when |
| --- | --- | --- |
| Removed, incapacitated or stopped | Cancel intent and release claims | A valid new order and active state permit action. |
| Committed jump, ladder or attack | Preserve the required action and queue ordinary retargeting | Completion, failure or an allowed safety interruption. |
| Recognized hostile in reach | Face a verified target point and request a melee action | Contact becomes stale, the target moves away or Phase 5 accepts the request. |
| Visible hostile outside reach | Pursue a reachable approach position | Reach, lost sight, failed approach or a stronger eligible target. |
| Recent sighting or credible sound | Investigate the last supported location | Reacquisition, arrival, invalidation or expiry. |
| Unchecked plausible exits | Search a bounded sequence of reachable regions | New evidence, exhausted candidates or search deadline. |
| No credible lead | Resume the assigned objective, patrol or idle | A new order or observation arrives. |

## Player learning contract

Use [server learning modes](../../learning/player-navigation-learning.md#operating-modes), [N9 evidence limits](../../navigation/phases/n09-visibility-surface-data.md#player-learning-contract) and [N10 historical guidance](../../navigation/phases/n10-tactical-queries-shared-routes.md#player-learning-contract). A server with human players alone can collect directional travel times and junction choices.

| Evidence | Permitted use | Required check |
| --- | --- | --- |
| Historical choices at a fork | Rank reachable exits after losing sight at that approach. | Match incoming direction, layer, rules and available exits. Ignore the current player's actual hidden choice. |
| Comparable traversal times | Estimate plausible arrival windows for an intercept. | Keep target movement assumptions separate from pursuer capabilities. Recheck current obstacles. |
| Repeated traffic around a blind corner | Prioritize a search point or a visibility audit. | Require fresh sensory evidence before acquiring a target. |
| Unmapped shortcuts or boosts | Send a candidate to N8 review. | Require approved topology and a capable Phase 3 controller before use. |

Keep anonymous aggregate counts and durations by compatible map, graph, profile and rules revision. Cap repeat contributions, require independent support, decay old evidence and blend sparse observations toward the baseline. Keep NPC decisions out of human training data. Per-NPC contact memory ends with the encounter or lifecycle reset.

Off uses deterministic search preferences. Observe records aggregate evidence. Shadow logs a parallel ranking without issuing commands or claims. Apply permits bounded adjustments to eligible search choices. Rollback invalidates dependent predictions and restores baseline ranking. Sharing remains separately opt-in.

## Work sequence

### 4.1 Establish repeatable perception scenarios

**Relevant files** — [Phase 3 replay](03-movement-traversal.md), [N11 laboratory](../../navigation/phases/n11-pawn-api-diagnostics.md), [NPC controller](../architecture.md#autonomous-player-style-controller).

1. Build a future test course with an offset doorway, opaque wall, moving door, vent, stacked floors, two-exit junction and narrow passage. Define scripted players, NPCs, sound events and order changes.
2. Record the server clock, update cadence, profile, map revision, seed, available observations, selected action and outgoing command. Keep ground truth in the evaluator. Use scripted inputs to isolate sensing from decision errors.
3. Run paired scenarios where a player takes different hidden exits after the same sighting. Keep all permitted observations and obstacles identical until the reveal. Compare decisions, aim and goal changes step by step.

**Exit check** — The replay identifies the first divergent observation or command. Identical evidence and seeds produce identical decisions before the reveal.

### 4.2 Acquire and lose visual contact

**Relevant files** — [BSP queries](../../../src/bsp/bsp_file.cpp#L280), [engine traces](../../../sdk/hlsdk/engine/eiface.h#L140), [N9 sight checks](../../navigation/phases/n09-visibility-surface-data.md).

- Gather nearby player and NPC candidates. Filter invalid lifetimes, inactive entities and excluded factions. Use range, horizontal and vertical view angles, stance-adjusted eyes and trusted visibility information to prioritize traces.
- Sample head, torso and exposed body points. Skip the observer and verify which entity or obstacle the ray actually reaches. Test doors, glass, other actors, smoke supplied by the game mode and partial cover.
- Distinguish clear, blocked, uncertain and deferred samples. Track recognition time separately from the instant a ray clears. Give the current contact priority while reserving checks for new candidates.
- On occlusion, freeze the last observed position and velocity. Cancel pending recognition when a brief glimpse ends too soon. Emit spotted and lost transitions once per contact change.

**Exit check** — A same-leaf wall blocks acquisition. Crouching behind cover changes visible samples. Closing a door during the reaction delay prevents an attack request.

### 4.3 Hear and investigate sound events

**Relevant files** — [sound interface](../../../sdk/hlsdk/engine/eiface.h#L138), [N9 sound estimates](../../navigation/phases/n09-visibility-surface-data.md), [runtime obstacles](../../navigation/phases/n07-runtime-obstacles.md).

- Verify capture for footsteps, shots, impacts, doors and explosions. Record event time, origin, category, strength and source reliability. Deduplicate an event reported by both the engine and a game-mode adapter.
- Apply distance, configured attenuation, hearing sensitivity and obstruction evidence. Use PAS for prioritization. Give uncertain sounds a search region and short expiry. Keep anonymous noises anonymous.
- Resolve a reachable investigation point on the correct floor. Combine repeated sounds within a short window and avoid repeated replanning for one burst. A new sound may redirect a search according to its confidence and age.

**Exit check** — The walker investigates a footstep behind a wall. A silent player leaving the area produces no new tracking information. A floor above the listener remains a distinct hypothesis.

### 4.4 Build memory, recognition and target selection

**Relevant files** — [NPC blackboard](../architecture.md#perception-and-decision-making), [Phase 2 bindings](02-entity-lifecycle.md).

- Keep a bounded contact table per NPC. Store visual and audible evidence separately. Estimate velocity only from compatible confirmed samples. Discard discontinuities caused by respawn, teleportation or identity changes.
- Define a behavior tree for safety, committed actions, explicit orders, pursuit, investigation and fallback. Within each branch score eligible options by confidence, recency, travel time, threat, objective value and crowding.
- Give profiles explicit reaction delay, persistence and switch thresholds. Use stable tie breaks and seeded variation. Immediately clear invalid hostility or expired identities. Age out weak memories and bound table growth.
- Label scripted hunt destinations and authorized ally reports by source and age. Keep them separate from personal sight. A report may initiate a search under the game mode's rules.

**Exit check** — Two similarly ranked enemies do not cause rapid switching. A faction change invalidates hostile intent immediately. A new player in a reused slot inherits no previous memory.

### 4.5 Reproduce player-like aim while moving

**Relevant files** — [Phase 3 command execution](03-movement-traversal.md#proposed-controller-contract), [view angles](../../../sdk/hlsdk/common/usercmd.h#L27), [parity checks](../architecture.md#L224).

- Choose a visible aim point and compute yaw and pitch from the current eye position. Bound turn rate and acceleration, handle angle wraparound and account for stance changes. Preserve intended travel as the view rotates.
- Define reaction latency, tracking error and correction speed independently of aggression. Keep variation continuous across frames. Limit prediction to recent visible motion and clamp it against plausible travel.
- Compare scripted turns and strafes with a controlled player reference under matching frame timing. Measure time to first turn, angular error, overshoot, settling time and deviation from the desired route. Establish tolerances from repeated trials.
- Send Phase 5 a timestamped aim and attack request with a unique action ID. Suppress duplicates while awaiting acknowledgement. Let Phase 5 recheck identity, hostility, reach, aim, obstruction and weapon readiness at execution.

**Exit check** — A bot tracks a lateral target while crossing a doorway without drifting off its route. It stops correcting toward hidden movement after occlusion. A delayed acknowledgement cannot trigger duplicate strikes.

### 4.6 Pursue, intercept and search after losing sight

**Relevant files** — [N10 tactical queries](../../navigation/phases/n10-tactical-queries-shared-routes.md), [N6 lifecycle](../../navigation/phases/n06-async-lifecycle.md), [Phase 3 recovery](03-movement-traversal.md).

1. Generate reachable approach positions at the profile's preferred engagement distance. Use the current visible target or a permitted objective. Refresh when the goal moves materially, the route fails or the current position becomes unsafe.
2. Coalesce requests and back off repeated failures. Preserve safe committed traversal. Treat a partial endpoint as a place to reassess visibility and reachability.
3. After sight loss, investigate the last confirmed region. Enumerate plausible exits from directed connections, elapsed time and observed heading. Compare target and pursuer arrival windows. Discard physically impossible interceptions.
4. Rank exits with bounded historical guidance when enabled. Track checked regions and remaining search time. Clear a region only after observing enough of it. End the search when evidence expires or viable candidates run out.

**Exit check** — At a fork the walker may choose the historically common exit and be wrong. A barricade removes a blocked option. Reacquisition supersedes the old search, and a late route result cannot reinstate it.

### 4.7 Coordinate small groups and allocate approach positions

**Relevant files** — [N10 assignment](../../navigation/phases/n10-tactical-queries-shared-routes.md), [Phase 3 avoidance](03-movement-traversal.md), [horde guidance](../../navigation/modern-techniques.md#horde-routing-and-local-movement).

- Request reachable approach, waiting and interception positions. Begin with deterministic greedy claims ordered by travel time and waiting age. Check hull fit, capacity, attack range, existing occupancy and approach conflicts.
- Assign short leases to an NPC generation and order. Renew only while progressing or legitimately waiting. Release on expiry, removal, changed target or invalid geometry. Limit reassignment to meaningful improvements.
- Queue excess attackers outside the strike zone. Let Phase 3 handle immediate collision avoidance and passage reservations. Allow coordinated searches to distribute distinct exits through explicit group orders or authorized reports.

**Exit check** — A target against a wall leaves inaccessible attack slots unused. Two walkers can inspect different exits. Removing the front walker releases its claim and lets a waiting walker advance.

### 4.8 Verify learning, diagnostics and full-server operation

**Proposed files** — `src/npc/intelligence/`, `src/npc/coordination/`, `src/integration/engine/`, `scripting/include/npc.inc` and `scripting/tests/npc_test.sma`.

- Specify Pawn queries for current sight, selected enemy and behavior state. Document when stale or anonymous contacts return no entity. Define spotted and lost callbacks, removal during callbacks and order cancellation.
- Provide authorized diagnostics for view cones, ray blockers, sound regions, observation ages, candidate scores, turn error, search deadlines, route revisions and claims. Bound per-frame traces and event queues. Track dropped samples and the oldest deferred observer.
- Compare off, observe, shadow, apply and reset on identical scenarios. Hold out later rounds and an independent server for shared evidence claims. Measure first-exit prediction, time to reacquire, false pursuit duration, wasted travel and target switches. Check fairness with the paired hidden-exit replay.
- Repeat with all player slots occupied on Windows x86 and Linux i386. Include disconnect, slot reuse, map change, NAV reload, observer removal, wave reset and callback reentry. Verify stable client identities and cleanup of every contact, claim, timer and outstanding order.

**Exit check** — Observe and shadow preserve active decisions. Reset restores the baseline under the same evidence. Full-server tests produce no stale targets, duplicated events or retained claims.

## Acceptance matrix

| Scenario | Required result |
| --- | --- |
| Opaque wall within one visible leaf | No confirmed visual contact. |
| Door closes during recognition | Pending attack intent expires. |
| Deferred traces during overload | Stale observations cannot refresh tracking. |
| Footstep above a ceiling | Investigate a plausible floor and retain uncertainty. |
| Duplicate reports of one gunshot | One investigation stimulus. |
| Equal threats and a faction change | Stable choice followed by immediate invalidation. |
| Strafing across the yaw boundary | Short turn and preserved world-space movement. |
| Two hidden exits with identical evidence | Identical commands until new evidence arrives. |
| Partial route beside a blocked target | Reassessment and bounded fallback. |
| Target against a wall | Reachable slots only and orderly waiting. |
| Historical favorite becomes blocked | Current feasibility overrides learned preference. |
| Disconnect, entity reuse and wave reset | No inherited memory, claims or late commands. |

## Search beliefs and shared knowledge

After contact loss, compare a last-sighting search with a bounded distribution over reachable regions. Seed plausible exits using the final observed heading, elapsed time and approved historical frequencies. Propagate only along feasible transitions and retain an unknown-location share. Reduce a region's weight after a sufficiently complete negative observation. Preserve uncertainty behind cover or when checks are deferred. Expire the distribution and return to the original objective.

Test two agents with different observations of the same player. Compare their choices before a report, after permitted delivery and after expiry. Repeat with hidden occupancy changes and with shadow learning. Prevent private spawn checks, shared fields or squad claims from revealing a hidden destination. Measure reacquisition, false pursuit and query cost against the baseline. [Learning architecture](../../learning/architecture.md)

## Bounded pursuit experiment

Compare last-known-position search against [sparse reachable beliefs](../../runtime/information-boundaries.md#perception-and-memory). Track unknown probability after pruning. A missed scan cannot rule out an exit. Test two pursuers searching divergent floors with and without permitted communication.

Measure target switches, aim reversals, search coverage, false tracking and time to respond to real danger. Set minimum commitment, hysteresis and interruption priorities per profile. Preserve emergency safety overrides. Repeat with a hidden player occupying a distant goal.

## Phase 4 completion checklist

- [ ] The selected policy improves measured search behavior without inferring hidden occupancy or oscillating between equivalent targets.
- [ ] Vision and hearing produce timestamped evidence with explicit uncertainty.
- [ ] Recognition, memory, target choice and loss of contact are reproducible.
- [ ] Moving aim passes player-reference checks while preserving Phase 3 movement.
- [ ] Pursuit, search and group claims terminate or recover under interruption.
- [ ] When enabled, player learning passes hidden-information, held-out and rollback checks.
- [ ] Both full-server runs verify slot-free operation and lifecycle cleanup.
- [ ] Phase 5 receives attack intent, aim evidence, action IDs and cancellation rules. Phase 6 receives per-observer costs and horde workloads.

**Start with 4.1.** Replay the same doorway sighting followed by two different hidden exits. This catches accidental access to unseen player state before tuning pursuit or learning.

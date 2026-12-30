# Phase 6 — Horde performance and diagnostics

Profile the whole module with one frame clock. Charge shared searches and completion processing once across N6 and NPC scheduling. Verify legacy polling cannot advance simulation or reset budgets. [Layered architecture](../../architecture/layered-architecture.md)

[NPC roadmap](../architecture.md#development-roadmap) · [Phase 5](05-combat-damage-animation.md) · [Player learning](../../learning/player-navigation-learning.md#work-sequence) · [Phase 7](07-weapons-ranged-combat.md)

**Planning only.** The population sizes below are benchmark targets. Establish capacity on the intended server with the actual game mode and client load.

## Outcome

A wave of walkers pursues players through a narrow passage. A barricade redirects the front group while the rear queue slows down. Nearby combat continues on schedule. The operator can explain why an NPC is waiting, which work took the frame budget and how much capacity remains for another wave.

## Current repository and phase handoffs

| Source | Consequence |
| --- | --- |
| [Async manager](../../../src/nav/async_pathfinder.cpp#L24) | Initialization starts one worker thread. Measure admission, queue delay, search time and delivery independently before changing concurrency. |
| [Completion processing](../../../src/nav/async_pathfinder.cpp#L147) and [frame hook](../../../src/amxx/amxx_api.cpp#L111) | Establish who drains results on each build. Deliver callbacks once within the shared frame budget. |
| [Phase 2 entity limits](02-entity-lifecycle.md#L85) | Count active bodies, reservations, pending frees, attachments and corpses against the engine reserve. |
| [Phase 3 movement](03-movement-traversal.md), [Phase 4 perception](04-perception-intelligence-pursuit.md) and [Phase 5 combat](05-combat-damage-animation.md) | Preserve physical integration, contact freshness, action deadlines and exactly-once outcomes under load. |
| [Engine packing callback](../../../sdk/hlsdk/engine/eiface.h#L481) | Verify actual network visibility and available measurements for ordinary entities on each server configuration. |

## Proposed scheduling contract

| Work | Initial service rule | Overload behavior |
| --- | --- | --- |
| Body, collision, damage, expiry and cleanup | Process every server frame in stable order. | Reserve time first. Reduce new admissions if mandatory work exceeds budget. |
| Steering and aim | Start at 30–60 Hz within frame rate. | Reuse bounded intent between updates. Stop unsafe motion when intent expires. |
| Combat decisions | Start at 10–20 Hz. | Prioritize active engagements. Maintain existing impact and reload deadlines. |
| Vision | Start at 5–10 Hz with staggered samples. | Preserve unknown results and expiry. Age waiting jobs to prevent starvation. |
| Tactics | Start at 2–5 Hz. | Reuse compatible scores and drop superseded calculations. |
| Paths, sounds and learning | Event-driven with bounded queues. | Coalesce duplicate work, retain critical events and expose rejection counts. |

Derive the available module time from the server frame target, measured game cost and explicit headroom. Count work shared with NavMesh Core once. Use elapsed time and item limits together. Keep live engine access on the main thread. Workers receive immutable inputs and return revision-tagged results.

## Player learning contract

Measure off, observe, shadow and apply independently. Track eligible observations, accepted samples, drops by reason, age, serialization time and bytes retained. Protect navigation and combat before background aggregation. Drop low-priority evidence when buffers fill and expose the affected profile, area and time window.

Compare coverage at a congested entrance with coverage in quiet corridors. If overload systematically removes difficult crossings, flag the sample as incomplete before using it for guidance. Keep synthetic horde results separate from player summaries. Verify local operation during slow storage, disabled sharing and interrupted imports.

## Work sequence

### 6.1 Capture the baseline and define workloads

**Relevant files** — [N12 performance plan](../../navigation/phases/n12-release-verification.md), [NPC scheduling](../architecture.md#scheduling-and-performance).

- Record hardware, build, map revisions, server cadence, client activity, plugins, scenario seed and diagnostic settings. Measure the game alone, the combined module with zero NPCs and a single active walker.
- Repeat cold starts and warmed waves at 1, 8, 16, 32 and 64 requested NPCs. Record actual admitted counts and capacity failures. Match client traffic and spawn order between comparisons.
- Include an open pursuit, opposing doorway traffic, vertical routes, a moving goal, clustered deaths and a sudden barricade. Define expected legal outcomes before timing.

**Exit check** — Each trial can be repeated and distinguishes a missed frame from a delayed worker result or a rejected spawn.

### 6.2 Instrument the complete frame

**Proposed files** — NPC scheduling in src/runtime/scheduling/ and bounded counters and event storage in src/runtime/diagnostics/.

- Measure exclusive time for lifecycle, sensing, decisions, steering, traces, combat, animation, callbacks and learning. Track worker utilization separately. Record queue wait, service time and delay to consumption.
- Retain rolling distributions for median, p95, p99 and worst frame, plus deadline misses and age of the oldest deferred NPC. Tag long frames with counts and subsystem costs.
- Measure instrumentation overhead using the same scenario with counters, detailed capture and overlays individually enabled.

**Exit check** — A scripted burst of path requests appears in the correct queue and frame samples. Nested queries avoid double counting.

### 6.3 Schedule work fairly across NPCs

**Relevant files** — [N6 request lifecycle](../../navigation/phases/n06-async-lifecycle.md), [Phase 4 decision state](04-perception-intelligence-pursuit.md#proposed-decision-contract).

- Distribute periodic work by stable handle generation. Prioritize imminent contact, visible threats, traversal commitments and long waits. Preserve a minimum service opportunity for distant agents.
- Define active, nearby and distant update policies with separate promotion and demotion thresholds. Promote immediately on damage, relevant sounds or a new interaction. Recheck stale contacts before attacks.
- On a long frame, advance deadlines once and limit catch-up. Track expired decisions. Avoid a synchronized burst of scans after a pause or map load.

**Exit check** — A distant walker becomes responsive on contact while the front group retains correct hit timing. No live agent remains indefinitely deferred.

### 6.4 Share routes and reduce repeated queries

**Relevant files** — [N10 fields](../../navigation/phases/n10-tactical-queries-shared-routes.md), [N9 filtering](../../navigation/phases/n09-visibility-surface-data.md).

- Group compatible destinations, capabilities, permissions and cost revisions. Compare shared fields with individual searches. Keep exact final approaches and progress cursors per NPC.
- Batch spatial candidates and reuse validated potential rows. Retain observer-specific live rays. Reuse temporary buffers with measured high-water limits.
- Invalidate affected crossings immediately when a door closes. Stagger field refreshes and fall back to individual routes or waiting when the shared answer becomes stale.

**Exit check** — Mixed walkers and heavy units select legal routes. A stale shared field cannot direct the next agent through a closed door.

### 6.5 Measure crowd flow and recovery

**Relevant files** — [horde algorithms](../../navigation/modern-techniques.md#horde-routing-and-local-movement), [Phase 3](03-movement-traversal.md).

- Use a floor-aware neighbor index to limit local checks. Compare simple steering, density-dependent speed and predictive avoidance against the same baseline.
- Measure doorway arrivals per interval, worst individual wait, collisions, blocked duration, oscillations, detours and recovery requests. Count waiting separately from persistent obstruction.
- Test passing bays, opposing ladders, players who refuse to yield and a heavy zombie blocking a narrow route. Expire abandoned claims and reassign positions after death.

**Exit check** — Any selected policy improves its target workload while preserving legal movement and acceptable worst waits. Retain the simpler policy where results are inconclusive.

### 6.6 Bound entity, memory and network costs

**Relevant files** — [Phase 5 corpse lifecycle](05-combat-damage-animation.md), [engine interface](../../../sdk/hlsdk/engine/eiface.h).

- Track peak live entities, pending removals, reserved slots, corpse lifetime, attachment count, scratch buffers and retained snapshots. Verify headroom before admitting each wave.
- Measure per-client traffic for dispersed and clustered hordes, animation changes, weapon effects and late visibility. Compare a nearby observer with a distant observer. Record the measurement method when byte attribution is approximate.
- Reduce redundant cosmetic updates first. Preserve meaningful collision, pose, attack and sound cues. Shorten optional corpse retention under pressure before exhausting the gameplay reserve.

**Exit check** — A synchronized death wave and immediate replacement cannot overcommit entities. Clients still see the correct attacks and surviving bodies.

### 6.7 Exercise overload, diagnostics and learning

**Proposed files** — NPC admin diagnostics, replay scenarios and restricted Pawn inspection commands.

- Display current service tier, last update age, next deadline, route revision, blocker, reservation and learning drops for a selected NPC. Limit viewer scope and refresh frequency.
- Inject slow storage, missing navigation, a blocked worker and an expensive callback in isolated tests. Observe the first degraded feature and recovery after pressure clears.
- Replay learning modes with identical workloads. Check that shadow decisions take no movement claims and that dropped observations cannot become evidence of failure.

**Exit check** — Operators can distinguish congestion, scheduling delay and missing geometry. Performance recovers without a map restart after transient overload.

### 6.8 Establish supported limits and hand off

**Relevant files** — [N12 release verification](../../navigation/phases/n12-release-verification.md), [NPC architecture](../architecture.md).

- Repeat mixed waves on Windows x86 and Linux i386 with occupied player slots. Include repeated map rotations and owner unload. Compare retained resources after equivalent idle periods.
- Publish per-workload capacity with hardware, settings, frame distribution, bandwidth, entity reserve, rejected work and limiting subsystem. Mark untested populations explicitly.
- Give later phases a fixed comparison workload. Repeat it when weapons, squad messages or objective entities add cost.

**Exit check** — Each recommended limit has reproducible evidence, an overload response and a recovery test. Phase 10 can repeat the exact scenario.

### Worked scenario — A barricade closes during a wave

Use the same map, human movement script and spawn schedule for each run. Place two parallel approaches to one target. One route has a high-capacity doorway. The other includes a vent that excludes the heavy profile. Record the event time of every closure, change of route and arrival.

| Event | Expected scheduling decision | Evidence to retain |
| --- | --- | --- |
| Wave admitted | Allocate only within the entity reserve. Spread initial scans and route requests. | Requested, admitted, deferred and rejected counts with reasons. |
| Chasers converge | Reuse compatible fields. Keep attack positions and local movement individual. | Builds per compatible group, consumers per field and queue age. |
| Door closes | Stop entry immediately. Allow eligible walkers to use the vent. Keep heavy units waiting or send them to another legal goal. | Time to veto the first unsafe crossing, path replacement delay and rejected stale deliveries. |
| Door opens | Refresh affected costs and stagger reconsideration. Preserve committed traversal. | Number of route switches per actor and time until the queue clears. |
| Wave ends | Retire orders, claims and bodies according to policy. | Live and retained resources after the same idle period. |

Calculate throughput as successful arrivals divided by elapsed scenario time. Report completion separately as arrivals divided by admitted agents. Keep rejected admissions visible alongside both figures. For agents still waiting at the end, record time already spent waiting and mark them unfinished. Dropping them from latency reports would hide starvation.

Repeat with movement alone, then sensing, combat, effects and learning enabled in turn. If the combined configuration exceeds its budget, retain the first failing timeline and repeat with the suspected subsystem disabled. Compare the same time window and population before attributing the spike.

## Acceptance matrix

| Scenario | Required result |
| --- | --- |
| Idle versus one walker | Fixed and per-agent costs visible. |
| Simultaneous wave | Scans stagger and deadlines hold. |
| All agents chase one goal | Compatible work shares correctly. |
| Same goal with different hulls | Legal movement retained per profile. |
| Door closes during refresh | Immediate crossing veto. |
| Opposing traffic | Worst wait and deadlock recovery recorded. |
| Distant agent takes damage | Prompt promotion and fresh targeting. |
| Long frame during attack | One committed impact. |
| Corpse and attachment spike | Reserve survives and cleanup completes. |
| Storage stall | Learning drops visible without blocking simulation. |
| Full server and map rotation | Stable player population and bounded retained state. |
| Instrumentation enabled | Overhead measured separately. |

## Capacity decisions

Use the [population matrix](../../testing/testing-replay.md#population-and-network-matrix) and [overload policy](../../runtime/simulation-scheduling.md#budget-and-overload). Compare client render time and visible actors separately from network bytes and server simulation. Gate larger stress trials on entity headroom. Measure compact storage, pooling and sleeping agents one change at a time. Wake a distant actor during a burst of contact events and check its first safe response.

## Importance and client capacity

Rank optional updates by time to contact, active actions, visibility, audibility, nearby obstacles and dangerous traversal. Exercise immediate, nearby, approaching, distant and inactive workloads. For each record maximum service delay, wake conditions and mandatory work. Wake on contact risk, support changes, valid stimuli or approaching action deadlines.

Repeat the [room trial](../../runtime/resource-admission.md#concentrated-room-trial) with real actors. Compare lanes, queueing, density-aware speeds, splitting, attack slots and delayed reinforcements against simple steering. Reject any speedup that creates invisible hits, starvation or lost contact checks.

## Phase 6 completion checklist

- [ ] Supported density is measured per client and service class, including the worst-served actor.
- [ ] Repeatable scenarios cover target populations and real client load.
- [ ] Scheduling preserves physics, combat timing and fairness.
- [ ] Shared work and local steering pass correctness comparisons.
- [ ] Entity, memory, network and learning overhead are measured.
- [ ] Supported limits and degraded behavior are documented per platform.
- [ ] Later phases receive a reproducible performance baseline.

**Start with 6.1.** Record the empty server and single-walker costs before optimizing a whole wave.

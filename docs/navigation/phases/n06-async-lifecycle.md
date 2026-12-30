# N6 — Async pathfinding, lifecycle, and player learning budgets

The combined module owns the clock, worker lifetime and completion queue. N6 controls navigation admission within the common budget. NPC Phase 6 schedules simulation against the remaining allowance and reports total frame cost once. [Layered architecture](../../architecture/layered-architecture.md)

[NAV and BSP roadmap](../roadmap.md#goal-and-sequence) · [N1 map identity](n01-loading-validation.md#derived-data-cache-contract) · [N4 route contract](n04-pathfinding-smoothing.md#proposed-route-contract) · [N5 movement contract](n05-movement-traversal.md#proposed-movement-contract) · [Player learning](../../learning/player-navigation-learning.md#work-sequence)

**Planning only.** Current behavior comes from source inspection. The contracts, tests, budgets, and experiments below are proposals. N1–N5 describe prerequisites for final integration. No runtime changes or player data collection are part of this document.

## Outcome

A server is processing a wave of route requests while observing human players. A zombie changes targets, a player disconnects, and the first completion callback reloads the map. Only results still valid for their intended recipients may be delivered. Old observations cannot become evidence about the new map or the next player in a reused slot. A slow disk or a large burst of samples cannot consume the queue space reserved for gameplay.

N6 owns admission, scheduling, lifetime, cancellation, result delivery, and the shared navigation service. N1 supplies coherent snapshots. N3 supplies immutable geometry and directed identities. N4 owns isolated searches and frozen costs. N5 supplies movement constraints. N7 adds live obstacle invalidation. N10 decides how approved evidence affects guidance. NPC Core chooses goals and urgency. A test consumer can exercise all N6 contracts before NPCs exist.

## Current behavior to reproduce

| Source | Observation and consequence |
| --- | --- |
| [Async records and queues](../../../src/nav/async_pathfinder.h#L12) | The request carries a task ID, endpoints, and flags. The result carries a task ID, handle, length, and success. Neither stores consumer identity or generation. One thread serves a FIFO queue and a completed vector without explicit capacity limits. |
| [Submission and worker](../../../src/nav/async_pathfinder.cpp#L72) | The worker reads the generation when popping a request. It reads global NAV and BSP data under a job mutex and inserts successful paths into the global handle table before main-thread delivery. |
| [Drain and publication](../../../src/nav/async_pathfinder.cpp#L56) | `ClearAndDrain` advances the generation, clears pending work, waits for the job mutex, and clears results. The worker's final generation check precedes the result lock. An old result can pass the check, pause, and be inserted after the drain. |
| [Completion pump](../../../src/nav/async_pathfinder.cpp#L147) | `ProcessCompleted` swaps out the entire batch. It releases the result lock before calling Pawn, but a reload inside the first callback cannot clear the remaining local entries. No per-result generation check or delivery budget exists. |
| [Search state](../../../src/nav/nav_path.cpp#L100) | A global mutex protects parent pointers, costs, and markers written on shared areas. Adding workers without N4 isolation would still serialize search. |
| [Module callbacks](../../../src/amxx/amxx_api.cpp#L12) and [configuration](../../../src/moduleconfig.h#L31) | Attach registers forwards and starts the worker. Plugin lifecycle callbacks clear handles. Detach joins the worker. Frame and server hooks are conditional on Metamod. The current module configuration declares AMXX callbacks only. |
| [NAV replacement](../../../src/amxx/amxx_nav_natives.cpp#L60) and [BSP replacement](../../../src/amxx/amxx_bsp_natives.cpp#L70) | Both drain before loading. NAV replacement clears handles. BSP replacement can rebuild ladder objects without equivalent path invalidation. [Segments](../../../src/nav/nav_types.h#L150) can hold raw area and ladder pointers. |
| [Demo plugin](../../../scripting/navmesh_test.sma#L68) and [public API](../../../scripting/include/navmesh.inc#L891) | The demo polls every frame, tracks only task IDs below 256, and destroys successful paths even when it has no tracked player. Multiple plugins listening to the global forward can therefore interfere with ownership. |

## Proposed request contract

### Identity and ownership

Keep a submission ticket separate from a published path handle. An accepted request captures all the following before it becomes visible to a worker.

| Identity | Required rule |
| --- | --- |
| Consumer and lifetime | Distinguish Pawn plugin instances, native service clients, and internal jobs. A reused plugin address or entity index alone cannot establish ownership. |
| Request and intent | Unique ticket plus an optional owner-scoped agent generation and order revision. Only explicitly replaceable requests may supersede earlier work. |
| Map and graph | World generation, topology revision, and immutable snapshot ownership. Equal file fingerprints after a map change do not revive an old request. |
| Movement and costs | Capture the N5 profile, controller and physics revisions, N4 cost policy, and learning mode. Reject incompatible hard changes. Never mix soft cost revisions within a search. |
| Scheduling | Work class, monotonic submission time, optional deadline, cancellation state, and estimated memory charge |

Use positive, collision-checked identifiers at the Pawn boundary. Reserve zero for rejection or no handle. Define exhaustion and wrap behavior before allocating IDs. Do not reuse a live ID or silently bind a stale ticket to a later consumer.

### State and delivery

| State or outcome | Contract |
| --- | --- |
| Rejected | Invalid input, missing service, or no capacity. No ticket, callback, or allocation retained. A detailed API distinguishes retryable busy from invalid input. |
| Queued → running | Accepted once. The worker owns private search state and a read-only snapshot. |
| Ready | A bounded completion record owns its result. No public path handle exists yet. |
| Delivered | Main thread validates liveness, publishes a handle only for an eligible result, and delivers once. An accepted current-world legacy failure gets one failure forward with zero path ID and length. |
| Cancelled, superseded, expired, or stale | Release owned data once. Report a terminal reason to a still-live detailed consumer. Suppress retired-world and unloaded-owner callbacks. Never label cancellation as unreachable. |
| Released | Destroying a published handle retires that result. Repeated release or late cancellation cannot affect another path. |

Keep the existing Pawn submission and forward signatures. Legacy accepted requests are independent and must not be silently coalesced. Reserve explicit cancellation, deadlines, and supersession for a detailed contract. If an internal limit ends a legacy request while its owner and world remain active, deliver one failure notification. After delivery, cancellation cannot retract a handle already handed to the caller.

## Player learning contract

Separate live routing from [L1 capture, L3 aggregation, and L5 storage](../../learning/player-navigation-learning.md#work-sequence). Observation must work without NPC Core. Validate N6 with synthetic samples before enabling any server collection.

| Stage | Proposed execution and overload policy |
| --- | --- |
| Capture | On the main thread copy only necessary movement values, simulation time, temporary session generation, sequence number, movement context, and map identity. No worker receives a live edict or Pawn address. |
| Buffer | Bound samples per session and total bytes. Preserve takeoff, landing, and posture changes preferentially. Drop routine samples first. If continuity is lost, mark a gap and discard the incomplete transition. |
| Match | Run [N3 matching](n03-nav-geometry-connectivity.md#player-learning-contract) against a compatible snapshot. Preserve per-session ordering across batches. Reject duplicates and stale revisions. Emit aggregate evidence and discard temporary histories. |
| Aggregate | Keep compatible directed crossings and timing summaries separate by movement rules and observation version. Missing observations, cancellations, and interrupted jumps are not failed traversals. Never learn from NPCs following the current policy. |
| Shadow | Run only with spare capacity. Share the original query inputs and compare against a separately frozen policy. Never allocate a gameplay handle, emit a second forward, or delay baseline delivery. |
| Persist | Queue immutable aggregate batches with unique batch IDs and original source fingerprints. Use bounded background file work. Report backlog, errors, and loss. No synchronous disk or network dependency in the frame pump. |

On disconnect, stop capture and invalidate unfinished session work before slot reuse. On a map change, discard raw samples and incomplete transitions. A sealed aggregate may finish writing only under its original identity. Never merge an old-world completion into the current graph. Off mode stops new collection. Define reset as a generation change for learning data so late writes cannot restore deleted evidence. Keep persistent statistics separate from disposable preprocessing caches.

## Work sequence

### N6.1 — Establish lifecycle traces and deterministic race fixtures

**Relevant files:** [manager lifecycle](../../../src/nav/async_pathfinder.cpp#L22), [AMXX lifecycle](../../../src/amxx/amxx_api.cpp), [SDK hook tables](../../../sdk/amxmodx/public/sdk/amxxmodule.cpp#L418).

1. Record actual attach, plugin load, map setup, submission, completion pump, plugin unload, deactivation, and detach order on both target builds. Verify how forward registration failure is represented and whether ID zero is valid. Current dispatch tests for IDs greater than zero.
2. Plan a test harness with a controllable clock, a fake consumer, and barriers before dequeue, during search, before completion insertion, after extraction, and inside the first callback. Force orderings without relying on sleeps.
3. Reproduce the final-check race by pausing an old worker after its generation comparison, draining, then resuming publication. Separately place two ready results in one batch and reload from the first callback.
4. Record accepted and rejected counts, queue wait, running time, dispatch delay, active handles, retained snapshots, and memory. Run more than 255 requests using independent tracking so the demo's array limit cannot hide errors.

**Exit check:** Both races have reproducible schedules and expected outcomes. A baseline report distinguishes work never pumped, late delivery, failed computation, and missing consumer tracking.

### N6.2 — Introduce bounded admission and consumer identities

**Relevant files:** [request records](../../../src/nav/async_pathfinder.h), [Pawn submission](../../../src/amxx/amxx_nav_natives.cpp#L543), [N4 results](n04-pathfinding-smoothing.md#proposed-route-contract).

- Admit each ticket against one coherent snapshot while the service is accepting work. Validate endpoints, flags, owner, and profile before consuming capacity. Stamp the generation at submission.
- Bound pending jobs, in-flight scratch memory, completion bytes, live handles, and retained map snapshots. Reserve delivery capacity for accepted requests or define a bounded failure record. Never let a worker block shutdown waiting for the main thread to free a completion slot.
- Separate quotas for gameplay, learning, shadow comparisons, and maintenance. Limit individual producers so one plugin cannot monopolize shared capacity. Test rejection and recovery without exhausting the live server.
- For explicitly replaceable pursuit requests, retain the newest destination for an owner and agent generation. Compare the order revision again at delivery. Keep ordinary independent requests intact even if coordinates match.

**Exit check:** Filling a queue produces an observable rejection without a leaked ticket. A saturated learner cannot consume reserved gameplay capacity. A new order for one agent cannot cancel another owner's request.

### N6.3 — Isolate workers and make cancellation cooperative

**Relevant files:** [worker loop](../../../src/nav/async_pathfinder.cpp#L91), [A* implementation](../../../src/nav/nav_path.cpp#L88), [N4 work sequence](n04-pathfinding-smoothing.md#work-sequence).

1. Keep a single worker until N4's private search state and immutable map lifetime are proven. Separate computation from AMXX globals, callback functions, and the path handle table.
2. Have workers produce owned route data plus identity, outcome, and timings. Copy stable IDs and action data or retain a bounded snapshot reference until conversion. Do not return pointers into retired areas or ladders.
3. Check cancellation at bounded intervals during expansion, reconstruction, smoothing, and large learning batches. Remove queued jobs promptly. A late result from cancelled running work must still fail publication.
4. Make completion insertion and generation validation one synchronized decision. Recheck on the main thread before delivery. Keep worker failure, allocation failure, cancellation, and no-route outcomes distinct.
5. Document synchronization order. Do not hold a queue lock while searching, waiting for workers, invoking external code, or joining threads. Ensure a worker exception cannot strand an accepted ticket.

**Exit check:** Cancellation before start, during search, after computation, and immediately before delivery has one terminal outcome. Two concurrent profile searches cannot overwrite each other's state. Workers never enter engine or Pawn code.

### N6.4 — Schedule work within server budgets

**Relevant documents:** [performance experiments](../modern-techniques.md#server-performance-and-evaluation), [N5 action commitments](n05-movement-traversal.md#proposed-movement-contract).

- Prioritize immediate recovery and invalidated routes, then active pursuit, ordinary refreshes, and background work. Age waiting jobs and rotate consumers within a class. Set a maximum urgency that callers may request.
- Use a monotonic clock for deadlines and frame budgets. Keep simulation timestamps for movement evidence. Recheck costs before admitting another expensive item. Count callbacks and elapsed time because one Pawn listener can consume a whole frame budget.
- Begin with one worker and a bounded FIFO reference. Compare priority scheduling, then one versus two workers under identical replays. Treat the earlier 1 ms pump, 16 deliveries, and 256 pending requests as experimental settings only. Measure 32-bit memory use and peak retained snapshots.
- Under pressure, defer shadow work, reduce routine sampling, and shed optional analysis before rejecting additional gameplay. Track oldest wait per class, overload duration, dropped work, and recovery. Avoid a burst of deferred callbacks after a stall.

**Exit check:** Continuous pursuit cannot indefinitely starve accepted ordinary requests. Under simulated slow consumers, queue sizes remain bounded, urgent work retains capacity, and a pump overrun is visible in the report.

### N6.5 — Publish handles and deliver callbacks safely

**Relevant files:** [completion pump](../../../src/nav/async_pathfinder.cpp#L147), [forward dispatch](../../../src/amxx/amxx_api.cpp#L65), [demo handler](../../../scripting/navmesh_test.sma#L87), [handle operations](../../../src/amxx/amxx_nav_natives.cpp#L696).

1. Use the Metamod frame hook as the automatic main-thread delivery owner. Route legacy `nav_process_async` through the same guarded queue and budget. Treat missing automatic delivery as a failed live integration check.
2. Guard against recursive polling. Multiple callers in one frame share the same delivery budget. Defer new work submitted by a listener to a later pump. Never dispatch with a service or path lock held.
3. Before each ticket, revalidate world, graph, consumer, order, and cancellation. Publish the handle immediately before notification. If the first callback reloads the map, drop remaining obsolete records, including those already moved to a local batch.
4. Test the global Pawn forward with two listeners, including one that destroys a path inside the callback. Verify how AMXX identifies a live owner. Define a safe opt-in owner-specific delivery path if global forwarding cannot isolate listeners. Document legacy sharing semantics and guard the demo against destroying untracked work.
5. Keep native consumers and learning jobs outside the legacy global path table. Limit `nav_path_clear_all` to published legacy Pawn handles. Preserve owner-scoped Pawn results. Treat queued-ticket cancellation as a separate operation. Reclaim abandoned data on owner loss or failed delivery.

**Exit check:** Polling twice, polling recursively, destroying a result in its callback, or clearing Pawn paths cannot duplicate delivery, deadlock the service, or invalidate a native consumer's route.

### N6.6 — Coordinate replacement, unload, and shutdown

**Relevant files:** [N1 publication plan](n01-loading-validation.md#work-sequence), [NAV natives](../../../src/amxx/amxx_nav_natives.cpp#L43), [BSP natives](../../../src/amxx/amxx_bsp_natives.cpp#L49), [module configuration](../../../src/moduleconfig.h#L31).

| Event | Required behavior |
| --- | --- |
| Failed same-world replacement | Retain the validated world, active handles, pending work, and learning continuity. Discard staged data only. |
| Successful BSP or NAV replacement | Pause admission, advance the relevant revision, retire affected paths and jobs, rebuild dependencies, publish, then notify. Include BSP-only ladder replacement. |
| Actual world change | Stop old-world access immediately even if loading the next map fails. Break all observation sequences. |
| Policy revoked | Reject pending recommendations and cached preferences. Preserve committed physical effects through the next safe decision. |
| Soft cost revision | Finish under the frozen request policy where permitted. Label the old result accurately. Never mix policies. |
| New hard restriction or revoked action | Reject affected routes before publication. Revalidate any still-active consumer path before reuse. |
| Player disconnect or slot reuse | Cancel only work explicitly bound to that session. Do not infer player ownership from an arbitrary Pawn task ID. |
| Consumer unload | Stop admission for that lifetime, detach callbacks, cancel its tickets, and release its handles. Verify individual unload support separately from global plugin shutdown. |
| Module detach | Close admission, signal cancellation, wake all waiters, finish or discard bounded persistence work, join every worker, then release storage and invalidate service access. |

Test repeated initialization and shutdown, including an idle worker entering its wait during shutdown. Coordinate stop predicates and notification so a wake-up cannot be missed. A time limit on optional disk work cannot justify leaving a thread executing unloaded module code.

**Exit check:** Repeated load, unload, failed reload, and shutdown sequences return owned allocations to baseline. A blocked completion queue cannot prevent shutdown. No callback targets an unloaded consumer.

### N6.7 — Prove learning isolation under load

**Relevant documents:** [player learning modes](../../learning/player-navigation-learning.md#operating-modes), [N3 matching states](n03-nav-geometry-connectivity.md#player-learning-contract), [N4 learned costs](n04-pathfinding-smoothing.md#player-learning-cost-contract).

- Replay the same timed path workload in off, observe, shadow, and apply modes. Use synthetic session histories with overlapping slots, missing samples, disconnects, and airborne transitions. Compare routing decisions on identical snapshots separately from timing effects.
- Saturate the observation buffer between a takeoff and landing. Verify that loss is counted and creates no inferred jump, failed crossing, or negative training evidence. Deliver batches out of order and replay a duplicate aggregate.
- Force slow storage, a failed write, a map replacement during matching, and a learning reset during persistence. Verify idempotent batch handling and prevent old results from repopulating reset data.
- Capture aggregate drop counts by reason, high-water marks, oldest pending batch, shadow requests skipped, and the change in gameplay latency relative to off mode. Keep identifiers and raw histories out of operational reports.

**Exit check:** Observe and shadow preserve baseline route decisions on identical inputs. Only apply can change ranking through approved evidence. Learning overload produces visible sample loss without unbounded memory, stale evidence, or duplicate gameplay notifications.

### N6.8 — Verify shared access and choose release settings

**Relevant files:** [AMXX SDK](../../../sdk/amxmodx/public/sdk/amxxmodule.h), [NPC service requirements](../../npc/phases/01-navigation.md#work-sequence), [Pawn declarations](../../../scripting/include/navmesh.inc#L888).

1. Start the combined runtime with NPC simulation disabled, then test with an internal NPC consumer. Verify readiness, owner removal, repeated attachment notifications and shutdown while both host interfaces are present.
2. Define the internal C++ service for readiness, generation, query, submit, cancel, result access and release. Keep ownership explicit. At the Pawn boundary, return the required size for a short output buffer without consuming the result.
3. Compare legacy Pawn, synchronous core, async, and native-consumer results under identical map, profile, and policy revisions. Exercise simultaneous clients, invalid identifiers, wraparound near the maximum Pawn ID, and delivery after plugin replacement.
4. Run Windows x86 and Linux i386 replays at 1, 8, 16, 32, and 64 simulated consumers. Record throughput, median and p95 request latency, p95 and p99 frame time, cancellation latency, peak memory, active handles, and shutdown time. Publish measured budgets and scaling limits before choosing worker defaults.

**Exit check:** A test consumer and the Pawn demo share one navigation service without sharing ticket ownership. Removing either leaves the other functional. Worker scaling is justified by measured gains or the single-worker baseline remains the default.

## Acceptance matrix

| Forced condition | Required observation |
| --- | --- |
| Old worker paused before completion insertion | Reload retires its result even if computation already succeeded. |
| First callback reloads a two-result batch | The second old-world callback never fires. |
| Rejected same-world reload | Existing valid tickets and handles remain usable. |
| BSP-only replacement with a ladder route | No retired ladder reference survives. |
| Repeated or recursive manual pumping | One delivery per ticket and one shared frame budget. |
| No polling or slow listener | Completion memory is bounded and delivery lag is observable. |
| Cancellation in queued, running, and ready states | One terminal reason, no orphaned handle. |
| Replacement pursuit order | Only the newest eligible order controls the agent. Independent Pawn tasks survive. |
| Two plugins and one native consumer | A Pawn clear or unrelated callback cannot consume native results. |
| Owner unload and ID reuse | No old notification reaches a replacement consumer. |
| More than 255 tasks and near-wrap IDs | Tracking remains correct without relying on the demo's fixed array. |
| Dropped takeoff, slot reuse, or reordered samples | No false edge evidence or accidental session join. |
| Shadow queue saturated | No second gameplay callback or displacement of reserved gameplay capacity. |
| Slow writer or reset during persistence | No disk wait in the frame pump or resurrection of retired evidence. |
| Shutdown during wait, search, or full completion queue | All workers exit and owned memory is released before detach. |

## Shared budget and ownership tests

Use the [frame order](../../runtime/simulation-scheduling.md#frame-order) and [request ownership rules](../../architecture/system-ownership.md#requests-and-callbacks). Force a queue-full rejection for one plugin while another still has quota. Hold one stale snapshot across repeated reload attempts and verify bounded resident bytes. Trigger recursive polling, owner unload and a callback failure while a second result is ready. Record oldest wait and cancellation latency, and prove the next consumer receives its own terminal outcome.

## Cost, retirement and revocation

Schedule by estimated work and oldest wait within workload classes using [admission limits](../../runtime/resource-admission.md#scheduling-under-load). Test a disconnected expensive job among short queries, learning saturation and repeated reloads with pinned worlds. Count canceled CPU and retained memory to actual release. On deadline overrun stop admission, request cooperative cancellation and retain worker-owned data until safe join. Never unload executing worker code.

At each request state inject consumer loss, policy withdrawal and result disposal independently. Fence withdrawn policies before delivery even if geometry remains legal. Treat [one legacy broadcast](../../runtime/runtime-transactions.md#delivery-boundaries) as the revalidation unit. No unbounded synchronous rescue search may run on the frame thread.

## N6 completion checklist

- [ ] Worker starvation, cancellation cost, retained memory and late deliveries are measured under combined load.
- [ ] Deterministic fixtures reproduce the current races and verify the proposed ordering guarantees.
- [ ] All accepted tickets have one terminal outcome. Query, completion, snapshot, handle, and learning memory have explicit limits.
- [ ] Main-thread publication survives reentry, callback-triggered reload, cancellation, stalled polling, and consumer removal.
- [ ] Startup, combined runtime startup, individual consumer loss, world change, and shutdown have verified paths on both platforms.
- [ ] Synthetic learning replays demonstrate sample-gap handling, isolation, bounded persistence, and rollback without observing real players.
- [ ] Pawn signatures remain compatible. The shared service documents ticket ownership, copying, cancellation, and cleanup.
- [ ] N7 receives a hard-invalidation contract. N10 receives isolated learning and shadow budgets. NPC Core receives a tested service lifetime and request interface.

Start with the late completion insertion, callback-triggered reload, and lost takeoff sample. These cover the three boundaries where stale work could become a path, a notification, or incorrect learning evidence.

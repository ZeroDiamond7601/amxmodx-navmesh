# Runtime transactions and callback safety

[Identity and ownership](../architecture/system-ownership.md) · [Scheduler](simulation-scheduling.md) · [Admission](resource-admission.md) · [Combat authority](../npc/combat-integration.md)

**Design contract.** Main-thread services own gameplay mutations. A transaction records its world, round, optional wave, owner lifetime, target generation, operation identity, expected revisions and acquired resources. Workers return proposals only.

## Ordering and failure

1. Validate identities and prerequisites. Reserve all reversible resources and prepare a candidate privately.
2. Invoke only declared pre-decision listeners outside locks. Specify the permitted response, absent-owner default and cancellation point. Recheck every dependency after returning.
3. Commit through one authority. Mark an irreversible operation in progress before crossing a synchronous host callback so recursion cannot repeat it. Record actual effects, including vetoes and partial host outcomes.
4. Publish the completed state and emit read-only outcome events once. Queue conflicting nested mutations until the outer safe boundary. Bound recursion and outstanding event storage.
5. Before commitment unwind acquisitions in reverse order. After a host effect reconcile actual state and use an explicit recovery operation. Never retry an uncertain damage or reward call blindly.

World loss immediately fences access to host objects. Drop stale notifications, retain only safe copied values and perform permitted cleanup. Never keep an edict alive merely by retaining its index.

## Delivery boundaries

Treat a complete [legacy broadcast](../../src/amxx/amxx_api.cpp#L129) as one dispatch. Pin immutable result data through the outermost delivery. The module may not regain control between Pawn listeners. Accept conflicting reload, clear and destruction requests as deferred only where the API permits. For a synchronous operation that cannot honor that contract return its documented busy or failure result without mutation. Drain in stable request order and revalidate before the next delivery.

New calls deliver to one validated owner. Check owner generation, world, hard restrictions, policy revocation and order before dispatch and again before consuming the result. A paused plugin cannot accumulate an unbounded backlog. On retirement disallow new work, detach callbacks and release claims. Validate individual retirement support in [Phase 0](../npc/phases/00-feasibility.md).

**Trial.** A queues destruction during broadcast, B reads the same pinned result, C attempts nested polling and a reload is pending. Expect one broadcast, no recursive pump, deterministic mutation results and no stale next delivery. Repeat with actual world loss during A. Host-backed reads must then fail immediately.

## Actor operations

| Operation | Prepare and commit | Failure and reconciliation |
| --- | --- | --- |
| Spawn | Reserve capacity and private identity, allocate a non-client entity, bind serial, model, hull, placement and controller, register services, activate and then notify. | Inject failure after every acquisition. Remove only the matching entity, unwind service registrations and hold capacity for pending removal until confirmed. |
| Damage | Identify action, discharge, pellet or contact and victim lifetime. Apply mode vetoes and one verified health owner. Capture actual health and armor deltas. | Simultaneous contacts may both resolve, but only one crosses the death boundary. Reentry cannot repeat impact, infection or reward. |
| Removal | Fence new orders and callbacks, cancel future actions, release intent claims, retire physical occupancy on confirmed clearance and finish host removal. | Ignore reused serials. Track outstanding cleanup separately from living actors and corpses. |
| Conversion | Prepare replacement hull, model, support, faction, profile, inventory and capacity. Freeze conflicting orders. Publish the complete new revision and clear incompatible knowledge, claims, pending attacks and squad access together. | Failed preparation preserves the old valid actor. If an irreversible effect already occurred, suspend safely and reconcile using the mode's declared death or removal rule. |
| Reset | Close the relevant admission generation, resolve or cancel pending effects by declared scope, reconcile counters, then admit the next generation. | Old timers, messages and callbacks cannot affect new actors, even after index reuse. |

## Passage ownership

A lease grants an entry attempt. Occupancy records actual bodies. Clearance requires current sensor or hull evidence. Key the lease by world, resource, slot, owner lifetime and a fresh token for every grant. Reject a late release or renewal with an old token. Timeout, owner loss and death cancel intent only. Continue blocking occupied or uncertain capacity until clearance is verified.

Acquire coupled resources in stable order or back out tentative claims before waiting. Age waiters, reserve a safe yield point, bound retries and fall back to a safe stop or detour. Test a blocked ladder after expiry, opposite-direction queues, a player standing in the exit, a corpse on a stopped lift and stale release after regrant.

## Persistent effects and modes

Assign independent projectile identity with immutable originator attribution and explicit current authority. Declare behavior for shooter death, owner unload, faction change, round reset and world loss. Revalidate victims at impact. Use an explicit reset policy for delayed explosions and prevent duplicate credit.

A native round may contain multiple waves. Tag mode work with both generations. Wave reset retires only wave-scoped work. Native restart retires all descendant waves. Define precedence for lethal conversion, objective completion, simultaneous last-survivor loss and reset before enabling a mode. Test each ordering with an injected listener and reconcile scheduled, reserved, active, defeated, converted and removed counts.

# Simulation clock, frame budgets and scheduling

[N6 async work](../navigation/phases/n06-async-lifecycle.md) · [Horde measurements](../npc/phases/06-horde-performance.md) · [Ownership](../architecture/system-ownership.md)

## Scheduling boundaries

A frame opens one delivery and accounting window. A command sequence within it can have multiple [input boundaries](../npc/movement-simulation.md#ordered-command-timeline). Preserve command ordinal, button edges, impulse identity and action deadlines across steps. Record any debt discarded under the verified cap.

Charge jobs by estimated cost and actual work through cancellation. Apply [resource admission](resource-admission.md) before committing attacks. Use bounded urgency classes, maximum waits and explicit wake conditions. Physical occupancy survives expiry of an entry lease.

## Clock contract

The runtime tags work with world generation, round, server frame sequence and simulation time. Use engine time for action deadlines, knowledge expiry and passage leases. Use a monotonic elapsed clock for CPU budgets and queue measurements. Use persisted timestamps only for offline aging with a documented clock-change policy.

When simulation pauses, freeze physical advancement and gameplay deadlines. Continue bounded lifecycle and administrative work when the host permits. Reset the baseline on resume. A backward time jump or world change starts a fresh epoch and retires incompatible history. Record frame discontinuities explicitly.

Compare reference command durations with bounded substeps on Phase 0 fixtures. Freeze maximum step, catch-up count and allowable debt per verified build. Apply input edges and impulses once even when a command spans substeps. If the cap is exceeded, expire stale steering, record unserved time and reacquire live support. Do not issue a delayed volley or move directly through an unswept interval.

## Frame order

| Point | Responsibility |
| --- | --- |
| Capture | Collect verified hook inputs, actor lifetimes, movement variables and pending owner loss. Stamp the originating time. |
| Invalidate | Apply hard obstacle, identity, capability and world changes before consuming paths or claims. |
| Deliver | Recheck each eligible result against current revisions. Dispatch outside locks. Recheck after each scoped dispatch or complete legacy broadcast. Defer conflicting mutations through the [delivery boundary](runtime-transactions.md#delivery-boundaries). |
| Decide | Refresh sensory evidence and high-level intentions where due. Preserve the original age of deferred information. |
| Simulate | Consume current commands, integrate each elapsed interval once and resolve contacts at verified pre/post physics boundaries. |
| Commit | Advance due actions in stable order. Apply authoritative damage, cancellation and mode outcomes. Emit effects and post-commit events once. |
| Maintain | Expire entry permissions while retaining physical occupancy, retire entities, publish diagnostics and admit bounded background work. |

This is logical order. Map the stages to actual Metamod hooks in Phase 0. A synchronous game DLL decision executes inside its required callback. Record the result there and defer optional observers. A reentrant Pawn call cannot start another frame. Automatic and legacy polling consume the same completion allowance.

## Budget and overload

Derive available module time from the target frame duration less measured non-module cost and explicit headroom. Account once for engine callbacks and nested navigation calls. Record worker CPU, wait time and resident memory separately. Reserve time for lifecycle, collision, action deadlines and cleanup before scheduling optional work.

- Stagger scans by actor generation. Promote actors on contact, immediate interaction or new threats. Use different promotion and demotion thresholds. Bound the maximum time a distant actor can wait.
- Start with the [NPC cadence table](../npc/architecture.md#scheduling-and-performance). Apply per-owner and per-class queue limits. Reserve terminal delivery capacity on acceptance. Add aging to resist starvation.
- Shed shadow analysis, fine-grained diagnostics and low-priority observations first. Coalesce replaceable tactical work. Defer expensive searches with an explicit busy result. Slow new admissions if mandatory costs exceed budget.
- Treat deferred safety checks as unresolved. Wait at a verified stop. Keep collision, expiry and irreversible action accounting active across reduced simulation detail.
- Evaluate timing wheels, compact hot-state arrays, spatial hashing, buffer reuse and sleeping distant actors independently. Adopt only after comparing first-frame wake behavior, tail cost and memory with the baseline.

## Failure trials

Replay a pause during reload, a frame crossing attack and death deadlines, a blocked worker, a map replacement inside a callback and two plugins polling recursively. Record requested and served work, maximum age, dropped samples, deadline misses and recovery. After shutdown every worker must have exited before code or referenced state is released.

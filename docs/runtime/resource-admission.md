# Resource admission and overload behavior

[Scheduling](simulation-scheduling.md) · [Async NAV](../navigation/phases/n06-async-lifecycle.md) · [Hordes](../npc/phases/06-horde-performance.md) · [Release trials](../testing/testing-replay.md)

**Design contract.** The runtime scheduler accounts for shared costs once. Services estimate work and return unused reservations. Pawn can request a lower workload within the verified host limits. All numerical capacity claims await measurements.

## Independent limits

| Resource | Reserve before admission | Evidence and pressure response |
| --- | --- | --- |
| Engine entities | Existing map and plugin use, live bodies, pending removal, projectiles, corpses, attachments and safety headroom | Count outstanding removals until confirmed. Reduce optional effects and defer spawns. |
| Per-client delivery | Nearby visible entities, attachments, pose changes, cues and competing traffic | Measure actual delivery and recovery by observer. Restrict concentration or population before required bodies disappear. |
| Prediction | Potential nearby collision candidates including brush entities and players | Compare client corrections and authoritative hull contacts. Gate density even when bandwidth is available. |
| Assets | Unique models, sounds and other required precaches during the legal window | Verify before enabling a profile. Use only verified cosmetic substitutions. |
| Main thread | Required callbacks, motion, live safety checks, deadlines and cleanup with measured headroom | Defer optional work first. Stop new admissions when obligations cannot fit. |
| Workers | Estimated expansions, traces, queue age, scratch memory and cancellation overhead | Limit background shares and concurrent expensive jobs. Reject explicitly when saturated. |
| Memory | Active world, pinned retired versions, staged files, decode scratch, fields, jobs, replay and allocator headroom | Measure peak address-space use on 32-bit targets. Reject replacement before retiring usable data. |

For each dimension compare current commitments plus the incremental request and safety reserve against its measured limit. Use the most constrained applicable observer. Account for bursts such as death and immediate replacement. When two independent estimates share a resource, reconcile them in one ledger. Record the limiting dimension and retry condition.

## Admission lifecycle

1. Quote a conservative upper bound for the requested profile, action or batch. Include future obligations that survive this frame. Unknown required cost makes that feature ineligible until bounded.
2. Reserve all required dimensions together. Recheck host state immediately before commit. Abort and return reservations in reverse acquisition order on failure.
3. Convert successful reservations to live usage. Release each component only when its actual lifetime ends. Never hold a scheduler lock across an engine or Pawn callback.
4. Compare estimates with actual peaks. Use measured error to revise future limits between test runs. Apply hysteresis before restoring a higher load to avoid oscillation.

## Committed work

Before committing an NPC discharge, budget all pellets, bounded penetration contacts, damage callbacks, effects required for gameplay and any persistent projectile lifetime. If unavailable, defer before consuming ammo or starting a false firing cue. Once accepted, finish the ruleset-defined resolution even if optional work must stop. Unknown surfaces use a verified conservative stopping rule. A trace quota cannot silently remove the last pellet.

Player-originated host damage follows its verified synchronous path. Keep reserve for it. If actual mandatory cost exceeds estimates, record the overrun, suspend new optional admissions and lower future load. Never retroactively cancel accepted contacts to meet a frame target. See [transaction ownership](runtime-transactions.md).

## Scheduling under load

Estimate CPU work from query class, graph size, prior expansions, trace count and profile. Split service across classes with age-based promotion and bounded slices where safe. Keep learning and generation from occupying all workers. Count abandoned work until workers actually stop. A saturated queue returns a bounded rejection or retry outcome. Permit synchronous fallback only for explicitly bounded operations with main-thread capacity.

Prioritize time to contact, current actions, visibility, audibility, nearby blockers and traversal danger. Stagger distant thinking and field maintenance. Define wake triggers and maximum individual delay per class before running benchmarks. Never reduce contact safety, identity checks or committed deadlines. Report worst wait by actor alongside frame percentiles.

## Concentrated room trial

The bundled [packet constant](../../sdk/amxmodx/public/engine_strucs.h#L23) and [movement array size](../../sdk/hlsdk/pm_shared/pm_defs.h#L25) are test clues. They do not establish a safe NPC population.

- Run the same population dispersed and concentrated in one visible room. Include normal map entities, another plugin, overlapping bodies, moving doors, weapon effects and a death burst.
- Compare nearby, distant and newly arriving clients. Record server intent, actually received identities and poses, contact corrections, missing attack cues, bytes, frame time and recovery after leaving view.
- Force each capacity independently with controlled limits. A refused spawn leaves no identity or reserve behind. A cluster producing unseen attackers or prediction errors outside tolerance fails that workload.
- Certify the largest passing workload by host, map class, profile mix and density. Publish unknowns and the first failing case. Do not extrapolate a population from free edicts alone.

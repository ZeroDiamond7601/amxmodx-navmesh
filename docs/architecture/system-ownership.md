# Service ownership, actor identity and event ordering

[Layered architecture](layered-architecture.md) · [Scheduler](../runtime/simulation-scheduling.md) · [Combat](../npc/combat-integration.md)

The combined runtime creates services once and shuts them down after their last dependent operation. Each mutation has one authority even when multiple hooks report it.

## Commit boundaries

The [transaction contract](../runtime/runtime-transactions.md) governs reentry, deferred mutation, token renewal, conversion and cleanup. One legacy broadcast is a single delivery unit. The scheduler owns capacity accounting, N7 owns entry leases and the adapter establishes actual occupancy. Wave-scoped authority ends independently of a native round.

Separate [observed information](../runtime/information-boundaries.md) from physical authority. Tag policy-dependent decisions with both the frozen revision and [revocation generation](../learning/evaluation.md#revision-and-revocation). A retained result is usable only while authorized.

## Authorities

| Resource | Writer | Readers and cleanup |
| --- | --- | --- |
| World and engine bindings | Runtime through the engine adapter | Every live access checks world, index, serial and pending removal. Clear before world reuse. |
| Map, graph and derived data | Navigation publication service | Workers pin immutable generations. Reclaim when outstanding reads end. |
| Dynamic restrictions and passage capacity | N7 registry | NPCs and authorized Pawn consumers request leases. Search only estimates availability. |
| Approach slots, squad and role assignments | NPC tactics | N10 generates candidates. Expire claims on lost membership, order change or death. |
| Motion and pose | NPC controller with the selected engine adapter | One integration per step. Phase 5 consumes the committed pose. |
| Health, damage and mode outcomes | Game DLL for players, NPC Core for NPCs, mode for scripted outcomes | One adapter reconciles damage. One authority resolves each objective. |
| Player evidence and policy | Learning Core | Read immutable compatible summaries. Reset dependencies by policy revision. |
| Consumer lifetime and permissions | AMXX binding layer for plugins, runtime for internal clients | Each consumer releases its own resources. No borrowed engine pointer survives a callback. |

## Actor references

Represent a player, fake-client bot, NPC, hostage or custom actor with kind, world generation and lifetime token. Resolve to a live binding on the main thread. A player adds connection generation. An NPC adds handle generation and edict serial. A mode-created actor adds owner lifetime. Treat world damage as an explicit attribution source.

Expose capability-checked operations for position, faction, health, damage, inventory and objective participation. Return unavailable for unsupported kinds. Keep player-index-only natives behind a checked player adapter. Slot-free NPCs always remain ordinary entities. Revalidate after every external call that can mutate ownership.

## NPC lifetime

| Transition | Commit rule |
| --- | --- |
| Reserved → Spawning → Active | Charge capacity before allocation. Bind verified entity and publish spawn once. On failure return to Reserved after accounting for pending frees. |
| Active ↔ Suspended | Suspend navigation orders on map-data replacement. Preserve valid physical identity. Revalidate before resuming. |
| Active or Suspended → Dying → Corpse | Claim lethal outcome once. Remove from living count, release orders and deliver death once. Corpse retention consumes entity capacity. |
| Any owned state → Removing → Released | Administrative cleanup bypasses kill rewards. Retire public access before deferred free. Advance generation before reuse. |

Frozen, invulnerable and slowed are timed modifiers. Keep them separate from lifecycle. A living suspended NPC still counts toward its wave. Report living, runnable and allocated counts separately. Reject implicit transfers on plugin unload. An explicit transfer needs both owners, a new ownership token and a documented disposition of outstanding orders.

## Requests and callbacks

Stamp work with consumer lifetime, world, graph, hard restrictions, profile revision, order or action identity and any relevant policy revision. Recheck hard dependencies before delivery and use. Soft changes can retain labeled results until the next safe refresh. Never recycle a live or still-reachable external identifier on wrap.

Keep legacy published Pawn paths, scoped Pawn results, internal NPC tickets and shadow work in distinct ownership domains. Legacy clear-all affects only the first category. Ticket cancellation is separate. A global broadcast cannot confer ownership of a scoped result. Use owner-specific delivery for new calls.

Validate a proposed action, ask any declared cancellable mode rule, revalidate dependencies, commit once, then emit read-only outcome events outside locks. Specify default behavior on absent or unloading listeners. Queue nested mutations until the current transaction reaches a safe point. On reset, discard stale events and release their references. Test removal during spawn, reload inside a route callback and two lethal contacts before the first death listener returns.

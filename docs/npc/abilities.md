# NPC abilities and temporary capabilities

[Profiles](architecture.md#profiles-and-capabilities) · [Traversal](../navigation/phases/n05-movement-traversal.md) · [Mode contracts](phases/09-grenades-objectives-game-modes.md)

## Capability and effect boundaries

Intersect each profile with [host support](../architecture/host-capabilities.md), certified movement, current equipment and mode permissions. Require [admission](../runtime/resource-admission.md) before committing multi-contact or persistent actions. Declare interruption and attribution after death, faction change and reset. Exercise an unavailable landing, failed conversion and delayed impact under [transaction rules](../runtime/runtime-transactions.md).

## Capability resolution

Define abilities by stable ID and revision. Compose the base body and equipment with profile permissions, verified controller support, active rules and temporary restrictions. A species label grants no implicit ability. A human, armed zombie and melee walker may share an action while choosing it differently.

| Definition | Required information |
| --- | --- |
| Eligibility | Actor state, faction, target type, required assets, movement mode, input source and controller support. |
| Timing | Preparation, commitment point, active duration, recovery, cooldown origin and clock. |
| Resources | Energy, ammo, consumables, capacity, reservation rules, refund policy and maximum concurrent effects. |
| Motion | Required hull, entry speed, path or trajectory, steering limits, landing region, legal cancellation and fallback. |
| Effects | Health authority, impulse, perception signal, animation, sound, mode outcome and attribution after owner loss. |
| Interaction | Exclusive action channels, priority, stacking limits, refresh rules and conflict resolution. |
| Cleanup | Death, infection, reset, disconnect, external removal, missing assets and late callbacks. |

## Action lifecycle

1. Check the requesting owner, capability revision and current physical eligibility. Return a reason for unavailable, cooling down, occupied, forbidden or unsupported actions.
2. Reserve required resources with expiry. During preparation, recheck the path and interrupt rules. Release uncommitted claims on cancellation.
3. At commitment consume resources once, mark the action ID and begin the effect. An interrupted committed leap still resolves physical landing. A released projectile keeps its original attribution.
4. During the active period, validate every scheduled pulse against lifetime and rules. Expiry removes only that effect's contribution. Recompute effective movement and damage modifiers from surviving sources.
5. End through completion or interruption and release leases. Honor the declared cooldown. Ignore duplicate trigger edges and stale completion notifications.

## Initial examples

| Ability | Specific checks |
| --- | --- |
| Leap or charge | Verify run-up, swept path, stopping space, landing and collision interruption. |
| Climb | Require an approved directed action, supported surface, dismount and capacity. |
| Rage or slow | Resolve movement caps and time limits. Revalidate any jump that depends on the speed change. |
| Shield, armor or knockback resistance | Apply in one damage transaction. Test overlapping protection and expiration order. |
| Regeneration | Bound ticks and maximum health. Cancel on death before any due heal can revive an actor. |
| Ranged ability or held weapon | Share Phase 5 and 7 aim, ammunition and effect accounting where applicable. |
| Infection or explosive death | Require explicit mode permission and one terminal outcome. Retain attribution through cleanup. |

## Navigation and Pawn integration

Advance the effective capability revision when a modifier changes traversal eligibility. Invalidate affected actions and shared fields. Purely cosmetic changes keep routes usable. If a temporary ability must last through a crossing, require sufficient remaining time for preparation, traversal and safe exit. Revalidate just before commitment.

Pawn can request a registered ability or cancel an interruptible action. NPC Core owns its per-step execution. Validate owner, handle and callback lifetime and expose rejection reasons. Start with a deterministic test ability. Test overlapping slows, freeze during a ladder climb, infection during wind-up, model change under a low ceiling, cancellation during callbacks and removal of the defining plugin. Disable unsupported actions independently.

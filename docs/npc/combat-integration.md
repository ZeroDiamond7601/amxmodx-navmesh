# NPC combat integration and latency

[Phase 5](phases/05-combat-damage-animation.md) · [Phase 7](phases/07-weapons-ranged-combat.md) · [Engine probes](phases/00-feasibility.md)

## Admission and irreversible effects

Reserve [complete attack work](../runtime/resource-admission.md#committed-work) before accepting an NPC discharge. Cover every pellet, penetration bound and mandatory callback. Preserve host-originated damage under overload. Use the [transaction sequence](../runtime/runtime-transactions.md#ordering-and-failure) to reconcile nested damage and interrupted effects. Reverse shooter processing order and verify every accepted discharge and attribution, including the last pellet and delayed impacts after owner loss.

## Damage ownership

| Source and victim | Proposed authority and evidence |
| --- | --- |
| Player hits NPC | Adapter captures actual weapon contact. NPC Core resolves authorized NPC health changes and reports attacker, inflictor and final hit group. |
| NPC hits player | Game DLL applies player health and armor through the verified adapter. Read back committed values and preserve supported plugin decisions. |
| NPC hits NPC | NPC Core owns both action and victim timeline. Verify faction, mode policy and current generations. |
| World, brush, trigger or fall hits NPC | Reconcile engine and movement reports by event. Admit only one fall, crush or hazard application per intended interval. |
| Grenade or delayed effect | Preserve release identity, mode rules and attribution independently of current entity index reuse. Give each pulse a distinct identity. |
| NPC hits breakable | Resolve through the supported world adapter. Refresh obstacle state after confirmed destruction. |

Record actual TraceAttack, TakeDamage, accumulated damage and death callback order on each target. Compare baseline, HamSandwich and ReAPI configurations where supported. Distinguish individual pellet contacts from an aggregated health transaction. One shot can legitimately hit multiple victims. Use action lifetime, discharge, contact ordinal and victim lifetime to correlate observations. An engine-originated hazard needs its own event identity.

### Commit order

Validate actor, weapon stage, aim freshness and target permissions. Resolve the nearest valid contact. Evaluate declared pre-damage rules once and recheck identity after a plugin call. Apply the selected authoritative health or infection outcome. Record actual health, armor, impulse, interruption and lethal transition. Publish post-commit events outside locks. Resolve simultaneous lethal events in documented server order. Queue unsafe nested mutations and suppress duplicate death credit.

Test invulnerability, damage resistance, armor, helmet, fall, explosion, burn ticks, knockback caps, friendly fire, cancellation, infection replacement and removal during a callback. Attribute mode rewards once using the committed outcome ID.

## Historical contact experiment

First record what the engine and game DLL already compensate for each actor class. Keep compensation capability-gated per build. Restrict the initial investigation to player-fired direct shots against supported NPC models. Preserve current-time behavior elsewhere until independently verified.

1. Capture a bounded ring of committed poses with server time, world, entity lifetime, discontinuity marker, hull, stance, model revision, sequence, frame, angles, blending and validated bone data where required. Measure bytes per actor and sampling cost.
2. Establish which server-observed command timing, interpolation and latency inputs are reliable. Derive a bounded evaluation time in the verified clock domain. Reject future, ambiguous or expired samples. Record whether the host has already compensated the contact.
3. Interpolate only across compatible continuous poses. Split history on teleport, model replacement, respawn, world change or reused identity. Evaluate historical geometry in isolated data. Keep the live entity and current simulation untouched.
4. Resolve intervening world and actor occlusion consistently. A door changing during the history window requires known historical obstruction state or a documented conservative fallback. Never use a historic body sample to bypass an intervening solid.
5. Resolve one result through the ordinary damage path. Revalidate current victim lifetime and eligibility before commitment. Record evaluation time, pose confidence and fallback reason. Disable compensation when the host would apply it twice.

Test 0, 25, 50, 100, 150 and 200 ms simulated latency. Record whether the harness parameter represents round-trip or one-way delay. Add jitter, packet loss, interpolation changes, cover transitions and two observers. Compare the visible pose, current trace and proposed historical trace against controlled references. Measure missed visible contacts, false hits through cover, memory and frame cost. Publish supported limits per build.

## Presentation and verification

Select locomotion from actual motion. Overlay aim, weapon, traversal and reaction sequences only on verified models. Death preempts pending action visuals. Use compatible full-body fallbacks and record disabled actions when required poses are absent. Tie ammo changes, hit timing, footsteps, blood, muzzle effects and sounds to committed events. Test sequence restarts, flinch, late visibility, attachment cleanup and corpse collision.

Keep a measured standard-weapon ruleset and separately versioned custom NPC definitions. Match the player reference for the former and the declared action contract for the latter. Validate deterministic ammo, health and event counts exactly. Compare randomized spread across repeated trials using [frozen criteria](../testing/testing-replay.md).

# Phase 9 — Grenades, objectives and game mode integration

Pawn owns scripted rules and wave outcomes. Native round control depends on verified host authority. The shared adapter verifies native objective events. NPC Core executes eligible tasks and AMXX routes one result to the live owner. [Layered architecture](../../architecture/layered-architecture.md)

[NPC roadmap](../architecture.md#development-roadmap) · [Phase 8](08-human-tactics-personalities.md) · [Player learning](../../learning/player-navigation-learning.md#work-sequence) · [Phase 10](10-compatibility-release.md)

**Planning only.** These optional capabilities extend the slot-free NPC controller. Validate each game DLL and plugin combination before advertising an objective as supported.

## Outcome

A Pawn game mode starts a survival wave, assigns human escorts and spawns zombies from allowed entry regions. A guard can use an approved grenade, a survivor can reach an extraction zone and a zombie can interrupt an interaction. Infection changes faction and cancels conflicting orders. The mode publishes one outcome and resets all owned state.

Provide additional scenarios for planting and defusing, hostage escort, area defense and custom objectives. Keep ordinary melee waves available when optional integrations are disabled.

## Current repository and phase handoffs

| Source | Consequence |
| --- | --- |
| [BSP entity queries](../../../src/bsp/bsp_file.h#L52) | Class names, targets and brush models identify possible objectives. Resolve runtime entities and rules before binding a task. |
| [Grenade declarations](../../../sdk/hlsdk/dlls/weapons.h#L25) and [engine traces](../../../sdk/hlsdk/engine/eiface.h#L140) | The SDK describes projectile creation and motion queries. Establish availability, ownership and callback behavior on actual server builds. |
| [N7 interactions](../../navigation/phases/n07-runtime-obstacles.md) and [N10 reinforcement queries](../../navigation/phases/n10-tactical-queries-shared-routes.md) | Consume conditional passage checks, approach points, arrival bounds and observer vetoes. |
| [Phase 5 outcomes](05-combat-damage-animation.md), [Phase 7 inventory](07-weapons-ranged-combat.md) and [Phase 8 squads](08-human-tactics-personalities.md) | Reuse damage ownership, resource transfer, role eligibility and task cancellation. |
| [NPC module boundaries](../architecture.md#module-boundaries) | The game mode owns objectives, infection, rewards, victory and wave rules. NPC Core owns execution and reports verified progress. |

## Proposed integration contract

| Record | Required state |
| --- | --- |
| Mode session | Plugin instance, map and round generation, enabled features, faction rules, participant limits and cleanup policy. |
| Objective | Stable mode-local ID, revision, type, owner, target entity or region, eligibility, required items, timing, capacity and authoritative completion source. |
| Interaction | Claim, actor generation, objective revision, start and expiry, progress owner, interruption rules and terminal outcome. |
| Projectile | Unique action, original owner and faction snapshot, inventory commitment, live entity identity, effect owner, fuse and cleanup policy. |
| Wave | Spawn budget, allowed entrances, live and pending counts, current stage, reinforcements, completion predicate and outcome ID. |

For each objective choose a verified game DLL integration, an explicitly plugin-defined simulation or unavailable status. A game DLL task completes only after the corresponding authoritative event. A scripted objective completes through its owning plugin. Document which mode controls scoring, client feedback and round termination. Keep player-only actions unavailable to ordinary entities until a compatible adapter is proven.

## Player learning contract

Use [server learning](../../learning/player-navigation-learning.md#work-sequence) and [Phase 8 guidance](08-human-tactics-personalities.md#player-learning-contract). Group observations by objective stage, remaining time band, movement rules, faction, map and mode revision.

- Compare historical arrival and evacuation times against feasible routes. Use observed delays to prioritize objectives or suggest earlier regrouping.
- Rank legal approach regions using prior traffic and interruption rates. Account for locked stages, inaccessible exits, team size and time remaining. Keep temporary barricades in the current obstacle snapshot.
- Evaluate optional ability choices from coarse attempts, cancellations, friendly interference and outcomes. Use synthetic game scenarios to verify projectile mechanics independently.
- Use aggregate wave completion, survival and congestion data for operator-reviewed pacing suggestions. Require explicit mode approval for rule changes. Keep current hidden player locations, resource grants, faction changes and win conditions outside learned authority.

Observe collects only. Shadow may score hypothetical tasks without reserving actors, spending items or issuing mode events. Apply adjusts approved priorities within fixed permissions. Reset restores default priorities and preserves committed objective outcomes.

## Work sequence

### 9.1 Discover map capabilities and declare authority

**Relevant files** — [BSP entities](../../../src/bsp/bsp_entity.h), [N7 runtime model](../../navigation/phases/n07-runtime-obstacles.md), [Phase 2 bindings](02-entity-lifecycle.md).

- Inventory authored zones, named targets, usable brushes and spawn regions. Bind them to runtime identities after activation. Handle missing, duplicated, moving and plugin-created targets.
- Prepare a compatibility table for each action with supported actor types, prerequisites, actual hook, progress source, success event and cancellation path. Test a human player and an ordinary NPC separately.
- Require an explicit supported mode before accepting an order. Give a failed binding a specific reason and an alternate role such as guarding or escorting a human participant.

**Exit check** — A map with an unusable player-only interaction reports the limitation. A plugin-defined objective still works on the same map without changing native round state.

### 9.2 Define an interruptible objective lifecycle

**Proposed files** — src/npc/coordination/ objective executor, NPC engine adapters and owner-scoped Pawn operations.

- Move a task through offered, claimed, approaching, interacting and awaiting confirmation. Record completion, cancellation, expiry or failure once. Keep interaction progress separate from time spent approaching.
- Validate reachable stance, live target, permissions, resources, timeout and objective revision at entry and final commitment. Reserve scarce resources during preparation. Document the exact consumption point.
- Resolve simultaneous claims deterministically. Reject stale confirmations. Handle plugin removal, owner death, displacement and delayed callbacks. Reconcile a committed result before allowing a retry.

**Exit check** — Two actors reach one interaction on the same frame. One receives the claim. A duplicated completion event cannot spend another item or issue a second reward.

### 9.3 Verify optional throwable physics and effects

**Relevant files** — [SDK projectile declarations](../../../sdk/hlsdk/dlls/weapons.h#L26), [Phase 7 equipment](07-weapons-ranged-combat.md).

- Establish controlled in-game reference trials for each supported throwable. Record release pose, game velocity, collision sequence, bounce behavior, fuse timing and effect events. Compare engine-managed and plugin-managed options for ownership and fidelity.
- Evaluate candidate trajectories against the current game geometry and predicted friendly occupancy. Reject obstructed releases, expired opportunities and uncertain effects near allies. Recheck before committing the throw.
- Transfer one item at the verified release point. Distinguish cancellation before release from a live projectile whose owner later dies. Preserve attribution without dereferencing a reused entity index.
- Route game damage through Phase 5, flash and smoke through verified Phase 4 sensory rules, and sound through one event source. Bound active effects and restore normal sensing at expiry.

**Exit check** — A blocked throw leaves inventory intact. A released projectile resolves at most once through its designated owner. Smoke affects observers only under the configured game rules.

### 9.4 Support plant, defuse and area-defense tasks

**Relevant files** — [Phase 8 role assignments](08-human-tactics-personalities.md), [N10 travel times](../../navigation/phases/n10-tactical-queries-shared-routes.md).

- For a supported game objective, verify possession, team, active zone, use posture, deadline and progress authority. Use game-provided durations and item rules. Keep scripted equivalents identified separately.
- Compare travel, setup and remaining interaction time against the round deadline. Select a legal fallback when an actor cannot finish. Assign nearby teammates to guard reachable approach lanes.
- Exercise interruption on movement, death, resource loss, target removal and round outcome. Resolve same-frame completion and expiry using the mode's documented ordering.
- For defense zones define occupancy criteria, capture progress, contested states and required hold time. Query live occupants and reconcile disconnects before scoring.

**Exit check** — An interrupted interaction cannot produce completion. An unauthorized NPC can guard an eligible player. Simultaneous timers yield one authoritative round outcome.

### 9.5 Add hostage, escort and extraction scenarios

**Relevant files** — [Phase 8 escort policies](08-human-tactics-personalities.md), [Phase 3 movement](03-movement-traversal.md).

- Model escort ownership, allowed followers, safe regions and transfer rules. Verify actual game hostage behavior before assigning native interactions. Use the plugin's NPC survivor contract for custom rescues.
- Plan using the slowest supported movement and compatible crossings. Check both leader and follower at ladders, doors and drops. Pause or reroute when separation exceeds the allowed band.
- Reassign after leader loss, validate extraction with the follower's actual position and account for partial evacuation. Avoid duplicate credit if the actor repeatedly crosses the boundary.

**Exit check** — A guard reaching the exit alone cannot claim a stranded survivor. A replacement escort can complete the same rescue once.

### 9.6 Coordinate waves, infection and faction changes

**Relevant files** — [reinforcement checks](../../navigation/phases/n10-tactical-queries-shared-routes.md), [Phase 5 death](05-combat-damage-animation.md), [Phase 6 budgets](06-horde-performance.md).

- Separate scheduled, reserved, active, defeated, converted and removed actors. Define which counts block wave completion. Cap retries for blocked spawn regions and surface an explicit exhausted-spawn outcome.
- Combine configured entry regions, time since clearing, travel bands, observer checks, live hull clearance and current entity headroom. Defer reinforcements when every location fails.
- Resolve infection as a mode decision at the Phase 5 damage boundary. Update faction, allowed inventory, claims, enemy memory, pending attacks and squad access together. Validate replacement model and hull before activation.
- Define outcomes for simultaneous conversion and lethal damage, the last survivor disconnecting and wave reset during a pending spawn. Close the prior wave generation before admitting its successor. A native round reset closes every descendant wave.

**Exit check** — A converted survivor immediately loses former squad intelligence. One conversion produces one outcome. Pending spawns cannot leak into the next round.

### 9.7 Expose scripted objectives and operator tools

**Proposed files** — scripting/include/npc.inc, optional example mode plugins and the NPC diagnostics layer.

- Specify registration, capability discovery, order submission, progress, cancellation, completion and owner cleanup. Include mode, objective and actor revisions in event payloads. Bound callback work and protect against recursive completion.
- Provide example scenarios for hold, reach, escort and interact tasks with custom eligibility. Demonstrate a melee-only mode with every optional feature disabled.
- Give operators a restricted view of current stage, claims, prerequisites, last rejection, pending actors and authoritative outcome. Keep concealed opponents and private team objectives out of ordinary client output.

**Exit check** — Two independent plugins can use identical local objective IDs without affecting each other. Removing one owner retires only its tasks and resources.

### 9.8 Replay mixed rounds and hand off to release testing

**Relevant files** — [learning evaluation](../../learning/player-navigation-learning.md), [release baseline](../../navigation/phases/n12-release-verification.md).

- Replay a survival wave with a blocked entrance, a failed throw, an escort interruption, infection and final extraction. Record the ordered ledger of inventory changes, claims, damage, conversions and outcomes.
- Compare learning modes with frozen rules and held-out rounds. Measure completion, cancellations, stalled tasks, illegal attempts, resource use and fairness. Disable individual options and repeat the basic wave.
- Test all player slots occupied, map rotation, mode reload, round restart and delayed projectile cleanup on both platforms. Review active resources and callback traces after each transition.

**Exit check** — Every task has one terminal disposition or belongs to the current active session. The baseline survives optional feature removal. Phase 10 receives a mode-by-mode support matrix.

### Worked scenario — Infection during extraction

A survivor enters an extraction zone with a guard, an active escort claim and a pending objective callback. A claw impact arrives near the extraction deadline. The mode declares whether conversion or extraction wins a tied timestamp and which transition is irreversible.

| Event sequence | Required disposition |
| --- | --- |
| Extraction committed before the hit | Preserve the credited rescue. Apply the documented post-extraction participation rule. |
| Conversion committed before extraction | Revoke the old eligibility and claims. Reject the old extraction confirmation by revision. |
| Both due on one frame | Use the declared ordering and record one outcome with its cause. Verify the result at different frame intervals. |
| Replacement hull cannot fit | Follow the mode's declared deferred or failed conversion policy. Keep faction, collision, inventory and scoring consistent. |
| Mode unload while waiting | Retire the session and invalidate its pending requests. An old callback cannot resolve a new session. |

Capture one chronological record containing round generation, actor lifetime, objective revision, attempted transition, prior state, resulting state, item deltas, faction, score delta and outcome ID. Compare the final count of survivors, converted actors, pending reinforcements and credited evacuations against the game-mode rules.

Replay with an outstanding projectile and an escort report in transit. The projectile follows the declared release-time attribution policy. The delayed report must still pass current membership checks. Reset immediately afterward to verify that references to the previous round are retired.

## Acceptance matrix

| Scenario | Required result |
| --- | --- |
| Unsupported player-only interaction | Explicit rejection and valid fallback role. |
| Competing task claims | One authorized owner. |
| Late confirmation after round reset | Old session ignored. |
| Cancel before projectile release | Inventory preserved. |
| Owner removed after release | Safe attribution and one effect. |
| Smoke expires during pursuit | Fresh perception check. |
| Progress interrupted by displacement | Mode-specific cancellation or reset. |
| Rescue leader exits alone | No follower credit. |
| All spawn regions visible | Spawn deferred. |
| Faction changes during attack | Obsolete hostile intent cancelled. |
| Last survivor converts at deadline | One ordered outcome. |
| Shadow objective choice | No claim, expenditure or score change. |
| Mode unloaded during a wave | Scoped cleanup without cross-plugin effects. |

## Actor and director contracts

Use [actor references](../../architecture/system-ownership.md#actor-references) for players, existing client bots, slot-free NPCs, hostages and plugin actors. Verify which operations each supports. Exercise a safe zone, timed survival, rescue, restricted entrance and boss wave with an interruptible [special ability](../abilities.md). Pawn owns pacing, reinforcement budget and difficulty bounds. Historical outcomes may inform a proposed adjustment between waves. Test that current hidden positions cannot alter ordinary pursuit and that a mode reset cancels pending changes.

## Round and conversion gates

Select a verified [round authority](../../architecture/host-capabilities.md#round-authority) before enabling the mode. Test multiple waves within one native round, empty opposition, timeout, forced restart and last survivor disconnect. Tag delayed tasks by round and wave independently.

Inject failure at each [conversion step](../../runtime/runtime-transactions.md#actor-operations). Verify one coherent faction, model, hull, health, inventory, movement profile, knowledge base, squad, claims and wave ledger. Test concurrent lethal contact, objective completion and pending projectile attribution.

## Phase 9 completion checklist

- [ ] No listener sees a partially converted actor and no old wave can award a new one credit.
- [ ] Supported game and scripted objectives declare one authority each.
- [ ] Throwable simulation and effects pass per-build reference checks.
- [ ] Objective interaction, interruption and scoring are reproducible.
- [ ] Escort, wave, conversion and reset scenarios release owned state.
- [ ] Learning preserves fixed rules, permissions and fairness.
- [ ] Phase 10 receives compatibility evidence and mixed-round fixtures.

**Start with 9.1.** Prove one ordinary entity can participate in a scripted hold task and establish the actual native interaction support before expanding the objective set.

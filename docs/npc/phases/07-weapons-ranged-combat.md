# Phase 7 — Expanded weapons and ranged combat

NPC Core owns weapon policy. The shared game DLL adapter executes supported operations and reports committed state. AMXX validates plugin grants and returns capability errors for unavailable features. [Layered architecture](../../architecture/layered-architecture.md)

[NPC roadmap](../architecture.md#development-roadmap) · [Phase 6](06-horde-performance.md) · [Player learning](../../learning/player-navigation-learning.md#work-sequence) · [Phase 8](08-human-tactics-personalities.md)

**Planning only.** Phase 5 establishes the damage pipeline and reference rifle. Phase 7 expands that component after the Phase 6 workload is repeatable.

## Outcome

A human guard and an armed zombie carry the same rifle. The guard steps behind cover to reload. The zombie switches to claws as a player closes the gap. Identical weapon state and commands produce equivalent mechanics for both profiles. A melee walker continues to function when the entire ranged feature is disabled.

## Current repository and phase handoffs

| Source | Consequence |
| --- | --- |
| [SDK weapon definitions](../../../sdk/hlsdk/dlls/weapons.h#L206) and [attack methods](../../../sdk/hlsdk/dlls/weapons.h#L318) | Inspect deploy, ammo and reload conventions. Verify player-owner assumptions in the target game DLL before selecting a backend for ordinary NPCs. |
| [Phase 3 commands](03-movement-traversal.md#proposed-controller-contract) | Consume view, stance, movement and weapon selection once per command. Return the active speed cap and posture requirements. |
| [Phase 4 decisions](04-perception-intelligence-pursuit.md#proposed-decision-contract) | Use time-stamped aim and permitted target information. Phase 7 owns trigger discipline and weapon choice within the current order. |
| [Phase 5 combat](05-combat-damage-animation.md#proposed-combat-contract) | Extend the action timeline and preserve existing hit, armor, attribution and cleanup rules. |
| [N9 materials](../../navigation/phases/n09-visibility-surface-data.md) and [engine traces](../../../sdk/hlsdk/engine/eiface.h#L140) | Surface classifications inform game-specific penetration checks. Recheck changing brush state at discharge. |

## Proposed weapon contract

| Record | Required fields |
| --- | --- |
| Definition | Stable ID and revision, category, eligible capabilities, compatible ammo pool, magazine or shell loading, supported modes, movement limits, asset mappings and reference ruleset. |
| Instance | Owner generation, equipped state, loaded ammunition, selected mode, readiness deadline, reload stage, accuracy recovery and recoil state. |
| Inventory | Bounded slots, shared reserve pools, current selection, pending switch, grant source and lifetime. |
| Fire request | Action and order IDs, original aim evidence, trigger edge or hold, requested mode, current pose and permitted target region. |
| Result | Accepted discharge, rejection or interruption, ammo delta, projectile or pellet outcomes, actual damage, effect IDs and next legal action time. |

Keep a single authoritative weapon state per instance. If a game DLL adapter owns ammunition or damage, read back its committed result. Otherwise use the validated NPC component. Define support per weapon and game build. Missing optional assets disable the affected entry with an operator-readable reason.

## Player learning contract

Use [Phase 5 learning](05-combat-damage-animation.md#player-learning-contract) and [server evidence controls](../../learning/player-navigation-learning.md#operating-modes). Keep weapon revision, rules, distance band, stance, movement and available alternatives in each comparison.

| Evidence | Candidate policy | Bias check |
| --- | --- | --- |
| Trigger hold and pause distributions | Choose when to release or resume fire. | Include misses, forced stops and interrupted engagements. |
| Weapon switches by distance | Rank a legal secondary weapon or melee transition. | Count only weapons actually available at the decision. |
| Reload opportunities | Prefer a safer time or relocate before reloading. | Distinguish empty magazines from discretionary reloads. |
| Engagement outcomes near cover | Evaluate whether to hold a lane or move. | Exclude observations with missing sight or unverified material data. |

Cap contributions, hold out later rounds and retain a deterministic fallback. Observe logs aggregates. Shadow compares choices without spending ammo. Apply changes bounded choices only. Replaying identical commands must preserve firing cadence, damage, recoil, spread and penetration. Reset clears policy effects while keeping the current inventory.

## Work sequence

### 7.1 Establish the supported weapon matrix

**Relevant files** — [Phase 5 reference cases](05-combat-damage-animation.md), [SDK weapon interface](../../../sdk/hlsdk/dlls/weapons.h).

- Start with the validated knife and rifle. Add representative semi-automatic pistol, automatic weapon, shell-loaded shotgun and scoped rifle cases. Expand individual weapons only after documenting configuration and reference measurements.
- Record player behavior for equip, first shot, held trigger, secondary action, recovery, reload and switching. Include movement and stance changes and actual server modifiers.
- Map each behavior to engine callbacks or NPC simulation. Verify event ownership for shots against players and NPCs. Expose unsupported combinations before a profile can select them.

**Exit check** — Each enabled weapon has reference evidence, a single owner for each state change and a clear fallback for an unavailable feature.

### 7.2 Define inventory and equipment transitions

**Proposed files** — src/npc/weapons/ inventory and weapon definitions, configs/npc/weapons.ini and profile capability lists.

- Validate ammo pool IDs, capacity, legal modes, animation mappings and resource availability at load. Reject duplicate IDs and inconsistent combinations independently.
- Specify bounded grants, replacement, removal and optional pickups. Reserve a pickup before transferring ownership. Resolve two claimants deterministically and undo incomplete transfers.
- Account for loaded rounds and shared reserves during switching, disarming, infection and removal. Invalidate pending requests when an item is replaced. Keep a usable melee fallback where the profile permits it.

**Exit check** — Two weapons sharing reserve ammunition cannot duplicate it. Two NPCs attempting the same pickup yield one owner. Removing the equipped item during a callback leaves a valid selection.

### 7.3 Extend trigger, reload and secondary-action timing

**Relevant files** — [SDK attack methods](../../../sdk/hlsdk/dlls/weapons.h#L325), [Phase 5 actions](05-combat-damage-animation.md#action-and-damage-ownership).

- Distinguish press, hold and release. Test semi-automatic reset, automatic cadence and supported burst modes. Identify each discharge within the action and each pellet within a discharge.
- Model magazine transfer and individual shell insertion explicitly. Check interruption before and after each transfer. Validate reload completion, empty trigger, deploy delay and pending switches under irregular frame times.
- Where supported, add scoped states, alternate modes and their activation delays. Restore speed and field-of-view policy on holster, death and cancellation. Keep player HUD effects outside NPC simulation.

**Exit check** — Matched inputs produce the reference shot counts and ammo balances. Late updates never replay a cancelled burst or insert an extra shell.

### 7.4 Match aiming, recovery and shot distribution

**Relevant files** — [Phase 4 aim](04-perception-intelligence-pursuit.md), [Phase 3 movement](03-movement-traversal.md).

- Separate view tracking error, intended compensation, weapon recoil and random spread. Preserve command order so movement during a turn affects the correct shot.
- Measure stationary, crouched, strafing, airborne, landing and stop-to-fire cases. Test first-shot behavior, sustained discharge, short pauses and recovery after switching.
- Compare controlled shot patterns and variability across repeated trials. Use fixed seeds where supported and distribution comparisons elsewhere. Tune skill through reaction and correction limits. Retain physical weapon rules across difficulties.

**Exit check** — The same weapon and movement produce comparable distributions across eligible profiles. Increased skill cannot remove the weapon's inherent spread.

### 7.5 Resolve pellets, surface interactions and penetration

**Relevant files** — [N9 surface evidence](../../navigation/phases/n09-visibility-surface-data.md), [Phase 5 hit groups](05-combat-damage-animation.md).

- Resolve each game projectile along the committed view and weapon-defined offsets. Preserve the nearest world or actor contact. Track pellet identity and aggregate victim damage according to verified game rules.
- Compare direct and obstructed player shots on controlled game surfaces, including a thin brush, moving door, breakable and ambiguous seam. Gate penetration by verified weapon and surface support. Use the verified stop rule for unknown geometry. Defer before commitment when the complete discharge cannot be funded. Resolve every accepted pellet.
- Revalidate breakable state between distinct shots. Keep any permitted suppression policy tied to legitimate recent evidence. A penetration result cannot grant live vision behind cover.
- Exercise friendly-fire rules, multiple targets and death during grouped callbacks. Reuse the Phase 5 damage pipeline for every contact.

**Exit check** — The report explains each contact, stop reason and committed damage. Pellet grouping preserves ammo cost and kill attribution. Hidden positions never direct the aim controller.

### 7.6 Select weapons and decide when to fire

**Relevant files** — [N10 tactical positions](../../navigation/phases/n10-tactical-queries-shared-routes.md), [NPC profiles](../architecture.md#profiles-and-capabilities).

- Filter choices by capabilities, available ammunition, current commitments and mode rules. Score distance suitability, time to readiness, exposure, line of fire and switching cost. Require meaningful benefit before changing weapons.
- Choose between holding fire, a short burst, sustained fire, reload, reposition or melee. Test friendly crossings, lost sight, a target closing quickly and an empty magazine with an available sidearm.
- Send navigation a desired range and movement constraint. Let Phase 8 choose coordinated positions. Track stale decisions and recheck current firing conditions before each new discharge.

**Exit check** — At the same doorway a guard can move to reload while an armed zombie closes for melee. A profile hovering around a distance threshold avoids repeated switching.

### 7.7 Verify presentation, sound and operator control

**Proposed files** — src/npc/animation/, src/integration/engine/, scripting/include/npc.inc and the NPC test plugin.

- Bind muzzle, reload, pump, scope and holster cues to committed stages. Verify model attachment timing, fallback sequences and observer consistency across switches.
- Feed Phase 4 one hearing event per relevant sound. Distinguish dry fire, reload and a real discharge. Confirm effect suppression under load cannot change gameplay or duplicate sounds.
- Specify owner-scoped grant, remove, equip, reload and inspection operations. Include rejection reasons, slot, ammo pool, stage and action ID. Test callback-triggered removal and stale handles.

**Exit check** — Two observers see the correct weapon after interruption. One discharge produces the expected sounds and damage. Repeated administrative requests respect inventory ownership.

### 7.8 Replay policy choices and measure mixed waves

**Relevant files** — [Phase 6 workload](06-horde-performance.md), [learning evaluation](../../learning/player-navigation-learning.md#work-sequence).

- Compare melee-only waves, one armed profile and mixed squads at supported populations. Count trace work per shot, effect traffic, retained attachments and combat deadline misses.
- Replay learning modes on held-out encounters. Measure empty-weapon selections, switch frequency, reload interruptions and time spent exposed. Keep aim accuracy and mechanical parity results separate.
- Repeat full-slot, map rotation, wave cleanup and optional weapon disable tests. Deliver verified weapon capability and readiness queries to Phase 8.

**Exit check** — The melee baseline remains usable, mixed waves have measured costs and each enabled weapon passes its declared support matrix.

### Worked scenario — Reload interrupted by a close threat

A guard has a partially loaded rifle, reserve ammunition and a usable sidearm. A hostile approaches while the guard reloads. Repeat the same scenario with a zombie that can switch to claws. Use the actual weapon definition's transfer and readiness deadlines.

| Interruption point | Required observation |
| --- | --- |
| Before the transfer | Loaded and reserve counts match the pre-transfer state. Record whether the current stage permits switching. |
| At the transfer deadline | Resolve transfer and interruption in the order established by the player reference. Record both timestamps and the committed action ID. |
| After transfer but before ready | Preserve the transferred rounds. Respect the next legal action time for the chosen weapon. |
| After the switch | Retired reload callbacks cannot mutate the new item. A new trigger follows the selected item's deployment rules. |
| During removal | Release the instance and attachment once. Preserve attribution for shots already committed. |

For every ammo type, reconcile initial loaded and reserve rounds plus accepted grants with final loaded and reserve rounds, discharges and explicit removals or transfers. Count a shotgun shell once even when several pellets hit. Explain a discrepancy at the first state transition where the totals diverge.

Run each variant at regular and irregular frame intervals. Then repeat with a friendly entering the firing lane. Compare equipment choice, readiness and actual contact separately. A correctly selected weapon can still produce a blocked shot or a rejected trigger.

## Acceptance matrix

| Scenario | Required result |
| --- | --- |
| Missing optional model | Affected weapon disabled with a reason. |
| Shared ammo pools | No duplication on swap or removal. |
| Two pickup requests | Single committed owner. |
| Held semi-automatic trigger | Reference press behavior. |
| Reload interrupted at shell insertion | Exact ammo accounting. |
| Scope followed by death | Transient state released. |
| Recoil after movement and pause | Reference recovery envelope. |
| Several pellets hit one victim | Correct grouped damage and one lethal transition. |
| Breakable changes between shots | Current geometry applied. |
| Friendly crosses the firing lane | Policy and contact rules rechecked. |
| Shadow weapon choice | No ammo, view or claim changes. |
| Mixed wave reset | No stale events or attachments. |

## Ruleset separation

Version standard game references and custom weapon definitions independently. Validate weapon-dependent movement restrictions, recoil compensation, bounded suppression under mode rules and pickup or drop ownership. A custom ranged ability uses the [ability lifecycle](../abilities.md) and [contact resolver](../combat-integration.md). Keep reference rifle fixtures active when custom equipment is disabled.

## Discharge and persistent effect tests

Reserve [complete discharge capacity](../../runtime/resource-admission.md#committed-work) before commitment. Fire two shotguns in reversed order near saturation. Reconcile every accepted pellet and shell. Use independent random streams keyed by actor lifetime and action so cosmetic draws and worker order cannot change spread.

Test moving penetrable objects, friendly entry after aim, interrupted reload, platform motion and unsupported stance. Follow [persistent effect ownership](../../runtime/runtime-transactions.md#persistent-effects-and-modes) through shooter death, delayed explosion, faction change and reset.

## Phase 7 completion checklist

- [ ] Budget pressure cannot truncate an accepted discharge and delayed effects resolve or retire exactly once.
- [ ] Weapon support, assets and engine ownership are documented per build.
- [ ] Inventory, firing and interruption tests conserve ammunition.
- [ ] Aim, recoil, hit resolution and damage agree with measured references.
- [ ] Armed humans and zombies use one component with distinct policies.
- [ ] Learning, presentation and cleanup pass mixed-wave tests.
- [ ] Phase 8 receives weapon state, suitable ranges and legal action queries.

**Start with 7.1.** Compare the Phase 5 rifle with one semi-automatic pistol before extending the rest of the inventory.

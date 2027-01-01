# Phase 5 — Player-like combat, damage and animation

Use the [Phase 0](00-feasibility.md) damage traces to select one authority per hit direction. Route live game DLL calls through the shared adapter and dispatch committed outcomes through AMXX once. [Layered architecture](../../architecture/layered-architecture.md)

[NPC roadmap](../architecture.md#development-roadmap) · [Phase 2 entities](02-entity-lifecycle.md) · [Phase 3 movement](03-movement-traversal.md) · [Phase 4 pursuit](04-perception-intelligence-pursuit.md) · [Player learning](../../learning/player-navigation-learning.md#work-sequence)

**Planning only.** The interfaces, timings, compatibility checks and server trials below describe proposed work. Establish reference values on the target CS 1.6 game DLL.

## Outcome

With every player slot occupied, a walker chases a human, winds up a claw strike and misses when the player steps behind a door. On the next approach it lands one hit, reacts to return fire, dies and releases its position in the wave. Two observers see the same attack, flinch and death. The game mode can finish the wave and start another without leftover attacks or bodies.

Use a player-style knife and one optional rifle to measure combat parity. The claw uses its own profile. A melee-only walker can complete the wave without an inventory. An armed zombie and a human guard exercise the same rifle component. Phase 6 measures horde capacity. Phase 7 expands weapons, penetration, burst control and ranged tactics.

## Current repository and phase handoffs

| Source | Consequence for Phase 5 |
| --- | --- |
| [Module hooks](../../../src/moduleconfig.h#L31) and [AMXX lifecycle](../../../src/amxx/amxx_api.cpp#L65) | The current module registers navigation and BSP services. Prove combat callback access and actual event order for the combined module's NPC services on both server builds. |
| [Entity lifecycle](02-entity-lifecycle.md#proposed-ownership-and-state-contract) | Phase 2 establishes entity identity, trace contact and administrative removal. Extend it with damage eligibility, lethal transitions and corpse ownership. |
| [Movement contract](03-movement-traversal.md#proposed-controller-contract) | Consume stance, view, actual velocity, ground state and landing speed. Return weapon speed constraints and one external impulse per accepted contact. |
| [Decision contract](04-perception-intelligence-pursuit.md#proposed-decision-contract) | An attack request contains an action ID, order revision, aim and evidence time. Acknowledge it and recheck legality at execution. |
| [Engine trace result](../../../sdk/hlsdk/engine/eiface.h#L74) and [studio hitboxes](../../../sdk/hlsdk/engine/studio.h#L70) | A trace can report an entity and hit group. Verify which groups an ordinary entity actually exposes across poses and models. |
| [SDK damage callbacks](../../../sdk/hlsdk/dlls/cbase.h#L171) and [multi-damage declaration](../../../sdk/hlsdk/dlls/weapons.h#L388) | TraceAttack, TakeDamage and Killed describe different stages. Observe the target DLL's dispatch and aggregation before selecting one owner for each health change. |
| [Animation fields](../../../sdk/hlsdk/engine/progdefs.h#L117) and [studio sequences](../../../sdk/hlsdk/engine/studio.h#L174) | Verify playback, blending and event behavior on a non-client entity. Check the server pose against what remote clients see. |

## Proposed combat contract

| Record | Required state |
| --- | --- |
| Attack definition | Profile and revision, action type, allowed stances, range, arc, wind-up, impact or fire schedule, recovery, interruption rules, damage class and animation mapping. |
| Request | Attacker generation, map and order revision, action ID, optional target identity, sampled aim, evidence time, requested attack and weapon. |
| Active action | Accepted start time, current stage, next deadline, committed strike or shot ordinal, interruption reason and outcome. |
| Weapon | Equipped item, magazine, reserve, deploy and reload stages, next legal fire time, recoil and accuracy state. |
| Impact | Action and impact identity, actual victim generation, attacker, inflictor, contact point, direction, hit group, damage type, source time and trace confidence. |
| Outcome | Miss, blocked, rejected, interrupted or applied, with actual health and armor changes, impulse, lethal transition and event sequence. |

Use server time for action deadlines. The main thread reads the current Phase 3 pose, validates the request, advances due actions, resolves contacts, commits state and publishes events. Revalidate identities after any callback that can remove or change an entity. Workers may analyze recorded outcomes offline.

### Action and damage ownership

- A request receives an accepted or rejected acknowledgement. Repeating its ID returns the existing disposition. Each accepted action ends once through completion, interruption or cancellation.
- A melee action progresses through preparation, impact and recovery. Mark the impact consumed before dispatching callbacks. A miss consumes the strike. A held rifle trigger can produce multiple distinct shots under the weapon's cadence rules.
- Use a per-impact identity that includes the attacker lifetime, action, strike or shot ordinal and actual victim lifetime. Preserve legitimate successive hits. Group related trace callbacks according to the observed damage transaction.
- Let the game DLL apply player health and armor changes through a verified integration path. NPC Core owns NPC health and armor. Record final applied values after game rules and plugin adjustments. Keep infection, rewards and wave rules with the game mode.
- Drive animation, audio and effects from committed gameplay events. A sequence restart, skipped frame or replayed sound cannot cause another hit.

## Player learning contract

Follow the [server learning modes](../../learning/player-navigation-learning.md#operating-modes) and [Phase 4 evidence rules](04-perception-intelligence-pursuit.md#player-learning-contract). A server with only humans can contribute aggregate combat observations when the required hooks are available. Keep controlled player parity trials separate from production learning.

| Observation | Proposed use | Conditions |
| --- | --- | --- |
| Melee attempts, range, relative motion and dodge outcomes | Compare approach distances and when to begin a swing. | Count misses and interruptions. Separate player knife attacks from custom claws. |
| Shots by weapon, stance, movement speed and distance band | Identify accuracy discrepancies and evaluate when a profile should pause before firing. | Compare like weapons and rules. Keep physical spread, recoil and damage fixed to the configured reference. |
| Reloads, switches and interruptions | Evaluate timing choices for future weapon policies. | Separate empty magazines, tactical reloads, forced switches and deaths. |
| Repeated contacts near doors or cover | Prioritize collision, pose and obstruction regression cases. | Require independent trace evidence before diagnosing a geometry defect. |

Collect bounded anonymous counts, timing histograms and outcome categories by compatible rules, weapon definition, movement profile and map revision. Track eligible opportunities, missing hooks and dropped samples. Cap repeated contributions and require independent round support. Keep player identifiers, raw aim histories and hidden target positions out of exported data. Separate human observations from NPC outcomes.

Off uses the configured policy. Observe collects summaries. Shadow evaluates an alternative decision without changing an attack. Apply permits approved, bounded choices such as preferred engagement distance or the decision to wait for steadier aim. Preserve weapon timing, hitboxes, armor, reach, damage rules and sensory limits in every mode. Rollback clears learned choices and dependent predictions. Sharing stays separately opt-in.

## Work sequence

### 5.1 Establish player references and prove damage integration

**Relevant files** — [parity goals](../architecture.md#L224), [engine traces](../../../sdk/hlsdk/engine/eiface.h#L140), [damage callbacks](../../../sdk/hlsdk/dlls/cbase.h#L171).

1. Prepare a controlled local course with a stationary target, lateral dodge, low cover, moving door, armored target and unarmored target. Record game DLL, server settings, plugin order, model, weapon, stance, timing and starting state.
2. Repeat player knife attacks. For the armed profile add single shots from one documented rifle. Record command and impact times, hit group, health and armor before and after, ammo, recoil recovery, reload progress and observer-visible animation.
3. Probe player-to-NPC, NPC-to-player and NPC-to-NPC contacts. Record trace, damage, death and downstream plugin callbacks in order. Include a world impact, a cancelled hit and two hits in one frame.
4. Select a supported adapter for each direction. Document dependencies, unavailable hooks and duplicate dispatch risks. Establish timing tolerances from repeated player runs and exact expected outcomes for deterministic rules.

**Exit check** — One controlled hit in each supported direction produces a traceable health delta and correct attribution. A blocked hit produces zero damage. Unsupported integration paths report a specific reason.

### 5.2 Validate model poses, hitboxes and hit groups

**Relevant files** — [studio bounding boxes](../../../sdk/hlsdk/engine/studio.h#L142), [bone and attachment queries](../../../sdk/hlsdk/engine/eiface.h#L186), [entity fields](../../../sdk/hlsdk/engine/progdefs.h#L117).

- Inventory required bones, hitboxes, group mappings, sequence names, attachments and model flags when validating a profile. Define permitted fallback poses and required combat capabilities.
- Probe head, torso, limbs and empty space around the silhouette while standing, crouching, turning, running and attacking. Compare movement hull contact, studio hits and observer-visible pose. Verify live doors and intervening actors win nearer contacts.
- If an engine trace returns only a generic hit, label it explicitly. Evaluate a pose-aware fallback against the player reference before enabling location-specific damage. Preserve the nearest world obstruction and record which resolver supplied each group.
- Measure differences between server pose and client display under controlled latency. Record any player-only lag compensation behavior separately. Scope parity claims to verified models and conditions.

**Exit check** — The test report identifies valid body regions for each profile. A ray through empty space or solid cover cannot become a headshot. Repeated traces at crouch transitions agree with the sampled pose.

### 5.3 Execute player-style knife attacks and zombie claws

**Relevant files** — [Phase 4 intent](04-perception-intelligence-pursuit.md#proposed-decision-contract), [melee design](../architecture.md#melee-first).

- Define separate attack records for knife primary, knife secondary and claw. Measure reach, trace shape, timing and recovery for the knife. Configure claw values per profile.
- On acceptance check actor state, action availability, current hostility and evidence freshness. Lock the intended attack and define how much turning is allowed during wind-up.
- At impact use the current attacker pose and trace the permitted attack shape. Resolve the first valid contact, including an intervening actor or door. Apply the mode's friendly-fire and obstruction rules. Record miss reasons for dodge, distance, facing, lost identity and obstruction.
- Exercise cancellation before impact, flinch during recovery, repeated button holds and a frame that spans the impact deadline. Reject pending effects after death, removal or map replacement.

**Exit check** — A dodge or closing door causes a miss. A committed claw hits once even if the animation loops. Knife contact and recovery match the measured player cases.

### 5.4 Build the optional reference rifle and weapon transitions

**Relevant files** — [weapon scope](../architecture.md#player-style-weapons-and-optional-ranged-combat), [command input](../../../sdk/hlsdk/common/usercmd.h#L25), [movement handoff](03-movement-traversal.md#proposed-controller-contract).

- Model equip, ready, firing, cooldown, empty, reload and holster states. Specify when a reload transfers ammo, when a switch interrupts it and when the next shot becomes legal. Test both sides of each deadline.
- Use actual stance, ground contact, velocity and view direction for each discharge. Keep Phase 4 tracking error distinct from weapon recoil and spread. Resolve the shot from the verified firing origin and render effects at the attachment.
- Consume one round per committed shot, including misses. Fire one event per discharge. Bound late-frame processing and compare held-trigger cadence with the reference across frame rates. Prevent stale commands from releasing a backlog after a pause.
- Compare single shots, held fire, recoil decay, empty trigger, tactical reload, interrupted reload and switching back to melee. Compare spread distributions over repeated trials when random streams differ. Restrict baseline trials to direct fire and record penetration cases for Phase 7.

**Exit check** — An armed zombie and a human guard produce equivalent weapon results under matched inputs. Ammo is conserved across interruptions. The melee walker remains usable with the weapon component disabled.

### 5.5 Resolve damage, armor, knockback and game rules

**Relevant files** — [health and damage fields](../../../sdk/hlsdk/engine/progdefs.h#L132), [SDK combat callbacks](../../../sdk/hlsdk/dlls/cbase.h#L171), [Phase 3 movement](03-movement-traversal.md).

- Document the observed order for hit-group scaling, armor and helmet effects, faction rules, damage modifiers and final rounding. Apply each adjustment once under the selected owner. Distinguish blocked, absorbed and applied damage.
- Preserve attacker, inflictor and victim identities for player, NPC and world damage. Test environmental falls from Phase 3 landing events. Remove duplicate fall reports when a server hook already applied the effect.
- Return a single accepted knockback impulse to the movement controller. Test wall contact, airborne motion, ladder interruption and route recovery. Recheck action eligibility after damage or a faction change.
- Define a cancellable pre-damage decision and a post-commit report for Pawn. Specify how a mode may replace damage with infection. Ensure the chosen result produces one consistent policy outcome, including when a callback removes the target.

**Exit check** — Reference head, torso and leg hits match expected health and armor changes. Friendly-fire denial, infection replacement and a lethal hit each generate only their intended effects.

### 5.6 Synchronize animation, attachments, audio and feedback

**Relevant files** — [animation design](../architecture.md#animation-and-audio), [sequence metadata](../../../sdk/hlsdk/engine/studio.h#L174), [engine sound](../../../sdk/hlsdk/engine/eiface.h#L138).

- Cache per-model sequences for idle, walk, run, crouch, jump, ladder, attack, reload, flinch and death. Map compatible custom zombie sequences. Clear cached indices on model or map change.
- Drive gait from actual ground motion and action playback from the combat timeline. Verify upper-body aiming while strafing. Define full-body fallbacks for models lacking compatible blending. Keep attack contact and reload transfer aligned with the chosen sequences.
- Validate weapon attachment orientation, muzzle position and visibility from two clients. Clean up attachments on holster, removal and death. Account for their entity and network cost.
- Emit footsteps from verified movement and contact, then swing, impact, fire, reload, pain and death cues from their events. Deduplicate engine and NPC reports before Phase 4 hearing. Test interrupted playback, skipped frames and late observers.

**Exit check** — Two observers see the same attack stage and equipped weapon. A miss produces a swing cue without a hit cue. Reload interruption and death stop obsolete effects. A single shot creates one hearing stimulus.

### 5.7 Complete death, corpse and wave lifecycle

**Relevant files** — [Phase 2 ownership](02-entity-lifecycle.md#proposed-ownership-and-state-contract), [NPC lifecycle](../architecture.md#entity-lifecycle-and-state).

1. Claim the first lethal transition before calling listeners. Remove the NPC from living counts, cancel pending actions and movement, release approach slots and invalidate target memory. Preserve a stable attacker and victim snapshot for reporting.
2. Publish one death report with cause, hit group and attribution. Let the mode handle rewards, wave progress and infection rules. Test a second impact in the same frame and removal inside a listener.
3. Define corpse collision, expiry, maximum retained bodies and behavior under entity pressure. Track occupied engine entities until actual removal. Release attachments and claims even if the corpse is removed early.
4. Distinguish death from administrative removal, wave reset, owner unload and map teardown. Revalidate serials before deferred cleanup. Ignore delayed callbacks for reused indices.

**Exit check** — Simultaneous lethal hits produce one death and one eligible reward. A wave can finish while corpses remain visible. A reset returns owned entities and timers to baseline without generating extra kills.

### 5.8 Verify learning, Pawn integration and full-server operation

**Proposed files** — `src/npc/combat/`, `src/npc/animation/`, `src/integration/engine/`, `src/integration/amxx/`, `scripting/include/npc.inc` and `scripting/tests/npc_test.sma`.

- Specify attack, equip, reload and inspection operations. Document pre-decision versus post-commit events, actor types, invalid handles and callback ordering for weapon fire, damage, death and removal. Recheck ownership after reentrant calls.
- Provide authorized views of action ID, phase, deadline, current pose, hit region, obstruction, ammo, final health and armor changes. Measure diagnostic overhead separately.
- Compare off, observe, shadow, apply and reset using identical scenarios and held-out rounds. Track successful contacts per eligible attempt, misses, interruptions, time exposed, reload choices and frame cost. Hold out a contributing server before claiming cross-server improvements.
- Run the Phase 4 hidden-exit replay through attack selection. Identical permitted evidence and seeds must yield identical decisions until a new observation. Changing policy must preserve physical outcomes for identical commands and world state.
- Repeat the full-slot test on Windows x86 and Linux i386. Include a melee-only wave, two observing clients, disconnect and slot reuse, removal during callbacks and map replacement. Repeat with an armed zombie and a human guard for the optional rifle trial. Record client identities, health events, entity counts, attachments, effect traffic and frame cost.

**Exit check** — Observation and shadow leave gameplay unchanged. Reset restores the baseline policy. Both builds complete a wave with correct damage, release all owned resources and preserve client capacity.

## Acceptance matrix

| Scenario | Required result |
| --- | --- |
| Player knife and NPC knife under matched inputs | Reach, impact and recovery meet measured tolerances. |
| Dodge or door closes during wind-up | Miss recorded, recovery honored and no damage. |
| Actor steps into an attack | Nearest contact and faction rules determine the outcome. |
| Crouched model behind low cover | Verified hit group or explicit generic contact. |
| Armor, helmet and friendly-fire variants | Expected health and armor changes applied once. |
| Stalled frame or looped animation | No duplicate hit or delayed volley. |
| Reload interrupted around ammo transfer | Correct magazine, reserve and next legal action. |
| Rifle fired standing, crouched and moving | Timing and spread compared for each condition. |
| Fall followed by knockback | One landing result and one impulse per accepted event. |
| Lethal hit during a pending swing | Pending strike cancelled and one death reported. |
| Infection replaces damage | Mode-selected result without an unintended kill reward. |
| Two remote observers and late visibility | Consistent pose, attachment and effect timing. |
| Learning enabled with identical commands | Fixed physical rules and bounded policy changes. |
| Reset with corpses and delayed callbacks | No stale effects, extra deaths or leaked entities. |

## Integration and latency evidence

Apply the [damage authority matrix](../combat-integration.md#damage-ownership) and [historical pose trials](../combat-integration.md#historical-contact-experiment). Cover player, NPC, world, projectile, hazard and breakable contacts with and without supported plugin hooks. Test cancellation, invulnerability, recoil during knockback, animation interruption and corpse collision. Record historical fallback frequency and false cover hits. Block precision claims when pose or timing evidence is insufficient.

## Core melee and optional certificates

Use a minimal scripted fixture for spawn, miss, accepted hit, death, reward reconciliation and wave reset on a full roster. Verify a disabled conversion listener and deterministic behavior with learning off. Reserve [mandatory contact work](../../runtime/resource-admission.md#committed-work) before accepting an NPC strike. Verify ordinary host damage still resolves during overload.

The melee gate requires the claw and knife reference, two observers, cleanup and the above fixture. Record 5.4 rifle results separately for armed profiles. Exercise conversion with controlled veto and outcome fixtures here. Phase 9 owns live infection mode certification. Apply [learning evaluation](../../learning/evaluation.md) only to the guidance claim.

## Phase 5 completion checklist

- [ ] The melee wave passes with no inventory, no infection mode and learning off. Optional certificates list independent results.
- [ ] Player-reference measurements cover knife behavior on both builds. Require direct-fire rifle evidence for armed profiles.
- [ ] Each damage direction has a verified owner, hit-group policy and event order.
- [ ] Melee, applicable reloads, interruptions, armor and knockback pass deterministic checks.
- [ ] Animations and sounds agree with gameplay across both observers.
- [ ] Death, optional infection handoff, rewards and removal remain correct under callback reentry.
- [ ] Enabled guidance passes fairness, held-out evaluation and rollback checks.
- [ ] A full-slot melee wave completes and resets. Phase 6 receives resource measurements and Phase 7 receives weapon extension points.

**Start with 5.1.** Trace one player hit against the Phase 2 entity and one NPC hit against a player. Establish who commits health changes before building the rest of the combat system.

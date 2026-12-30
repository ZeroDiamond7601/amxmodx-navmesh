# Phase 8 — Human tactics, squads and personalities

Keep tactical scoring and squad claims in NPC Core. Pawn assigns roles and objectives through owner-scoped orders. Verify plugin unload releases only its assignments and communication permissions. [Layered architecture](../../architecture/layered-architecture.md)

[NPC roadmap](../architecture.md#development-roadmap) · [Phase 7](07-weapons-ranged-combat.md) · [Player learning](../../learning/player-navigation-learning.md#work-sequence) · [Phase 9](09-grenades-objectives-game-modes.md)

**Planning only.** This phase builds on verified movement, perception and combat. Start with one guard and one survivor, then combine them into small teams.

## Outcome

A guard holds a doorway while a survivor moves to safety. After hearing a hostile in a side corridor the guard reports the approximate location. A teammate takes an alternate route while the guard watches the exit. If the flank becomes blocked, the teammate cancels the claim and regroups. Zombies in the same match retain their own pursuit policies.

A cautious expert and an aggressive novice can choose different positions even when they have the same equipment. Changing skill affects execution. Changing personality affects which legal option the NPC prefers.

## Current repository and phase handoffs

| Source | Consequence |
| --- | --- |
| [NAV tactical records](../../../src/nav/nav_area.h#L56) | Hiding spots, approaches and encounters are candidate data. Recheck fit, exposure, occupancy and exits for the current threat. |
| [N10 tactical queries](../../navigation/phases/n10-tactical-queries-shared-routes.md) | Consume reachable bands, cover, flank and intercept candidates with cost breakdowns. Leave squad orders and actual claims with NPC Core. |
| [Phase 4 evidence](04-perception-intelligence-pursuit.md#proposed-decision-contract) | Preserve who observed a contact, when it was observed and how uncertain it is. Distinguish personal sight from a report. |
| [Phase 6 scheduler](06-horde-performance.md) and [Phase 7 weapons](07-weapons-ranged-combat.md) | Budget tactical updates and use actual readiness, movement limits and range when choosing positions. |
| [NPC profiles](../architecture.md#profiles-and-capabilities) | Separate faction, behavior, physical capability, personality and skill. A human model alone grants no permission or equipment. |

## Proposed tactical contract

| Record | Fields and responsibility |
| --- | --- |
| Role | Allowed tasks, objective priority, engagement rules, preferred range, escort responsibility and fallback. |
| Personality | Bounded weights for aggression, caution, patience, cooperation, curiosity and willingness to reposition. |
| Skill | Reaction delay, recognition, angular correction, tracking error and planning frequency within measured limits. |
| Squad | Owner, faction, generation, membership, leader policy, current objective, permitted communication and shared claims. |
| Report | Sender, original evidence ID, source type, observed region, original time, expiry, confidence and delivery conditions. |
| Assignment | Task, assignee, location, required capability, expiry, progress, reason for change and release trigger. |

Filter candidates for legality before scoring. Normalize comparable score terms, retain their contributions and apply a switch threshold. Use deterministic tie breaking plus recorded seeds for optional variation. Respect scripted objectives, physical commitments and command cancellation. A report can justify investigation. A live attack still needs the evidence required by Phase 4 and Phase 7.

## Player learning contract

Build on [Phase 4 historical guidance](04-perception-intelligence-pursuit.md#player-learning-contract) and [server controls](../../learning/player-navigation-learning.md#operating-modes). Use anonymous aggregate evidence from comparable objectives, team sizes, equipment and map revisions.

- Compare cover use against opportunities to reach that cover. Separate safe arrival, early departure and forced displacement. Raw popularity can reflect spawn location or a compulsory route.
- Estimate which exits are plausible after contact loss from historical junction choices. Keep an exploration floor for legal alternatives. Expire the prediction with the sighting.
- Evaluate flank timing, regroup delays and spacing using coarse distributions. Keep coordinated team evidence separate from unrelated players passing through the same area.
- Treat human actions as candidate preferences. Exclude private communications, persistent player profiles and live opponent tracking. Keep NPC-generated decisions separate from human demonstrations.

Observe records opportunities. Shadow evaluates assignments without claiming positions or sending reports. Apply can adjust bounded tactical scores within profile limits. Keep communication permissions, target evidence, reaction limits and objective legality fixed. Reset discards learned score changes and recomputes affected choices at the next safe decision.

## Work sequence

### 8.1 Establish roles and isolated decision fixtures

**Relevant files** — [NPC behavior](../architecture.md#perception-and-decision-making), [Phase 4 replay](04-perception-intelligence-pursuit.md).

- Define a guard holding a sector, a survivor following an ally, a ranged attacker and a melee pursuer. Give each a fallback for absent objectives, missing weapons and unreachable goals.
- Prepare fixed scenarios for an exposed lane, blind corner, two-route flank, crossfire, lost leader and blocked retreat. Record permitted evidence, equipment, ally locations, objective deadlines and seed.
- Replay the same scenario with one profile field changed at a time. Track which change affected eligibility, ranking or command execution.

**Exit check** — A guard holds an assigned angle and a survivor follows an ally with the same navigation data. Both reject actions outside their capabilities.

### 8.2 Separate skill, personality and orders

**Proposed files** — src/npc/intelligence/, src/npc/coordination/ and configs/npc/profiles.ini.

- Define validated ranges and defaults for personality and skill. Choose stable per-instance traits at creation. Persist the chosen values through temporary orders and reset them at the documented lifecycle boundary.
- Apply hard faction, objective and safety rules first. Score progress, danger, exposure time, readiness, ally support and travel time. Include inertia for current orders and explicit exceptions for urgent threats.
- Test difficulty adjustments during pursuit and reload. Change future decision behavior at a safe boundary. Keep weapon recovery, movement limits and action deadlines consistent.

**Exit check** — A cautious expert and aggressive novice demonstrate independently adjustable choices and aim. Repeating the same inputs and seed reproduces the decision trace.

### 8.3 Find cover, hold angles and peek

**Relevant files** — [N9 visibility](../../navigation/phases/n09-visibility-surface-data.md), [N10 ranked positions](../../navigation/phases/n10-tactical-queries-shared-routes.md).

- Sample supported stand, crouch, left-peek and right-peek positions around nearby cover. Check the movement path between them, firing clearance, threats from multiple directions and an escape route.
- Rank by travel time, exposure during approach, useful view of the assigned sector, available weapon and occupancy. Reserve both the cover position and enough room for a safe peek.
- Execute a bounded observe, expose, assess and withdraw cycle. Recheck after smoke, door movement, cover destruction or a teammate entering the lane. Suppress repeated empty peeks when evidence expires.

**Exit check** — A guard takes cover from the observed threat, leans out through legal movement and withdraws when the firing lane becomes unsafe. A corner with no safe return is rejected.

### 8.4 Add squad membership and evidence-limited communication

**Relevant files** — [Phase 2 identity](02-entity-lifecycle.md), [Phase 4 memory](04-perception-intelligence-pursuit.md).

- Establish team membership, authorized channels, range or radio rules, delay and message budget. Allow silent or autonomous profiles. Handle leader removal and succession without invalidating unrelated tasks.
- Share bounded reports for sightings, noises, blocked paths, requested support and objective changes. Retain the original observation time and uncertainty across relays. Deduplicate by original event and prevent report loops.
- Validate faction and membership again on delivery. Purge obsolete shared state on infection, disband, owner unload or map replacement. Keep direct observations when a squad dissolves.

**Exit check** — An ally can investigate a reported corridor. Relaying the same report cannot keep it alive or reveal a hidden player's new position. A former ally loses access immediately.

### 8.5 Assign flanks, support and coordinated movement

**Relevant files** — [N10 assignments](../../navigation/phases/n10-tactical-queries-shared-routes.md), [Phase 3 steering](03-movement-traversal.md).

- Build a small task set covering anchor, flank, watch exit, advance, rear guard and regroup. Filter by equipment, current commitments and arrival estimates. Identify supposedly distinct routes that share a blocked choke.
- Start with deterministic greedy claims. Include switching cost, travel delay, capacity and expiry. Compare more expensive matching only when repeated conflicts justify it.
- Coordinate movement with short readiness signals and deadlines. A delayed teammate triggers a fallback. Reassign when an approach closes, a member dies or progress stalls. Keep actual path execution and passage reservations with Phase 3.

**Exit check** — Two guards can hold and flank through independent routes. Closing the alternate entry cancels the flank. A missing readiness signal cannot freeze the squad.

### 8.6 Handle escorts, retreat and independent survival

**Proposed files** — src/npc/coordination/ role policies and src/npc/intelligence/ objective arbitration.

- Give followers a reachable spacing band and side preference. Avoid blocking doors, ladders and a human ally's retreat. Rejoin via legal routes after separation and expire stale follow targets.
- Evaluate remaining health, ammo, current threats, nearby support, route safety and objective urgency before retreating. Require a reachable fallback and a condition for resuming the original task.
- Handle an unarmed survivor, unreachable escort destination, ally disconnect and changing faction. Define explicit hold, seek cover or regroup behavior when a planned route fails.

**Exit check** — A survivor yields at a doorway, finds the ally after separation and abandons a stale follow order after slot reuse. A retreating guard avoids oscillating between the same two positions.

### 8.7 Evaluate player-informed tactics and fairness

**Relevant files** — [learning workflow](../../learning/player-navigation-learning.md), [Phase 7 policy tests](07-weapons-ranged-combat.md).

- Compare deterministic, observe, shadow and apply runs with matching seeds. Hold out later rounds and independent servers for shared claims. Compare by role, map, loadout and team size.
- Measure safe cover arrivals, exposure, flank completion, idle time, objective progress, role changes and command latency. Check that a gain in team outcomes does not come from abandoning escort duties.
- Repeat paired hidden-exit trials with identical delivered reports. Vary the unseen opponent position and verify unchanged decisions until new evidence. Roll back contributions from one source and repeat the comparison.

**Exit check** — Applied guidance changes eligible tactical rankings only. Shadow mode consumes no live claim. Hidden movement cannot redirect the squad.

### 8.8 Expose squad controls and test mixed populations

**Proposed files** — NPC Pawn bindings, scripting/include/npc.inc and the NPC diagnostics plugin.

- Specify role, personality, difficulty, squad membership, hold, escort and regroup operations. Define priority, rejection reasons, duration, ownership and interrupted-order events.
- Display one authorized decision trace with candidates, rejected locations, evidence age, score terms, role and claim expiry. Hide opponent information outside the observer's permitted knowledge.
- Replay the Phase 6 baseline with mixed squads, individual humans, armed zombies and unarmed walkers. Measure message fan-out, tactical cost, route churn and resource cleanup on both platforms.

**Exit check** — A mode can create and dissolve a squad during a wave. Sole walkers retain their baseline behavior and no member retains a stale task.

### Worked scenario — One sighting and two possible exits

A guard sees a hostile enter a corridor. Its teammate is behind a wall and can reach either exit. A third NPC is escorting a survivor. Record the report delivery delay, the original sighting time and each actor's direct observations.

1. Give the guard a personal contact and send a permitted report. The teammate may investigate the corridor once the report arrives. Before delivery its choice must be explainable from its own observations.
2. Offer a nearer exposed exit and a slower covered exit. Record each actor's travel estimate, exposure, current order, role coverage, occupancy and switch cost. Exclude the escort when leaving would violate the objective.
3. Close the covered route during the flank. The assignee releases its claim and reports the obstruction. The guard reevaluates its angle using permitted knowledge. The escort continues its assignment.
4. Repeat with the unseen hostile taking the other exit. Keep visible and audible events identical until contact resumes. Compare every outgoing goal, view request and report before that point.
5. Repeat with learned exit preferences enabled. A different initial ranking is acceptable when the historical policy changes. Within a frozen policy the two hidden variants must still match.

For a bad decision, record the first stage where it diverged. A missing candidate points to tactical query coverage. A rejected candidate needs a specific failed prerequisite. An unexpected winner requires the score terms. A valid assignment followed by failed traversal goes to Phase 3 diagnostics. This distinction lets a reviewer reproduce the problem without retuning unrelated personality weights.

## Acceptance matrix

| Scenario | Required result |
| --- | --- |
| Same skill, different personality | Different eligible preferences with consistent mechanics. |
| Same personality, different skill | Measured reaction or tracking differences. |
| Cover exposed from the side | Threat-specific rejection or reposition. |
| Friendly enters the peek lane | Recheck fire and withdrawal. |
| Report passes through three allies | Original expiry retained. |
| Infection during message delivery | Former faction access revoked. |
| Two flanks share a choke | Route overlap identified. |
| Leader removed mid-order | Reassignment or independent fallback. |
| Survivor loses escort target | No stale tracking after slot reuse. |
| Retreat route closes | Bounded reassessment and alternative. |
| Identical evidence, hidden player moves | Identical permitted decisions. |
| Mixed teams and wave teardown | All claims, reports and orders released. |

## Optional behavior experiments

Keep aggression, courage, patience, discipline, curiosity, cooperation, caution and adaptability independent from accuracy and reaction delay. Prototype temporary morale or suppression from observed events with bounded decay. Exercise leader loss, a last survivor, formation changes and an interrupted retreat. Allow deception or feigned retreats only within the same knowledge rules.

Start with an action state machine, behavior priorities and utility ranking. Evaluate a bounded goal planner only for multi-step tasks that fail the baseline. Compare objective completion, plan churn and decision cost with [controlled replay](../../testing/testing-replay.md).

## Decision and communication experiments

Compare a simple scripted baseline with utility goal scoring, structured behavior trees for execution and state machines for precise actions. Trial limited planning only for multi-step problems. Use bounded squad assignment with role-change penalties. Measure cost, reassignment frequency and success under leader loss and conflicting orders.

Inject delayed, failed and out-of-order messages across faction changes. Apply [audience and age checks](../../runtime/information-boundaries.md). Personality may alter attention, preferences, reaction and risk within physical and sensory limits.

## Phase 8 completion checklist

- [ ] Ordinary goals remain stable while safety overrides and actual communication loss produce explainable changes.
- [ ] Human and zombie roles use the same verified movement and weapon interfaces.
- [ ] Personality and execution skill vary independently.
- [ ] Cover, flanking, escort and retreat decisions have repeatable fixtures.
- [ ] Communication preserves permissions, evidence age and uncertainty.
- [ ] Player guidance and rollback pass per-role tests.
- [ ] Phase 9 receives role capabilities, task ownership and interruption rules.

**Start with 8.1.** Use the same doorway for the guard, survivor and walker. Verify each role's decision before adding shared reports.

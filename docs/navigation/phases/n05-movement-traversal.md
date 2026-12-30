# N5 — Movement profiles and traversal

Navigation evaluates directed actions against the controller capability revision. Phase 3 executes them through the shared engine adapter. A speed or stance change must trigger revalidation of affected actions. [Layered architecture](../../architecture/layered-architecture.md)

[NAV and BSP roadmap](../roadmap.md#goal-and-sequence) · [N2 collision](n02-bsp-contents-collision.md#proposed-query-contract) · [N3 crossings](n03-nav-geometry-connectivity.md#proposed-spatial-query-contract) · [N4 routes](n04-pathfinding-smoothing.md#proposed-route-contract) · [Player learning](../../learning/player-navigation-learning.md#work-sequence)

**Planning only.** The observations below come from source inspection. The proposed contracts, fixtures, and acceptance runs have not been implemented or tested. N1–N4 remain prerequisites for final integration.

## Outcome

A player reaches a balcony by crouch-jumping from a crate. A walker must take the stairs, a capable hunter may use a validated jump, and a larger zombie must avoid a landing too narrow for its body. A soldier carrying a rifle and an armed zombie with the same movement limits should receive the same legal actions. Human demonstrations can reveal where to investigate without granting every agent the demonstrated ability.

For each directed crossing, N5 answers four questions. Can this profile cross? What must the controller do, and where? How long should the action take? If rejected, which requirement failed?

**Scope boundary.** N2 supplies strict hull, support, and trajectory queries. N3 supplies geometry, directed links, and revision identity. N4 searches and preserves action boundaries. N5 classifies individual transitions and defines the controller handoff. N6 handles scheduling. N7 tracks live obstacles and reservations. N8 discovers and reviews links at map scale. [NPC Phase 3](../../npc/architecture.md#navigation-and-movement) executes movement. N5 can verify navigation contracts with synthetic controllers before a live NPC exists.

## Current behavior to reproduce

| Source | Observation and consequence |
| --- | --- |
| [Generation options](../../../src/nav/nav_generator.h#L13) | Defaults include an 18-unit step, 45-unit jump, 300-unit drop, 72/36-unit body heights, 16-unit radius, and 0.7071 minimum floor normal Z. These are sampling assumptions. Changing a radius setting alone cannot change a compiled BSP hull. |
| [Full generation](../../../src/nav/nav_generator.cpp#L370) and [seeded fill](../../../src/nav/nav_generator.cpp#L815) | Full sampling considers rises up to the jump limit. Seeded fill searches upward using the step limit. The two paths use different low-ceiling thresholds, fixed hull offsets, and feet/waist rays after a failed sweep. Connecting sampled points does not prove an executable jump. |
| [Drop generation](../../../src/nav/nav_generator.cpp#L534) and [path search](../../../src/nav/nav_path.cpp#L145) | The generator looks for a lower area and adds directional adjacency. A* excludes center rises above 58 and drops beyond 200, and penalizes rises above 18. A slope or offset ledge can have a different height change at the actual crossing. |
| [Area flags and traversal values](../../../src/nav/nav_types.h#L23) | Direction, ladder up/down, and jump share a traversal enum. Crouch, jump, precise, and no-jump are area attributes. The current search records a direction as the parent transition and does not expand explicit ladder edges. |
| [Ladder builder](../../../src/nav/nav_file.cpp#L407) and [ladder records](../../../src/nav/nav_types.h#L129) | The builder derives endpoints from brush bounds, selects north or east from the longer axis, and looks for a nearest area within 200 units at each end. Side and rear fields exist but are not populated. A nearby floor may be behind a wall. |
| [Path construction](../../../src/nav/nav_path.cpp#L221) and [segment storage](../../../src/nav/nav_types.h#L150) | Segments hold an area, traversal value, position, and optional ladder pointer. Non-cardinal reconstruction falls back to the area center. It cannot express run-up, takeoff, posture changes, or recovery. |
| [Pawn include](../../../scripting/include/navmesh.inc#L860) and [native implementation](../../../src/amxx/amxx_nav_natives.cpp#L634) | Ladder queries expose geometry. The path accessor returns one traversal value. Invalid access can return zero, also the value for north. A richer query needs separate validity and action information. |

## Proposed movement contract

### Movement profiles

Use one immutable movement profile per query. Keep species, faction, weapons, and tactical intent outside the geometry evaluator. A controller advertises the actions it can actually execute. Effective permissions are the intersection of profile permissions, controller support, and current movement rules.

| Input | Meaning |
| --- | --- |
| Body | Supported standing and optional crouching hull, origin offsets, footprint, and required clearance. Reject unsupported custom bounds in strict mode. |
| Ground motion | Walk and crouch speed, acceleration, braking, maximum step up and controlled step down, minimum walkable normal Z, and supported footing |
| Air motion | Allowed jump types, takeoff speed or impulse, feasible run-up, gravity, air control assumptions, landing speed limits, and recovery duration |
| Drop policy | Maximum permitted drop, landing hazard constraints, and optional caller-supplied risk budget |
| Ladder motion | Allowed directions, mount reach, climb speed, dismount clearance, and supported entry and exit postures |
| Context | Profile version, controller capability revision, physics parameters, and map and topology revisions. Keep temporary restrictions separate from permanent capability. |

Use GoldSrc units, seconds, and ground-contact coordinates. Derive origin offsets once through N2. Validate finite values and distinguish disabled abilities from unset parameters. Treat maximum height and maximum range as separate screening limits. A jump near both limits requires a feasible trajectory.

### Directed action record

Keep the stock NAV v4/v5 encoding intact. Derive action records outside the base file. A single directed edge may offer multiple alternatives, each with its own requirements and duration.

| Field | Evidence needed by the caller |
| --- | --- |
| Identity | Map and graph revisions, source and destination IDs, crossing or ladder exit ID, direction, and action variant |
| Approach | Entry region, allowed approach directions, starting posture, required speed range, and available run-up |
| Commitment | Last safe stop, ordered posture changes, takeoff or mount point, and any mandatory intermediate geometry |
| Exit | Landing or dismount region, expected floor, final posture, support requirement, and recovery space |
| Cost | Movement, preparation, action, and recovery times. N4 adds applicable waiting and risk terms once. |
| Validation | Geometry outcome, compatible profile and physics revision, controller support, approval status, and explicit reason for any exclusion |

Return **eligible**, **ineligible**, or **unverified** for a particular profile and direction. Distinguish a measured failure such as insufficient headroom from missing evidence such as an unknown gravity setting. Only eligible actions enter strict routing. Report temporary unavailability separately so a busy ladder cannot permanently invalidate a link.

## Player learning contract

Use [N3 matching](n03-nav-geometry-connectivity.md#player-learning-contract) for departure and arrival evidence and [N4 cost policy](n04-pathfinding-smoothing.md#player-learning-cost-contract) for timing. A crossing can be common, physically possible, and still unavailable to a specific controller.

1. **Classify the demonstration.** Require supported departure and landing regions or verified ladder contact, direction, movement class, stance sequence, and compatible physics. Keep separate observations of ordinary jumps, crouch jumps, boosted movement, knockback, teleports, and custom abilities. Leave uncertain cases unclassified.
2. **Preserve a range of successful inputs.** Use aggregate takeoff regions, approach headings, speed bands, landing spread, and duration distributions. Do not combine the highest rise from one attempt with the longest range from another. Keep correlated conditions together.
3. **Revalidate for the requesting profile.** Check its actual body, run-up, posture timing, trajectory, landing, and recovery. A successful human crossing does not prove a non-client entity can reproduce player physics. Never treat an interrupted attempt as a failed crossing.
4. **Separate evidence from authority.** A previously unknown link remains a review candidate. Require geometry validation, controller-specific execution evidence, and operator approval before a learned action becomes active. Keep ordinary authored routes independent of the learning service.
5. **Limit evidence lifetime.** Bind approval to the directed crossing, profile, controller revision, map identity, and relevant physics. Recheck after edits, gravity changes, or controller updates. Imported statistics cannot transfer approval. Disabling a learned overlay removes its links and invalidates dependent routes.

N5 uses synthetic summaries and replay fixtures only. L1 and L3 own capture and aggregation. L4 and N8 own candidate review. Retain no player identity or complete movement history in an action record.

## Work sequence

### N5.1 — Establish a movement reference suite

**Relevant files:** [Generator defaults](../../../src/nav/nav_generator.h#L13), [shared SDK movement](../../../sdk/hlsdk/pm_shared/pm_shared.c#L1010), [N4 acceptance cases](n04-pathfinding-smoothing.md#acceptance-matrix).

- Inventory the limits used by full generation, seeded fill, A*, and Pawn flags. Record the source of each value and the current answer for the same crossing.
- Build fixtures for a standing walker, crouch-capable human, jump-capable hunter, and large body. Add a second profile with identical movement but different equipment to detect accidental species or weapon checks.
- Include flat and sloped ground, a stepped doorway, low vent, precise ledge, offset gap, overhead beam, stacked landing, and ladders facing each direction. Test both directions and values just below, at, and above each configured limit.
- Use the bundled SDK's [duck routines](../../../sdk/hlsdk/pm_shared/pm_shared.c#L1897), [ladder routine](../../../sdk/hlsdk/pm_shared/pm_shared.c#L2033), and [jump routine](../../../sdk/hlsdk/pm_shared/pm_shared.c#L2448) as references. Record actual server settings and movement results separately for players and future NPC controllers.

**Exit check:** Baseline results explain why a 50-unit rise can pass the current A* height filter while exceeding the full generator's default jump limit, and why a 250-unit drop can pass generation screening but fail A*. Neither case is automatically approved.

### N5.2 — Centralize capability and action evaluation

**Relevant files:** [NAV types](../../../src/nav/nav_types.h), [area attributes](../../../src/nav/nav_area.h), [N3 graph contract](n03-nav-geometry-connectivity.md#proposed-spatial-query-contract).

1. Define one evaluator for a directed crossing, candidate action, entry state, and profile. Use it consistently for loaded meshes, generated candidates, learning review, and routing diagnostics.
2. Reject malformed profiles, unavailable hulls, stale crossing records, unsupported controller actions, and conflicting requirements before scoring. A query preference cannot grant a forbidden action.
3. Define precedence for incoming posture, source and destination attributes, and transition requirements. Preserve `NAV_ATTR_PRECISE` as a constrained crossing. Flag contradictory jump and no-jump evidence for review instead of guessing a legal walk.
4. Return ordered alternatives with explicit rejection reasons. Cache only static results using [N1 section dependencies](n01-loading-validation.md#derived-data-cache-contract). Exclude reservations, active blockers, and live player evidence.

**Exit check:** Identical physical profiles get identical static decisions. Turning off one capability changes only dependent actions. A missing controller capability produces an explicit exclusion.

### N5.3 — Verify walking, stepping, and posture transitions

**Relevant files:** [Full sampling](../../../src/nav/nav_generator.cpp#L384), [seeded sampling](../../../src/nav/nav_generator.cpp#L815), [N2 support rules](n02-bsp-contents-collision.md#proposed-query-contract).

- Measure rise and slope at the usable crossing interval on both surfaces. Distinguish a supported ramp from a discrete step, a downward step from a fall, and a flat one-way corridor from a drop.
- Verify the entire body through upward clearance, forward motion, and landing support for a step. A head-level beam can make a low step impossible. Two clear point rays cannot override an obstructed hull.
- Find a supported place to crouch before a low opening. Verify the crouched sweep through the passage. Remain crouched until the standing hull fits and the controller can safely expand. Preserve posture across adjacent low areas.
- Record a narrower passage when only part of a portal is usable. Preserve precise boundaries through route smoothing and local repair. Test entrances approached from both ends.

**Exit check:** A walker detours around the vent. A crouching profile enters before the lintel and stands only after clearing it. A sloping ramp remains walkable even when its area centers differ by more than one step.

### N5.4 — Validate jumps, crouch jumps, and controlled drops

**Relevant documents:** [Trajectory sweeps](n02-bsp-contents-collision.md#work-sequence), [off-mesh link design](../modern-techniques.md#geometry-and-runtime-data), [N4 corridor rules](n04-pathfinding-smoothing.md#proposed-route-contract).

1. Start with a proposed pair of supported regions. Verify approach direction, acceleration distance, launch space, takeoff speed, and room to stop if the attempt is cancelled before commitment.
2. Generate bounded candidate motions using the selected physics and controller constraints. Sweep the appropriate hull over the entire curve, including the apex. Verify posture transitions at their intended times. Exhausting the validation budget leaves the link unverified.
3. Require a supported landing on the intended area, sufficient overhead room, acceptable impact, and space to recover. Reject a landing on the wrong stacked floor even when XY matches. Do not use the generator's maximum drop as a guarantee of survival.
4. For downward travel, distinguish stepping, walking off a ledge, and jumping across a gap. Validate the descent without assuming the reverse ascent. Preserve departure and landing as separate mandatory route points.
5. Repeat borderline cases with small launch-position and speed variations. Flag actions requiring precision beyond the controller's measured tolerance. Reserve specialized leaps and vaults for explicitly supported controllers.

**Exit check:** A low ceiling, insufficient run-up, unsupported landing, or changed gravity can each independently exclude a jump. A safe one-way drop cannot grant the reverse jump.

### N5.5 — Resolve ladder faces, mounts, and dismounts

**Relevant files:** [BuildLadders](../../../src/nav/nav_file.cpp#L407), [NavLadder](../../../src/nav/nav_types.h#L129), [ZBot reference review](../reference-improvements.md#route-details-and-traversal).

- Require a ready grid and compatible BSP for provisional binding. Require a verified pair before strict traversal. Validate the brush model reference, pose, dimensions, and accessible faces. Use surrounding solids and hull probes to distinguish opposite sides. Treat uncertain orientation as unverified.
- Search for supported lower approaches and forward, left, right, and rear upper exits. Reject a floor behind a wall, behind a blocked lip, or on the wrong vertical layer. Keep separate exit identities and eliminate duplicate candidates.
- Validate approach, alignment, mount, climb clearance, exit, and final support for each direction. Descent may require a different approach. Never infer usable ascent from a successful descent. Report detected ladder count separately from usable directed link count.
- Compute duration from mount, climb distance and speed, and dismount. Leave queue occupancy and ownership to N7. Use stable crossing records rather than retaining a ladder pointer across rebuilds.

**Exit check:** A blocked forward exit and usable left exit produce only the verified action. A ladder behind a wall, a dangling bottom, or an unsupported controller cannot silently generate a usable route.

### N5.6 — Connect actions to search, costs, and execution

**Relevant files:** [Path expansion](../../../src/nav/nav_path.cpp#L145), [route reconstruction](../../../src/nav/nav_path.cpp#L221), [N4 cost rules](n04-pathfinding-smoothing.md#player-learning-cost-contract).

1. Enumerate eligible directed alternatives, including ladder links. Retain posture and entry conditions when they change future feasibility. A cheap arrival without room to accelerate must not eliminate a different arrival that allows takeoff.
2. Compare walking, stepping, crouching, preparation, flight, climbing, and recovery in equivalent seconds. Charge stance changes once per transition. Keep hazard and waiting penalties separate. Convert compatible observed durations only through the frozen N4 policy.
3. Preserve mandatory points, posture, and action identity through smoothing, interpolation, partial endpoints, and progress projection. Never stop a partial route mid-jump or halfway up a ladder.
4. Specify the controller handoff as approach, align, recheck, commit, execute, verify exit, and recover. Before commitment, a blocked exit can trigger a new route. After commitment, the controller handles safe landing or dismount before ordinary retargeting. Report interrupted and failed outcomes separately.
5. Define future interaction slots for swimming, doors, breakables, moving platforms, and teleporters. Keep these unavailable to strict queries until live preconditions and execution support exist.

**Exit check:** Two routes into the same area can preserve different viable actions. A cheap unsupported shortcut never wins. A controller can identify the next required action and its completion condition without inferring them from waypoint height.

### N5.7 — Replay player demonstrations and test approval boundaries

**Relevant documents:** [Player learning milestones](../../learning/player-navigation-learning.md#work-sequence), [N3 observation rules](n03-nav-geometry-connectivity.md#player-learning-contract).

- Replay synthetic ordinary jumps, crouch jumps, a teammate boost, knockback, an interrupted ladder climb, and a teleport between the same floors. Keep distinct action classes and separate success, failure, interruption, and unknown outcomes.
- Test a common human shortcut against each profile. Check that a demonstration can narrow the search for a takeoff region, while the requesting body's independent sweep and controller test still determine eligibility.
- Exercise off, observe, shadow, and apply modes. Compare active graph revisions, costs, and chosen actions. Observe and shadow must leave live routing unchanged. Apply can select an approved compatible alternative only.
- Revoke an approval, change gravity, edit a landing, and import summaries from a different server. Verify that affected actions return to review, pending incompatible routes are rejected, and unrelated authored links remain usable.

**Exit check:** Thousands of simulated boost observations cannot authorize a solo jump. A valid hunter demonstration cannot enable a walker. A human-equipped and zombie-equipped profile with identical movement and approval get the same answer.

### N5.8 — Verify compatibility and publish the handoff

**Relevant files:** [Pawn flags and enums](../../../scripting/include/navmesh.inc#L63), [ladder accessors](../../../scripting/include/navmesh.inc#L860), [path accessor](../../../scripting/include/navmesh.inc#L944), [demo](../../../scripting/navmesh_test.sma).

- Keep legacy flags, traversal values, path length units, ladder geometry calls, and callback order stable. Document the existing meaning of direction versus action. Propose a separate status-bearing action query for posture, endpoints, duration, exit ID, and failure reason.
- Activate richer action types only for consumers that can represent and execute them. A legacy route must not silently turn a required crouch jump or interaction into an ordinary cardinal step. Check invalid segment access separately from a valid northward step.
- Verify stock v4/v5 loading without a companion file, regenerated metadata after cache loss, and rejection of stale profile or physics revisions. Preserve authored NAV data and keep learned overlays removable.
- Compare synchronous and asynchronous results using identical snapshots. Record map identity, profile, controller, physics, action, direction, estimated time, validation status, and measured execution where available. Test Windows x86 and Linux i386 builds and the unchanged Pawn demo.
- Separate the navigation acceptance report from the controller certification list. Synthetic actions may pass navigation tests while remaining disabled for production NPCs pending live execution evidence.

**Exit check:** Existing callers can continue using representable routes. Detailed callers can distinguish invalid, unavailable, and eligible actions. The report identifies which movements are static proposals and which controllers have actually demonstrated them.

## Acceptance matrix

| Fixture | Required observation |
| --- | --- |
| 50-unit rise or 250-unit drop | The decision comes from actual crossing geometry and profile limits. Generation and search explain any difference. |
| Flat one-way doorway | Direction is preserved without inventing a drop. |
| Long ramp with a large center-height difference | Local support and slope determine walkability. |
| Step under a low beam | The upward sweep blocks an otherwise legal step. |
| Vent with a low exit | Crouch before entry. Delay standing until full clearance exists. |
| Precise ledge or conflicting jump flags | Preserve the constrained crossing or flag the conflict for review. |
| Simultaneous maximum jump height and range | Require a feasible joint trajectory and run-up. |
| Thin beam near the apex or wrong landing floor | Reject the unsafe motion or report incomplete validation. |
| One-way drop with no safe stopping point below | No valid descent or midair partial endpoint. |
| Ladder with one blocked side | Only independently verified mount and exit pairs are eligible. |
| Same destination reached with different approach speeds | Preserve the entry state that permits the next action. |
| Repeated boost, teleport, or knockback | No ordinary jump is approved or assigned a learned duration. |
| Changed gravity or controller revision | Revalidate affected links before reuse. |
| Observation-only or revoked learned link | Baseline navigation remains available without that learned action. |
| Legacy north direction and invalid segment | Existing enum values stay stable. Detailed status resolves ambiguity. |
| Map reload during route delivery | No retired ladder, crossing, or capability record reaches the consumer. |

## Temporary movement restrictions

Build the effective action set from the [ability contract](../../npc/abilities.md), body dimensions, equipment, gravity, surface and verified [motion modes](../../npc/movement-simulation.md). Test freeze, slow, fall tolerance, moving support, water exit, teleport and pad launch separately. Reject a timed leap whose capability expires before its required safe exit. Revalidate a route when the actor switches weapons during run-up. Preserve already committed airborne motion.

## Action certification

Use the [isolated action trial](../certification.md#isolated-action-trial) for every direction and profile before controller approval. Store static fit, host contact and replay results independently. Vary takeoff location, initial speed, approach angle, gravity, hull, weapon, interruption and moving support. Measure a usable success margin around the intended approach.

A trial may exercise one otherwise unavailable action on a private corridor. Prevent ordinary requests, shared fields and observation from seeing it. Revoke the affected envelope on a controller or capability change.

## N5 completion checklist

- [ ] Each enabled action has a repeatable envelope and failures remain isolated from ordinary routing.
- [ ] One profile contract and crossing evaluator cover loaded, generated, and proposed links. Units, tolerances, and invalid inputs are documented.
- [ ] Ground movement, posture changes, airborne motion, directed drops, and individual ladder exits have independent fixtures.
- [ ] All strict actions require verified geometry and compatible controller support. Unverified movement remains disabled.
- [ ] Action identity, cost components, commitment boundaries, and safe exit conditions survive search and smoothing.
- [ ] Synthetic player demonstrations test classification, local approval, timing, revocation, and revision changes without collecting live data.
- [ ] Legacy Pawn behavior, stock NAV compatibility, cache invalidation, and sync/async agreement are checked on both platforms.
- [ ] N6 receives immutable evaluation inputs. N7 receives interaction requirements. N8 receives candidate validation and rejection reasons. NPC Phase 3 receives explicit execution and recovery requirements.

Start with the 50-unit rise, the crouch-only vent, and the ladder with a blocked forward exit. These isolate the current disagreement between generation and routing, the smaller-hull fallback, and the difference between detecting a ladder and proving a usable crossing.

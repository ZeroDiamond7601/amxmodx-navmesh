# Phase 3 — Player-like movement and traversal

Use the displacement strategy measured in [Phase 0](00-feasibility.md). The frame coordinator supplies elapsed time once. The shared engine adapter owns live traces and entity writes. Pawn provides high-level orders. [Layered architecture](../../architecture/layered-architecture.md)

[NPC architecture](../architecture.md#development-roadmap) · [Phase 1 navigation](01-navigation.md) · [Phase 2 entities](02-entity-lifecycle.md) · [N5 movement contract](../../navigation/phases/n05-movement-traversal.md#proposed-movement-contract)

**Planning only.** The first target is a slot-free walker that can follow a moving goal through a real CS 1.6 map. The proposed controller and acceptance tests below depend on the Phase 1 and 2 handoffs.

## Outcome

On a server with every client slot occupied, an administrator can order a walker to cross stairs, turn through an offset doorway, and stop inside a marked goal region. A second profile can duck through a vent, crouch-jump onto a crate, and descend a ladder after each action passes its own tests. A shove, a closed door, or a changed order produces visible recovery or a specific failure.

Use two tests for every supported action. Replay the same inputs as a player to check physical behavior. Then give the autonomous follower only the goal and check whether it generates the inputs needed to complete the action.

Phase 3 owns command generation, locomotion, traversal, local avoidance, and recovery. Use scripted destinations and facing directions here. Phase 4 supplies perception, pursuit decisions, aiming and group tactics. Phase 5 supplies combat impulses, damage and weapon behavior.

## Current repository and phase handoffs

| Source | Consequence for Phase 3 |
| --- | --- |
| [Phase 1 result contract](01-navigation.md#proposed-result-contract) and [path interpolation](../../../src/nav/nav_path.cpp#L42) | Keep requested and reachable endpoints distinct. Distance along a route alone cannot establish which floor or action the NPC has reached. |
| [Phase 2 entity setup](02-entity-lifecycle.md#L85) | Reuse the verified handle, entity serial, hull, feet conversion and cleanup contract. Passive stability with MOVETYPE_STEP still needs a moving-body test. |
| [Command fields](../../../sdk/hlsdk/common/usercmd.h#L25) and [engine interface](../../../sdk/hlsdk/engine/eiface.h#L212) | RunPlayerMove expects a fake client. Generate equivalent command data inside NPC Core and execute it on an ordinary entity. |
| [Movement state](../../../sdk/hlsdk/pm_shared/pm_defs.h#L135) and [SDK movement loop](../../../sdk/hlsdk/pm_shared/pm_shared.c#L2917) | The SDK uses player-indexed state, movement variables, collision callbacks and prior buttons. Check assumptions against the target game DLL before reusing any movement logic. |
| [ReGameDLL ZBot references](../../navigation/reference-improvements.md#directed-links-and-portals) | Use portal margins for offset approaches, explicit drop and ladder exits, and staggered path refreshes. Compare the resulting steering against controlled player runs. |
| [N5 directed actions](../../navigation/phases/n05-movement-traversal.md#directed-action-record), [N7 restrictions](../../navigation/phases/n07-runtime-obstacles.md) and [N10 fields](../../navigation/phases/n10-tactical-queries-shared-routes.md) | Navigation describes legal choices. The follower checks current clearance, claims scarce passages, executes commands and verifies the exit. |

## Proposed controller contract

| Record | Required state |
| --- | --- |
| Order | NPC handle and generation, map revision, order ID, goal region, arrival tolerance, optional facing direction and cancellation policy. |
| Movement profile | Hull bounds and offsets by stance, eye heights, speed limits, acceleration, friction, gravity settings, supported actions and controller revision. |
| Command | Sequence, duration, intended view, forward, side and vertical inputs, held buttons and transitions derived from the preceding command. |
| Body | Feet and engine origin, velocity, external impulse, support entity and base velocity, stance, ground contact, water level and active movement mode. |
| Follower | Route revision, segment cursor, progress, next mandatory action, last safe stop, current blocker, reservation, pending request and retry deadline. |
| Result | Moving, waiting, traversing, recovering, arrived, partial endpoint reached, failed or cancelled. Include reason, actual feet, final area and action outcome. |

Each server frame, validate the binding and order, read current contacts, select a steering target, generate the command, resolve motion and measure actual progress. Keep live traces and entity updates on the server thread. A lower steering frequency may reuse intent between updates. Consume elapsed time and button presses once. Invalidate expired intent after a pause or ownership change.

## Work sequence

### 3.1 Establish the player reference and physics owner

**Relevant files** — [entity plan](02-entity-lifecycle.md), [SDK movement loop](../../../sdk/hlsdk/pm_shared/pm_shared.c#L2917), [parity goals](../architecture.md#L224).

1. Build a future local test course with measured starts, turns, slopes, stairs, low beams, ledges and ladder exits. Record server build, map identity, movement settings, equipment speed cap, hull, frame times and starting pose.
2. Capture controlled player commands with before/after position, velocity, buttons, stance and support. Align by simulated time. Repeat player runs to establish tolerances for displacement, speed, timing and landing error before comparing NPCs.
3. Compare engine-integrated motion driven by velocity with controller-integrated swept movement on a disposable entity. Trace displacement before and after the engine frame. Check gravity, friction, relinking, touch events, moving platforms and player collision.
4. Select one owner of displacement per movement mode. Record where the engine applies forces and how ownership changes on a ladder or landing. Reject approaches that double gravity, bypass solids or depend on a client index.

**Exit check** — A stationary body stays supported. A single acceleration command and a free fall produce one measured integration per step. Record the selected strategy and first divergence from the player trace.

### 3.2 Generate commands and reproduce ground movement

**Relevant files** — [command layout](../../../sdk/hlsdk/common/usercmd.h#L25), [acceleration and walking](../../../sdk/hlsdk/pm_shared/pm_shared.c#L966), [friction](../../../sdk/hlsdk/pm_shared/pm_shared.c#L1177).

- Feed replay and autonomous commands through the same executor. Convert desired world velocity into forward and side components relative to view yaw. Clamp combined input to the active speed limit. Preserve separate travel, view and body directions.
- Match acceleration, braking, friction, reversal and movement speed under the reference profile. Allow deliberate walker and runner overrides. Keep knockback and platform velocity distinct from desired motion.
- Compare collision sliding and step-up candidates with the player result. Sweep the full hull, check overhead clearance, and verify the final support plane. Exercise seams, inside corners and slopes near the walkable limit.
- Bound catch-up work after long frames. Record time discarded or deferred. Verify that repeated steering updates cannot multiply acceleration or repeat a one-shot input.

**Exit check** — Forward, diagonal, reverse, stop and strafe-while-turning trials meet recorded tolerances. The NPC clears a legal step and stops against a step just above the limit.

### 3.3 Follow paths through portals and stop correctly

**Relevant files** — [path segments](../../../src/nav/nav_path.cpp#L17), [N4 corridors](../../navigation/phases/n04-pathfinding-smoothing.md), [route cursor references](../../navigation/reference-improvements.md#route-details-and-traversal).

- Project feet onto a bounded neighborhood of the current segment using floor height, area continuity and crossing direction. Handle repeated points, same-area routes and backward shoves. Keep one cursor per follower even for shared destinations.
- Aim through the usable portal interval from the current approach. Scale look-ahead with speed and braking distance. Cap it at tight turns, precise crossings, gaps and pending actions. Recheck any shortcut with current hull and floor queries.
- Slow before the goal. Require the correct floor, supported feet, position tolerance and acceptable speed for arrival. Report a reachable partial endpoint separately. Reacquire a route after a displacement that breaks corridor continuity.
- Accept an independently supplied facing target so Phase 4 can turn the view while the NPC follows the same corridor.

**Exit check** — On a switchback beneath a bridge, the follower stays on the lower route until the ascent completes. An offset door needs no unnecessary turn toward its center. A partial route never fires destination reached.

### 3.4 Execute crouching, jumping and directed drops

**Relevant files** — [duck and unduck](../../../sdk/hlsdk/pm_shared/pm_shared.c#L1897), [air control](../../../sdk/hlsdk/pm_shared/pm_shared.c#L1254), [jump](../../../sdk/hlsdk/pm_shared/pm_shared.c#L2448).

1. Approach the N5 entry region in the required stance and speed range. Check run-up, ceiling, landing space, temporary obstructions and the last safe stopping point.
2. Match player hull and eye transitions while crouching on the ground and in the air. Test the standing hull before release. Stay crouched under a beam and retry when clear.
3. Generate timed jump and duck inputs. Test held jump, release and re-press, ordinary jump and crouch jump separately. Match takeoff speed, air acceleration, collision clipping, apex and landing. Execute a deliberate drop by walking off its verified edge.
4. Once airborne, preserve physical motion through cancellation or retargeting. Apply legal air control and record the actual landing floor and impact speed. Revalidate support and recovery space before advancing the cursor. Pass impact information to Phase 5.

**Exit check** — A low beam blocks a standing jump. A compatible crouch jump succeeds on the same measured crate as the player. A missed landing triggers recovery from the actual floor. A walker lacking jump capability requests a detour.

### 3.5 Handle ladders and moving passages

**Relevant files** — [ladder movement](../../../sdk/hlsdk/pm_shared/pm_shared.c#L2033), [ladder builder](../../../src/nav/nav_file.cpp#L407), [runtime obstacles](../../navigation/phases/n07-runtime-obstacles.md).

- Approach the selected ladder face, claim capacity and verify mount alignment. Confirm contact before climbing. Test ascent, descent, side exits, blocked dismounts and loss of contact independently.
- Reserve the exit long enough to dismount. Check the destination hull and support before releasing the ladder. If blocked, wait within a limit, use another verified exit or retreat safely. Release intent on completion, failure, removal and timeout. A remaining body still prevents entry.
- For doors, issue an allowed use input or wait at a safe point. Check actual clearance before crossing. For moving supports, track relative motion, boarding, detachment and exit timing. Require explicit support for swimming or specialized traversal before selecting those routes.

**Exit check** — Two walkers queue at a ladder. Blocking the upper exit causes a controlled wait or retreat. A moving platform applies its displacement to a stationary NPC exactly once per elapsed interval and a closing door interrupts entry.

### 3.6 Handle local avoidance, stuck recovery and replanning

**Relevant files** — [N6 scheduling](../../navigation/phases/n06-async-lifecycle.md), [N10 traffic](../../navigation/phases/n10-tactical-queries-shared-routes.md), [avoidance experiments](../../navigation/modern-techniques.md#horde-routing-and-local-movement).

- Start with nearby actor queries, short hull sweeps, braking, side steps and bounded yielding. Keep avoidance inside supported space. Give human players room even if they keep moving straight. Compare predictive avoidance only after measuring the baseline.
- Track progress over elapsed time using commanded effort, displacement, route distance and blocker identity. Exclude queue waits, action preparation, external shoves and deliberate stops from stuck counts.
- Try a legal steering correction, back up to a verified point, retry an allowed interaction, then request a detour with a temporary directional penalty. Limit attempts and report the blocker when exhausted.
- Stagger requests, coalesce moving goals and reject stale results by handle, order, map and route generation. Defer ordinary reroutes during committed actions. Revalidate safety immediately when a blocker changes.

**Exit check** — Opposing walkers yield in a narrow passage. A deliberate queue produces no stuck event. A permanent barricade yields a detour or a bounded failure. A late path cannot restart a cancelled order.

### 3.7 Verify player demonstrations and capability approval

**Relevant files** — [N5 learning](../../navigation/phases/n05-movement-traversal.md#player-learning-contract), [N8 review](../../navigation/phases/n08-nav-generation-editing.md#player-learning-contract), [server learning](../../learning/player-navigation-learning.md#work-sequence).

- Use anonymous server aggregates to select difficult crossings for local reproduction. Keep controlled command recordings confined to the test course. A live server can contribute aggregate evidence without NPCs installed.
- Compare player replay with autonomous execution from varied legal starts. Record approach errors, input timing, blocked takeoff, contact loss and incorrect landing separately. A successful replay with a failed autonomous approach identifies a steering problem.
- Scope capability evidence to direction, profile, controller version and physics settings. Require local execution and N8 review for discovered links. Invalidate affected evidence when movement rules change.

**Exit check** — A demonstrated boost stays unavailable to a solo walker. A verified descent grants only that direction. Turning learning off restores the deterministic choice of legal routes.

### 3.8 Expose movement orders and run full-slot acceptance

**Proposed files** — `src/npc/movement/`, `src/integration/engine/`, `scripting/include/npc.inc` and `scripting/tests/npc_test.sma`.

- Define proposed Pawn operations for move-to, follow and stop. Specify arrival, partial completion, cancellation and failure outcomes. Revalidate handles after callbacks. Report a stuck episode once and finish each accepted order once while its owner remains active.
- Add planned admin views for feet, hull, desired and actual velocity, command buttons, portal, next action, blocker, wait reason and first replay divergence. Expose motion and stance events for animation, footsteps and later combat.
- Repeat the Phase 2 full-slot procedure on Windows x86 and Linux i386. Test individual and small-group runs, irregular frame times, NAV reload, owner unload, round reset, removal during traversal and map replacement. Check client identities, entity counts, outstanding paths and reservations after cleanup.

**Exit check** — Both platforms complete the course with all client slots occupied. Record per-action tolerances, failed scenarios and frame costs. Phase 6 owns horde capacity measurements.

## Acceptance matrix

| Scenario | Required result |
| --- | --- |
| Diagonal run and sudden reversal | Speed cap, braking distance and direction match the reference profile. |
| Strafe while turning toward a marker | Intended ground motion survives view rotation. |
| Vent with a low exit | Crouched hull clears the passage and standing waits for clearance. |
| Stair near an overhead beam | Step selection respects the full hull. |
| Bridge over a switchback | Route cursor remains on the correct floor. |
| Jump interrupted by a new order | The body lands physically before following the replacement route. |
| One-way drop and knockback | Actual landing and impact speed reach the controller. |
| Crowded ladder with a blocked exit | Safe waiting, bounded retreat and claim cleanup. |
| Door closes during approach | Stop or replan before collision. |
| Player blocks a narrow ledge | Yield without stepping into the void. |
| Reload during a pending request | Stale work cannot move the entity. |
| Full server and repeated removal | Stable client population and no leaked movement state. |

## Controller integration checks

Follow the [movement simulation](../movement-simulation.md) and [clock contract](../../runtime/simulation-scheduling.md#clock-contract). Compare a counter-strafe, an airborne duck, a two-plane collision and a knockback on a moving support at equal simulation times. Switch to a slower weapon before takeoff and expire a leap mid-flight. Confirm that capability loss invalidates future commitments and preserves one physical integration for the current step.

## Command parity and contact boundaries

Separate corridor selection, desired steering, ordered player-like commands, physical integration, authoritative contacts and recovery. Preserve multiple commands within one frame and one command across substeps using [measured timelines](../movement-simulation.md). Compare each distribution against its matching player trace.

Test diagonal starts, strafing reversal, duck jumps, conveyor takeoff, crouched landing, player contact, partial doors, ladder reversal and a push during takeoff. Repeat while firing, reloading and changing weapon speed at fluctuating frame rates. Apply [clearance checks](../../runtime/runtime-transactions.md#passage-ownership) after interruption.

## Phase 3 completion checklist

- [ ] Approved movement envelopes preserve input edges, contact order and single displacement ownership.
- [ ] Player and NPC movement traces use matching settings and documented tolerances.
- [ ] The controller executes one physical step per command and preserves independent facing.
- [ ] Every enabled traversal action passes both replay and autonomous tests.
- [ ] Arrival, partial progress, waiting, recovery and failure are distinguishable to Pawn.
- [ ] Full-slot, cancellation and cleanup tests pass on both target platforms.
- [ ] Phase 4 receives facing, steering, goal and progress controls. Phase 5 receives stance, velocity, contact and impact events.

**Start with 3.1.** Prove single-step motion, gravity and collision on the Phase 2 entity before tuning route following.

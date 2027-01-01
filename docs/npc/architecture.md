# NPC Core architecture and development roadmap

One Metamod-enabled AMXX module hosts NPC Core alongside navigation and learning. Begin with [Phase 0](phases/00-feasibility.md) to verify engine access and identify supported capabilities before committing to controller details. [Layered architecture](../architecture/layered-architecture.md)

Use the [review register](../architecture/architecture-review.md) and [implementation sequence](../implementation-sequence.md) to coordinate all 11 NPC phases with navigation. Verify the [engine adapter](../architecture/engine-integration.md) and [actor lifecycle](../architecture/system-ownership.md) first. Apply the [movement](movement-simulation.md), [combat](combat-integration.md) and [ability](abilities.md) contracts under the [shared scheduler](../runtime/simulation-scheduling.md). Use [replay evidence](../testing/testing-replay.md) for parity and capacity decisions.

**Status** — [Phase 0 trials](../testing/stage-0-results.md) are in progress. The first playable target is a melee zombie that hunts human players in CS 1.6 without consuming a player slot. The opt-in probes exercise host capabilities. The gameplay runtime and its public NPC API remain planned.

## First playable goal and capability gates

Use [one approved room](../navigation/certification.md) from Phase 0 through the first full-roster wave. Start with a non-client walker, add command-based movement, lawful pursuit, a dodgeable claw strike, return damage and a clean reset. A minimal Pawn test mode exercises this sequence within verified [round authority](../architecture/host-capabilities.md#round-authority).

- **Phases 0–3** establish hooks, command timing, individual ownership, placement and [transactional spawning](../runtime/runtime-transactions.md). Record verified traversal envelopes for each body and movement profile.
- **Phases 4–6** separate [observed knowledge](../runtime/information-boundaries.md) from contacts. Reserve complete strikes and measure [client and simulation capacity](../runtime/resource-admission.md) in clustered and dispersed waves.
- **Phases 7–10** extend the same actor and weapon services to armed zombies and humans. Gate tactics, delayed effects, conversion, custom modes and [learning](../learning/evaluation.md) independently. Publish the support matrix with the package.

## Goals and boundaries

- Run NPCs as ordinary GoldSrc server entities. Never create fake clients or reserve player slots.
- Make player-like movement and combat explicit goals for Phases 3–5. Compare the bot with a CS 1.6 player under matched inputs and server conditions. Tune pursuit, reactions, and skill separately from the physical simulation.
- Prioritize zombie gameplay, especially groups chasing the same player through doors, stairs, and narrow corridors.
- Support armed zombies, human allies, and human enemies through the same controller. Melee zombies should work without a firearm, inventory, or squad system.
- Give AMX Mod X plugins control over spawning, factions, objectives, and game rules. Keep frequent simulation work in C++.

Ordinary entities do not automatically inherit player movement, weapons, animation blending, scoring, or round participation. NPC Core must provide the required simulation and expose events for game modes. Native scoreboard entries and full CS objective rules are outside the first release.

## Architecture

```mermaid
flowchart TD
    Pawn[AMXX game mode] --> API[NPC natives and forwards]
    API --> Runtime[Combined module runtime]
    Hooks[Metamod hooks] --> Runtime
    Runtime --> Manager[NPC manager]
    Manager --> Controller[Per-NPC controller]
    Profiles[Profiles and capabilities] --> Controller
    Controller --> Senses[Perception and memory]
    Controller --> Brain[Decision making]
    Brain --> Intent[Movement, aim and attack intent]
    Intent --> Steering[Path following and local steering]
    Steering --> Nav[Shared NavMesh Core interface]
    Steering --> Command[Per-NPC command]
    Intent --> Command
    Command --> Motion[Movement and traversal]
    Command --> Combat[Melee and optional weapons]
    Motion --> Animation[Animation controller]
    Combat --> Animation
    Senses --> Engine[GoldSrc entity adapter]
    Motion --> Engine
    Combat --> Engine
    Animation --> Engine
```

### Module boundaries

| Component | Ownership |
| --- | --- |
| Shared NavMesh Core | One BSP and NAV snapshot, spatial queries, passage leases and pathfinding |
| NPC Core inside `navmesh_amxx` | NPC lifecycle, perception, decisions, movement, damage, combat and animation |
| Proposed `npc.inc` | Pawn-facing handles, commands, queries, and events |
| Game mode plugin | Waves, spawn locations, faction relationships, infection, rewards, round rules, and scripted objectives |

The combined module registers both host interfaces once. Metamod delivers engine events, AMXX binds Pawn calls, and the runtime schedules NPC and navigation services under one budget. NPC controllers use the internal navigation service with their own requests and cursors. [Service ownership](../architecture/layered-architecture.md#service-ownership)

### Autonomous player-style controller

The game mode assigns a profile, faction, and objective. Each NPC senses its surroundings, chooses a goal, follows a route, aims, and decides when to attack. Its controller generates ordered commands on the [simulation timeline](../runtime/simulation-scheduling.md), preserving multiple commands in a frame and commands spanning substeps. A test harness can supply the same command sequence to isolate movement and combat from AI decisions.

- **Command.** Carry elapsed time, view angles, forward, sideways and vertical movement, button state, and optional weapon selection. Track previous buttons for jump, use, and attack transitions. Express movement relative to the intended view so the bot can strafe while tracking a target. [GoldSrc command fields](../../sdk/hlsdk/common/usercmd.h#L25)
- **Execution.** Keep velocity, ground contact, stance, view offset, action timers, and weapon state with the NPC handle. Simulate movement against live geometry, resolve attacks from the resulting pose at the scheduled time, and update the entity and animation. Give each step one owner for applying motion so engine physics and the controller cannot integrate the same displacement twice.
- **Engine boundary.** Use the command fields as a reference for NPC Core. GoldSrc's `RunPlayerMove` takes a fake client. The slot-free controller needs its own movement and combat simulation with engine traces and entity updates. [Engine interface](../../sdk/hlsdk/engine/eiface.h#L212)

### Proposed source layout

```text
src/
  bsp/                 Existing map geometry
  nav/                 Existing navigation, plus route improvements
  amxx/                Combined module registration, native bindings and forwards
  npc/
    core/              Manager, handles, profiles, scheduler, controller, commands
    ai/                Perception, memory, blackboard, behavior selection
    movement/          Path follower, steering, traversal, stuck recovery
    combat/            Damage, melee, optional aim, weapons and grenades
    tactics/           Group spacing, threat, cover, squads, objectives
    animation/         Sequence cache, playback, attachments
  engine/              Shared GoldSrc, Metamod and optional game DLL adapters
  core/                Shared runtime, clock, scheduling, identities and events
  learning/            Observation, aggregation, persistence and policies
scripting/
  include/npc.inc      Public Pawn API
  npc_test.sma         Test commands and diagnostics
configs/npc/
  profiles.ini         Archetypes, capabilities and tuning
  weapons.ini          Optional weapon definitions
  settings.ini         Scheduling, budgets and diagnostics
```

## Profiles and capabilities

Compose each NPC from a profile, a faction, a behavior policy, and a set of capabilities. Faction controls who is friendly or hostile. The profile defines physical characteristics, senses, available actions, and animation mappings. Behavior chooses among legal actions. A model name or species must never determine whether an NPC can use a gun.

| Example profile | Movement and senses | Available attacks | Preferred behavior |
| --- | --- | --- | --- |
| Walker | Slow pursuit, sensitive to sound | Claw | Close distance and surround |
| Runner | Fast pursuit, jump where allowed | Claw or lunge | Intercept and pressure |
| Armed zombie | Zombie movement and perception | Rifle and claw | Fire at range, switch to melee up close |
| Human soldier | CS-style movement and vision | Rifle, sidearm, knife | Hold angles, seek cover, coordinate |
| Human survivor | Follow and evade | Optional pistol | Stay near an ally and retreat from crowds |

Tune health, armor, hull, speed, acceleration, attack reach, attack timing, field of view, hearing, memory, and reaction delay independently. Keep personality separate from skill. An aggressive NPC can have poor aim. Validate profiles at load time, including required animations, attack definitions, and compatible traversal abilities.

## Entity lifecycle and state

1. Allocate a stable NPC handle containing an index and generation. Keep the engine entity index separate so a reused edict cannot inherit stale commands.
2. Validate the profile, precached assets, spawn hull, floor, and nearby navigation area. Fail cleanly if the spawn is blocked or entity capacity is exhausted.
3. Create a non-client entity. Evaluate `info_target`, `MOVETYPE_STEP`, and `SOLID_SLIDEBOX` as starting points in engine tests. Verify collision with players, bullets, doors, and other NPCs.
4. Bind the entity to its controller. Store health, faction, current action, target memory, route, animation state, and optional weapon state per NPC.
5. On death, stop attacks and movement, notify the game mode once, release routes, and remove the body after the configured delay. Handle external entity removal as well.
6. On round reset, map change, or unload, cancel pending work, invalidate handles, and release owned entities and paths. Reject late results using the NPC generation, map generation, and request ID.

## Perception and decision making

Each NPC maintains a blackboard containing its current target, last seen and heard positions with timestamps, threat estimates, destination, route progress, current action, and optional cover, squad, and ammunition state.

- **Vision** uses a distance and field-of-view filter followed by live engine traces to visible body points. Account for moving doors and other actors. Add smoke awareness when required by a game mode.
- **Hearing** receives events for footsteps, gunfire, impacts, explosions, and doors. Record the sound location and confidence. A heard sound does not grant continuous knowledge of the source.
- **Memory** decays over time. After losing sight, investigate the last known position, search nearby, then resume the assigned objective. An explicit game mode override may provide a hunt destination.
- **Decisions** use a behavior tree for priorities and utility scores for competing choices. Apply action cooldowns and a target-switch threshold to prevent rapid oscillation.

### First zombie behavior

| Situation | Decision |
| --- | --- |
| Dead or incapacitated | Cancel pending attacks and stop steering |
| Attack already in progress | Advance wind-up, impact, or recovery according to interruption rules |
| Hostile in reach | Face the target and begin a melee attack |
| Visible hostile out of reach | Pursue a reachable approach position |
| Target lost | Investigate the last reliable sighting or sound |
| No credible lead | Follow the wave objective, patrol, or idle |

For groups, reserve short-lived approach positions around a target and steer apart locally. Release reservations when a target moves, dies, or becomes unreachable. NPCs behind the front line should seek another approach or wait instead of pushing the first row into a wall.

## Navigation and movement

Use global A* routes for long-range decisions and a local controller for physical movement. Separate facing from travel direction so an armed NPC can strafe while aiming.

### Existing navigation work to address

| Area | Planned improvement |
| --- | --- |
| Partial paths | In `src/nav/nav_path.cpp`, distinguish complete, partial, and failed routes. End a partial route at a reachable point. Never append an unreachable goal as a walkable final segment. Preserve existing Pawn API compatibility. |
| Traversal | Search explicit ladder links and carry jump, crouch, ladder, and drop requirements into route segments. Filter edges using the NPC's capabilities. |
| Smoothing | Use hull clearance and floor support checks. Preserve required traversal actions when skipping waypoints. |
| Concurrent searches | Move mutable search markers, costs, and parents into per-search storage before expecting parallel speedups. |
| Dynamic obstacles | Combine static BSP queries with live engine collision checks for doors, breakables, players, and other NPCs. |

The path follower should handle acceleration, braking, turning, stairs, slopes, crouching, jumps, drops, and ladders as supported by the profile. Replan when the target moves materially, a route becomes invalid, or progress stalls. Bound path requests across the whole horde.

For stuck recovery, first adjust steering, try lateral movement, check legal traversal actions, then inspect doors or breakables. If still blocked, replan with a temporary penalty on the failing connection. Avoid automatic teleportation. Distinguish a deliberate wait in a crowd from a persistent obstruction.

## Combat and animation

### Melee first

Each attack defines wind-up, impact time, reach, arc, damage, recovery, and interruption rules. At impact, validate the attacker and target again, check hostility, range, facing, and line of sight, and apply damage once. A player who dodges or closes a door during wind-up should be able to avoid the hit.

Use one damage pipeline for player-to-NPC, NPC-to-player, and NPC-to-NPC hits. Preserve attacker and inflictor identity. Test armor, hitgroups, friendly fire, death attribution, and compatibility with existing damage hooks. Let the game mode decide whether a hit infects a player or a kill grants rewards.

### Player-style weapons and optional ranged combat

Phase 5 uses a player-style knife and one optional rifle as combat references. Compare the knife against a player using the same attack. A zombie claw has its own reach, timing, and damage rules. Test those rules against the profile and verify that a dodge or obstruction can prevent a hit.

Use the same weapon logic for armed zombies and humans. Phase 4 establishes aim and tracking. Phase 5 checks ammunition, switching, reloads, fire rate, recoil, spread, and movement accuracy. Phase 7 expands the inventory, burst control, penetration, and weapon selection. Profiles decide when to shoot, close distance, seek cover, or switch to melee.

Add grenades, cover scoring, flanking, squad coordination, and objective handling after basic gunplay is reliable. Enable each behavior only for profiles that need it.

### Animation and audio

Cache sequence names per model and map actions to idle, walk, run, jump, crouch, attack, flinch, and death. Support custom zombie sequences alongside standard CS model sequences such as `run`, `ref_aim_ak47`, and `ref_reload_ak47`. Define fallback sequences for optional actions. Validate upper-body blending and weapon attachments on ordinary entities before promising player-model parity.

Drive attack sounds, footsteps, and visual effects from action timing. Gameplay owns the damage event so a looping or interrupted animation cannot duplicate hits.

## Scheduling and performance

Treat these frequencies as starting points for profiling.

| Work | Initial cadence |
| --- | --- |
| Engine physics and action deadlines | Every server frame |
| Movement steering and active aiming | 30–60 Hz, capped by server frame rate |
| Combat decisions | 10–20 Hz |
| Vision checks | 5–10 Hz |
| Tactical decisions | 2–5 Hz |
| Hearing and route requests | Event-driven, subject to budgets |

Keep engine calls, live traces, entity mutation, damage, and Pawn forwards on the main thread. Workers may search immutable navigation data and score tactical positions from snapshots. Stagger updates, cap path requests and traces per frame, and prioritize nearby combatants. Skip weapon and tactical work for profiles without those capabilities.

Run the [population matrix](../testing/testing-replay.md#population-and-network-matrix) through the initial 64-NPC target alongside players. Measure server frame time, path queue latency, traces per frame, edict usage including attachments and corpses, network traffic, and stuck rates at increasing populations. Establish supported limits from measurements.

## Proposed Pawn contract

| Purpose | Examples |
| --- | --- |
| Lifecycle and lookup | `npc_create`, `npc_spawn`, `npc_remove`, `npc_get_entity`, `npc_is_alive`, `npc_get_count` |
| Configuration | `npc_set_faction`, `npc_set_health`, `npc_set_model`, `npc_set_difficulty`, `npc_set_personality` |
| Orders | `npc_set_behavior`, `npc_move_to`, `npc_follow`, `npc_attack`, `npc_stop` |
| Optional capabilities | `npc_give_weapon`, `npc_reload`, `npc_play_animation` |
| Awareness | `npc_can_see`, `npc_get_enemy` |
| Events | `npc_on_spawn`, `npc_on_damage`, `npc_on_death`, `npc_on_enemy_spotted`, `npc_on_enemy_lost`, `npc_on_destination_reached`, `npc_on_stuck`, `npc_on_weapon_fire` |

Document NPC handles and engine entity indices distinctly. Return explicit errors for stale handles, unavailable capabilities, or invalid orders. Define which events allow cancellation and which report completed actions. Revalidate handles after callbacks that may remove an NPC.

## Development roadmap

The 11 NPC phases cover 92 milestones. Phase 0 verifies live engine assumptions alongside N1. Phases 1–5 form the first melee zombie release. The Phase 5 rifle is a reference case for armed profiles. A melee-only profile needs no inventory.

| Phase | Deliverable | Acceptance check |
| --- | --- | --- |
| [0](phases/00-feasibility.md) | Combined module and slot-free NPC feasibility | Run 0.1–0.16 for host, round and callback authority, full-slot creation, command timing, damage, client delivery, map approval and cleanup. |
| [1](phases/01-navigation.md) | Shared navigation interface and route correctness | A disconnected goal returns a reachable partial endpoint or failure. A standing hull cannot shortcut through a narrow opening. Existing navigation calls still work. |
| [2](phases/02-entity-lifecycle.md) | Entity lifecycle, profiles, collision, and basic Pawn commands | Spawn and remove zombies repeatedly with all client slots occupied. Player count stays unchanged, entity counts return to baseline, and stale handles fail safely. |
| [3](phases/03-movement-traversal.md) | Player-like locomotion, traversal, and recovery | Compare running, strafing, braking, crouch jumps, and ladders against player movement. A zombie follows a moving goal through stairs and doorways and recovers from blocked routes without teleporting. |
| [4](phases/04-perception-intelligence-pursuit.md) | Autonomous perception, pursuit, aiming, and group spacing | A bot tracks a visible target while strafing, investigates a sound, and stops tracking after memory expires. A group negotiates a choke point without pushing the first row into a wall. |
| [5](phases/05-combat-damage-animation.md) | Player-like combat, damage, animation, audio, and death | Compare the knife against player tests and certify the rifle separately for armed profiles. A zombie can chase, strike, miss a dodging player, take damage, and die. Each impact and death fires once. A wave resets cleanly. |
| [6](phases/06-horde-performance.md) | Horde performance and diagnostics | Attempt repeated waves at 16, 32 and 64 NPCs within the measured admission limits. Record frame time, edicts, path backlog, bandwidth, and blocked agents. Check cleanup across map changes. |
| [7](phases/07-weapons-ranged-combat.md) | Expanded weapons and ranged tactics | An armed zombie and a human share the Phase 5 weapon component. Both select weapons, reload, and respect cover. The zombie switches to melee at close range. |
| [8](phases/08-human-tactics-personalities.md) | Human tactics and personalities | A soldier can hold an angle, take cover, and coordinate while melee zombies retain their original behavior. |
| [9](phases/09-grenades-objectives-game-modes.md) | Optional grenades, advanced objectives, and game mode integration | Run a mixed-faction scenario with scripted objectives and verify that disabling optional systems leaves basic zombie waves functional. |
| [10](phases/10-compatibility-release.md) | Compatibility and release validation | Repeat regression and load tests on supported Windows and Linux servers, document limits, and verify the public Pawn API with example plugins. |

## Player parity checks for Phases 3–5

Use a local test server with a real player as the reference. Record a controlled sequence of commands and replay it through the NPC controller from the same starting pose, hull, velocity, equipment, and map state. Match the game DLL, movement settings, gravity, frame timing, and obstacle timeline. Record the first divergent step and the resulting error. Establish tolerances from repeated player runs before evaluating NPC results.

| Phase | Compare with the player | Autonomous bot check |
| --- | --- | --- |
| 3 — Movement | Compare position, velocity, stopping distance, ground contact, stance, jump apex, landing time, and ladder entry and exit. Include diagonal movement, changes of direction, stairs, slopes, low ceilings, and knockback. | Follow a route through a moving door. Stop at an unsafe crossing and recover or replan. Enable each traversal ability only after its movement checks pass. |
| 4 — Aim and pursuit | Compare view direction, body facing, eye height, and movement direction during strafing, turning, and crouching. Check that a turn while moving produces the intended world-space motion. | Acquire a visible target, track it while moving, and investigate its last known position after losing sight. Vary hidden movement while keeping observations identical. The bot should make the same decisions until new evidence arrives. |
| 5 — Combat | Compare attack timing, hit groups, armor loss, damage, ammunition, reload interruption, recoil recovery, and shot cadence. Check standing, moving, and crouched accuracy. Compare spread distributions over repeated shots when random seeds cannot be matched. | Test a melee dodge, a door closing during wind-up, a rifle burst from cover, and a switch to melee. Verify that death interrupts pending attacks and that each hit, death, and reward is attributed once. |

Run the autonomous scenarios with every player slot occupied. Record connected clients, NPC entity indices, frame cost, and any failed actions. Require the same client population throughout the test. Report parity by supported action and profile, with separate results for custom zombie abilities. [Full-slot lifecycle test](phases/02-entity-lifecycle.md#L125)

## Decisions to validate early

- Which entity configuration gives reliable player collision and damage callbacks on the supported game DLLs?
- Which hook configurations pass the Phase 0 single-attachment, frame and teardown checks on each platform?
- Which traversal abilities and animation sequences are available in the first zombie model set?
- What frame-time and network budgets are acceptable on the target server with a full player population?

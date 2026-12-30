# Phase 2 — Entity lifecycle, profiles, collision, and Pawn control

Reuse the [Phase 0](00-feasibility.md) entity probe and Phase 1 navigation service. The runtime tracks engine identities, NPC Core owns the actor lifecycle and AMXX tracks the requesting plugin. [Layered architecture](../../architecture/layered-architecture.md)

[Back to the NPC roadmap](../architecture.md#development-roadmap) · [Phase 1 navigation contract](01-navigation.md#proposed-result-contract)

**Planning only.** All NPC files, API names, settings, and tests below are proposals. Phase 1 is a design dependency. Its shared service and test results are still pending.

## Outcome

On a server with every client slot occupied, an administrator can spawn a stationary walker on a clear floor, inspect it, and remove it. Players see a model, collide with its body, and can trace a shot against it. No client connects or disconnects. After cleanup, the manager owns zero entities. An old NPC handle cannot affect another zombie, a player, or an unrelated entity that reuses the same engine index.

The walker is the first profile. A second fixture changes the model and faction while using exactly the same creation and cleanup path. This proves that human NPCs and armed zombies can share the foundation without requiring inventory or combat logic.

**Scope boundary.** Phase 2 includes spawn placement, passive engine physics, collision, trace detection, and administrative removal. Phase 3 adds locomotion. Phase 4 adds perception and pursuit. Phase 5 adds damage, attacks, death, and corpses. Removing an NPC in Phase 2 must never award a kill, trigger infection, or end a round.

## Current repository and Phase 1 handoff

| Evidence | Consequence for Phase 2 |
| --- | --- |
| [CMake](../../../CMakeLists.txt) builds a static navigation library and one AMXX module. The [Makefile](../../../Makefile) builds one Linux module directly. | Link NPC Core into the existing Metamod-enabled AMXX target. Keep one owner of loaded BSP and NAV data. |
| [Module configuration](../../../src/moduleconfig.h) declares the navigation module identity and four AMXX lifecycle hooks. [Engine callbacks](../../../src/amxx/amxx_api.cpp) are conditional on `USE_METAMOD`. | Prove engine access, precache timing, removal notifications, and shutdown order before allocating real entities. Merely defining callback functions does not wire the hooks. |
| [AMXX SDK header](../../../sdk/amxmodx/public/sdk/amxxmodule.h) includes `moduleconfig.h` and conditionally includes [extdll.h](../../../sdk/hlsdk/dlls/extdll.h). | The latter includes `archtypes.h`, which was not found in this checkout. Resolve the dependency with a compatible SDK source or verified include path. Treat this as a build risk pending a compile probe. |
| [Engine interface](../../../sdk/hlsdk/engine/eiface.h) exposes named entity creation, model assignment, hull tracing, entity lookup and removal. [Engine globals](../../../sdk/hlsdk/engine/progdefs.h) distinguish `maxClients` from `maxEntities`. | Budget server entities separately from players. Keep all engine calls on the main thread. |
| [Edict definition](../../../sdk/hlsdk/engine/edict.h) exposes `free`, `serialnumber`, and engine-managed private data. | Store identity independently of classname and validate the current edict on every access. Keep controller state outside game DLL private data. |
| [Existing demo](../../../scripting/navmesh_test.sma) loads maps and polls completions. [CI](../../../.github/workflows/build.yml) compiles every top-level Pawn source but lists navigation binaries explicitly. | NPC startup must work without the demo. Test packaging of the chosen binary layout, profiles, and Pawn include separately. |

Phase 1 supplies readiness, generation and a profile-aware point-validation query. Require a verified map pair and validated support before spawn. Recheck live occupancy through the engine adapter.

## Proposed ownership and state contract

| State | Entity and handle | Allowed operations |
| --- | --- | --- |
| Reserved | Valid handle, no edict | Set initial faction, inspect profile, attempt spawn, cancel |
| Spawning | Temporary entity may exist, hidden from public lookup | Internal setup only. Queue removal if a hook requests it. |
| Active | One verified non-client edict bound to one handle | Inspect, count, remove, and later issue movement orders |
| Suspended | Living actor awaiting revalidation | Retain binding and living count. Suspend navigation orders. |
| Dying or Corpse | Lethal transition committed in Phase 5 | Remove from living count and retain entity capacity until freed. |
| Removing | Public lookups fail immediately. Manager retains a private cleanup record. | Finish cleanup once, including any deferred engine work |
| Released | No owned entity or ticket. Old generation is invalid. | Reuse the slot only with a new generation |

An ordinary placement failure returns to **Reserved** after rollback so the caller can retry. Cancellation, map teardown, or loss of the owner invalidates the reservation. The convenience test command must cancel reservations it will not retry. Count living active and suspended NPCs in public gameplay totals. Count reservations, temporary entities, and pending removals separately in diagnostics and capacity checks.

## Work sequence

### 2.1 Prove engine access and startup order

**Relevant files:** [AMXX hook tables](../../../sdk/amxmodx/public/sdk/amxxmodule.cpp), [module configuration](../../../src/moduleconfig.h), [CMake](../../../CMakeLists.txt), [Makefile](../../../Makefile).

1. Reuse the [Phase 0 hook evidence](00-feasibility.md). Compile the SDK entry implementation once in `navmesh_amxx`. Verify both host interfaces bind the same runtime and that NPC setup runs once even when activation and Pawn map requests overlap.
2. Repeat the Phase 0 build checks with the production entity manager on Windows x86 and Linux i386. Verify SDK type sizes and the navigation-only configuration.
3. Record the observed order of module attachment, asset precaching, server activation, map readiness, first frame, plugin unloading, server deactivation, and module detach. Check the actual callbacks wired into the SDK, including external entity removal. Verify that the main-thread cleanup pass runs without a test plugin.
4. Separate asset readiness from navigation readiness. Precache during the legal map-loading window. Refuse spawn requests until the engine, profile assets, and matching navigation generation are ready. A late module load with uncached assets should report that a new map load is required.

**Exit check:** Both builds report one NPC manager and one navigation service. Missing dependencies produce an actionable error without spawning entities. The navigation demo still works independently.

### 2.2 Build the manager and prove stale-handle rejection

**Proposed files:** `src/npc/entities/npc_manager`, `src/npc/entities/npc_entity`, `src/integration/engine/entity_adapter`.

- Represent a Pawn handle as a positive 32-bit cell with slot and generation fields. Reserve zero for invalid handles. Document the slot limit and retire a slot before its generation wraps into a previously issued value. Never reset generation counters on a round or map change while old tokens could survive.
- Store the creating plugin's lifetime identity, profile reference, faction, state, world generation, engine index, and engine serial. Track navigation generation separately so a NAV reload cannot be mistaken for a new engine world.
- Maintain a reverse lookup from engine index to the verified binding. Reject worldspawn, indices in the client range, out-of-range indices, free or pending-removal edicts, serial mismatches, and stale bindings. Consult the [engine flags](../../../sdk/hlsdk/common/const.h) for client, fake-client, and removal markers.
- Keep entity access behind a small adapter so unit tests can simulate allocation failure, immediate index reuse, late callbacks, and external removal. Never use a classname, model, or edict index by itself as proof of ownership.
- Bound reservations per owner and globally. Reclaim them on cancellation, owner unload, or reset. Restrict mutation to the owning plugin by default. Permit read-only inspection by other plugins.

**Exit check:** A simulated entity is removed, its index is reused by an unrelated object, and a delayed command arrives with the old handle. Both the command and cleanup reject the stale identity. The replacement remains untouched.

### 2.3 Define minimal profiles and asset lifetime

**Proposed files:** `src/npc/profiles/npc_profile`, `configs/npc/profiles.ini`, `configs/npc/settings.ini`.

| Profile field | Phase 2 requirement |
| --- | --- |
| Profile ID and model | Unique ID, valid game-relative model path, successful precache, usable idle pose |
| Hull and origin | One supported standing hull, explicit local bounds and ground-to-origin offset shared with Phase 1 |
| Faction | Default value with a per-instance override. No built-in rule that all zombies attack humans. |
| Initial health | Positive validated metadata for future damage handling. Keep live damage disabled in this phase. |
| Movement capabilities | Match Phase 1's standing walker. Do not advertise crouching, jumping, or climbing before the controller supports them. |

Load profiles once per map, deduplicate model precaches, and retain immutable definitions until their instances are gone. Reject duplicate IDs, unsupported hulls, non-finite values, and missing assets with a profile-specific diagnostic. Keep valid profiles usable when one is invalid. Prevent runtime model changes from requesting new precaches. Use server-provided models for trials and document any required files.

**Exit check:** Two differently named profiles with different appearances and factions spawn through one factory. A missing model disables only its profile. Repeated spawns do not grow the precache list.

### 2.4 Validate placement, create the entity, and roll back failures

**Relevant files:** [engine functions](../../../sdk/hlsdk/engine/eiface.h), [entity fields](../../../sdk/hlsdk/engine/progdefs.h), [Phase 1 endpoint rules](01-navigation.md#proposed-result-contract).

1. Accept a finite foot position and yaw. Resolve a supported floor within the documented tolerances. Reject walls, voids, unsupported ledges, wrong floors, and partial or stale navigation results. Do not silently relocate a zombie to a nearby room.
2. Convert feet to the hull origin exactly once. Check live floor support, clearance, and occupancy using the profile hull. Include players, NPCs, and solid brush entities. Verify that the selected engine trace detects each category. Add explicit overlap checks where necessary.
3. Enforce the configured NPC limit and an engine entity reserve for normal gameplay before allocation. Count in-flight allocations and pending frees. Test low budgets with a simulated cap instead of exhausting a live server.
4. Evaluate `info_target` as the base entity. Verify the game DLL spawn call and its result before assigning the final model, bounds, and origin. Test `MOVETYPE_STEP` and `SOLID_SLIDEBOX` as initial candidates. Require an index above `maxClients` with no client flags. Never call fake-client creation or player initialization.
5. Recheck identity, actual bounds, occupancy excluding self, and map generation after engine callbacks. Commit the reverse lookup and living count together. Deliver the spawn event only after the binding is usable.
6. On failure, release only the temporary entity whose identity still matches, unwind bookkeeping, and suppress the spawn event. If removal is deferred, keep the pending allocation charged until confirmed free. Revalidate after a spawn listener removes the NPC.

**Exit check:** Try open ground, a low ceiling, a wall, stacked floors, a player, a closed door, and two requests at the same position in one frame. Only one request may claim a clear space. Inject failure after each allocation step and verify no leaked binding or entity.

### 2.5 Verify collision and cleanup under engine events

**Relevant files:** [AMXX lifecycle](../../../src/amxx/amxx_api.cpp), [SDK hook declarations](../../../sdk/amxmodx/public/sdk/amxxmodule.h), [edict definition](../../../sdk/hlsdk/engine/edict.h).

- Test the idle walker on flat ground and slopes. Check player approach from multiple sides, player and NPC overlap, standing stability, visibility from two clients, and line traces at the head, torso, feet, and just outside the body. Record model versus collision bounds. Trace contact is sufficient for Phase 2.
- Compare direct removal, deferred `FL_KILLME`, and removal by another plugin. Verify which removal and private-data hooks actually fire. Use a bounded main-thread identity check to catch missed notifications. Never free game DLL private data manually.
- Make removal idempotent. Invalidate public access first, detach reverse lookup, cancel owned navigation requests, and defer unsafe engine mutations until callbacks unwind. Distinguish a request to remove an owned entity from notification that the engine has already freed it.
- On a navigation-only reload, cancel old tickets, suspend navigation-dependent actions, and revalidate against the new generation. Preserve valid stationary entities. On world teardown, reject new requests and discard all world bindings before indices are reused.
- Let the game mode request an owner-scoped reset for a new round or wave. Verify individual plugin unload detection separately from global AMXX shutdown. Suppress callbacks into unloading plugins. If individual unload cannot be observed reliably, settle an explicit ownership and cleanup policy before release.

**Exit check:** Trigger removal from a spawn listener, repeat removal, reset a wave, reload NAV, unload the owner, and change maps. Each committed NPC leaves the living count once. Cleanup never removes an unrelated entity or sends a death event.

### 2.6 Expose the minimal Pawn API and run the full-slot test

**Proposed files:** `src/integration/amxx/natives/npc`, `src/integration/amxx/forwards/npc`, `scripting/include/npc.inc`, `scripting/tests/npc_test.sma`.

| Proposed operation | Contract to verify |
| --- | --- |
| `npc_create` | Reserve a profile for the calling plugin. Return a handle or zero with a specific error. |
| `npc_set_faction`, `npc_spawn` | Configure the reservation and attempt placement using feet and yaw. Report blocked, unavailable, invalid, or capacity failures distinctly. |
| `npc_get_entity`, `npc_from_entity` | Convert only verified active bindings. Return zero for players, unrelated entities, and stale handles. |
| `npc_is_alive`, `npc_get_count` | Query living state and living count, including suspended actors. Do not count reservations or pending removals. |
| `npc_remove`, `npc_remove_all` | Cancel a reservation or remove active NPCs within the caller's ownership. Repeated requests have no additional side effects. |
| `npc_on_spawn`, `npc_on_removed` | Notify once per committed transition while listeners are valid. Include a removal reason and pass the old handle only as an identifier after removal. |

Provide admin-only test commands for spawning at an aimed floor, inspecting a binding, removing one NPC, resetting the test owner's NPCs, and printing lifecycle counters. Validate parameters and bound batch sizes. Keep the test plugin optional. Document installation, profile loading, and error meanings. Update the future release packaging checklist to include profile files and the combined module artifact.

**Full-slot acceptance run**

1. Fill every client slot on a local server. Record connected user IDs, client count, maximum clients, live edict count, and manager counters in a stable round.
2. Spawn a walker and verify visibility, collision, trace hits, and a non-client index. Confirm that the same clients remain connected and no client hooks fired for the NPC.
3. Run 100 sequential spawn/remove cycles, then a small simultaneous batch within the configured reserve. Keep old handles and retry them after observed slot and edict reuse.
4. Wait for deferred frees. Compare owned entities and bindings with the baseline. Account for unrelated temporary game entities separately. Verify that failures, cancellations, and removals leave no reservations or tickets.
5. Repeat with the navigation demo disabled and with it enabled. Run the same checks on the supported Windows and Linux builds. Save versions, map, profile, placement coordinates, counters, errors, and event order.

**Exit check:** The test succeeds with no player-slot changes, stale mutations, duplicate notifications, or owned entity leaks. The 100-cycle run checks lifecycle reliability. Phase 6 establishes horde capacity.

## State extensions and entity policy

Adopt the [shared lifecycle](../../architecture/system-ownership.md#npc-lifetime) before implementing damage. Track living, runnable and allocated counts independently. Suspended living actors remain in wave counts. Timed freeze and immunity remain modifiers. Keep a corpse charged until the engine confirms removal. Test suspension during profile replacement, rejected owner transfer and cleanup of an externally removed entity. [Engine selection](../../architecture/engine-integration.md#entity-selection-experiment)

## Spawn failure injection

Apply [transactional spawning](../../runtime/runtime-transactions.md#actor-operations) and [resource admission](../../runtime/resource-admission.md). Inject a failure after reservation, identity allocation, creation, serial binding, model or hull setup, placement, controller initialization and each service registration. Verify reverse cleanup, no public active identity and no successful spawn event.

Delay physical removal while requesting a replacement. Retain entity capacity until confirmed release. Repeat with an owner unloading during activation, serial reuse and network capacity exhausted despite free edicts.

## Phase 2 completion checklist

- [ ] Every failed spawn reconciles the identity, entity, reservations, event count and service registrations.
- [ ] Both target builds prove the selected engine hooks, asset window, and service lifetime without depending on a demo plugin.
- [ ] Handle reuse, engine index reuse, owner isolation, rollback, and callback reentry pass deterministic tests.
- [ ] Two profiles share the same factory. Invalid assets and unsupported hulls produce actionable errors.
- [ ] Static and live placement checks agree on supported ground. Occupied and unsafe spawns fail without side effects.
- [ ] All client slots remain available to players. The full-slot run returns manager-owned resources to baseline.
- [ ] Round reset, navigation reload, external removal, owner unload, and map teardown each follow the documented cleanup policy.
- [ ] Phase 3 receives an active handle, verified entity binding, movement profile, foot-position conversion, and cancellation contract. No movement or combat code is required to pass Phase 2.

Reuse the Phase 0 engine-enabled build probe and add the simulated index-reuse test. They resolve the two highest-risk assumptions before a live zombie is created.

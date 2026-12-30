# Layered architecture for the combined Metamod-enabled AMXX module

**Architecture decision accepted. Implementation pending.** Ship one project module per server platform under the existing navmesh identity. Metamod hooks and AMX Mod X bindings live in the same binary. Internal C++ services run navigation, NPC simulation and learning. Pawn plugins define gameplay. The 12 navigation phases and 11 NPC phases cover 186 milestones across 23 plans.

Use the [decision register](architecture-review.md) and [delivery order](../implementation-sequence.md) across all 23 phases. The following contracts define implementation responsibilities.

| Area | Design documents |
| --- | --- |
| Host support | [Host capabilities](host-capabilities.md) · [Resource admission](../runtime/resource-admission.md) |
| Map approval | [Geometry conventions](../navigation/geometry-conventions.md) · [Navigation certification](../navigation/certification.md) |
| Decisions and effects | [Information boundaries](../runtime/information-boundaries.md) · [Runtime transactions](../runtime/runtime-transactions.md) · [Learning evaluation](../learning/evaluation.md) |
| Host access and identity | [Engine integration](engine-integration.md) · [System ownership](system-ownership.md) |
| Runtime | [Scheduling](../runtime/simulation-scheduling.md) · [Configuration](configuration.md) |
| NPC execution | [Movement](../npc/movement-simulation.md) · [Combat](../npc/combat-integration.md) · [Abilities](../npc/abilities.md) |
| Evidence | [Learning](../learning/architecture.md) · [Testing and replay](../testing/testing-replay.md) |

[NAV and BSP roadmap](../navigation/roadmap.md) · [NPC roadmap](../npc/architecture.md) · [Learning on live servers](../learning/player-navigation-learning.md)

## Runtime structure

```mermaid
flowchart TB
    Game[GoldSrc engine and game DLL] <--> Meta[Metamod]
    Scripts[Pawn game modes and admin plugins] <--> Host[AMX Mod X]
    subgraph Module[navmesh_amxx]
        Hooks[Metamod hooks and engine adapters]
        API[AMXX natives and forwards]
        Runtime[Shared lifecycle, clock and scheduling]
        Nav[BSP and navigation]
        Actors[NPC simulation]
        Learning[Learning and evaluation]
        Hooks <--> Runtime
        API <--> Runtime
        Runtime --> Nav
        Runtime --> Actors
        Runtime --> Learning
        Actors --> Nav
        Learning -->|Approved policy snapshots| Nav
        Learning -->|Approved policy snapshots| Actors
    end
    Meta <--> Hooks
    Host <--> API
```

The box represents one loadable project binary. The arrows describe calls and data flow. AMXX and Metamod are host dependencies. The combined module has one SDK entry implementation, one module identity and one runtime instance. Both attachment paths report readiness to the same lifecycle coordinator. Verify actual host callback order on each supported build.

| Boundary | Responsibilities | Evidence to verify |
| --- | --- | --- |
| Metamod and engine adapters | Observe map, frame, entity, movement and sound events. Execute live traces, entity changes and supported game DLL operations on the server thread. | Record which hooks fire, in which order, including during shutdown. Probe optional ReHLDS and ReGameDLL capabilities independently. |
| Internal C++ services | Own snapshots, algorithms, NPC controllers, event ordering, simulation time, queues and budgets. | Run core tests with synthetic snapshots and engine adapters. Recheck engine-dependent results on live servers. |
| AMXX bindings | Register natives and forwards, translate Pawn cells, validate parameters and ownership, expose capabilities and deliver events. | Load existing navigation plugins and new NPC plugins together. Check default arguments, handles and callback reentry. |
| Pawn scripts | Select profiles, waves, objectives, faction relationships, infection, rewards and admin controls. | Unload one plugin during a wave and verify only its resources retire. |

## Service ownership

| Resource | Authority | Consumer agreement |
| --- | --- | --- |
| World and actor identity | Runtime tracks world generation, engine index and serial, client connection lifetime and plugin owner lifetime. | NPC handles carry their own generation. Every delayed operation checks its applicable identities. NPCs use ordinary entities outside client slots. |
| BSP and NAV | NavMesh Core publishes one coherent map snapshot with graph and obstacle revisions. | NPCs, Pawn and offline queries use the same query semantics. Runtime callers retain revisioned results or scoped read access. |
| Routes and shared fields | NavMesh Core owns request state, search data, actions and field caches. | Each controller owns its progress cursor and final approach. Group sharing respects permissions, profile, knowledge and costs. |
| Obstacles and passages | Engine adapters collect changes. N7 owns the obstacle overlay and one passage reservation registry. | NPC Core requests, renews and releases leases. Search estimates availability. NPC Core separately owns attack positions and squad assignments. |
| Perception | N9 provides candidate and trace evidence. NPC Core owns recognition, memory and decisions. | Game-mode spawn checks can consider all relevant players. Individual NPC decisions receive only permitted knowledge. |
| Movement and combat | NPC Core generates commands and owns each NPC's action timeline. The engine adapter executes verified live operations. | Choose one displacement owner per mode and one health authority per victim. The game DLL owns player health through verified paths. NPC Core owns NPC health. |
| Learning | Learning Core owns observation buffers, aggregate storage and approved policy revisions. | Navigation and NPC services consume compatible immutable policies. A server may learn from humans with zero NPCs. |
| Rules and outcomes | Pawn owns custom mode rules. Verified native objectives use their declared game DLL authority. | Publish a single result per committed outcome. Revalidate identity after callbacks and preserve attribution across deferred removal. |

## Internal interfaces and public API

- Compose services at startup with explicit C++ dependencies. The navigation service supplies readiness, point validation, revisioned routes, traversal checks, submit, cancel, result access and release. Test doubles implement the same contracts. Remove cross-binary provider discovery from the implementation sequence.
- Keep engine pointers and AMXX state inside their adapters. Pass validated identities, immutable inputs and bounded results to workers. A worker cannot call the engine, mutate an entity or dispatch Pawn.
- Keep existing navigation names, include entry point and documented compatibility behavior. Add capability and API version queries, separate from map readiness. Keep legacy global path clearing scoped to legacy published paths. New handles belong to the creating plugin lifetime. Internal requests have independent ownership.
- Keep one AMXX registration path for BSP, navigation, NPCs, learning and diagnostics. Group declarations under the existing navmesh.inc and proposed npc.inc, learning.inc and diagnostics.inc. Document optional-native loading before plugins use an optional family.
- Prefer high-level Pawn orders and bounded status reads. Distinguish synchronous rule decisions from post-commit notifications. Define cancellation, defaults and reentrancy for each rule hook. Dispatch outside locks and defer unsafe nested mutations.

## Lifecycle and frame ownership

1. **Attach.** Initialize the coordinator once. Record AMXX and Metamod readiness separately. Validate hook tables and register each native and forward once in its legal window. Expose unavailable capabilities with reasons. Disable dependent live work on incomplete startup.
2. **Precache.** Load validated profiles and precache required assets during the legal map window. A late attach with missing assets waits for the next map before enabling those profiles.
3. **Activate.** Establish the world generation. Route automatic and explicit loads through N1. Reconcile equivalent startup requests from the demo and activation hook. Distinguish these from intentional reloads. Check world identity before enabling strict movement or spawning. Publish readiness before callbacks.
4. **Run.** The verified Metamod frame hook advances the runtime once per engine frame. Share a clock and frame budget across N6 and NPC Phase 6. Capture live events, apply hard invalidations, validate queued results, advance decisions and due actions, commit events, and service bounded optional work. Respect actual pre/post physics callback timing. Verify ordering with a recorded frame trace.
5. **Legacy polling.** Keep nav_process_async callable. Route it through the same guarded completion queue and per-frame allowance. It cannot advance NPC time, restart a budget or dispatch recursively. Test multiple callers and the absence of any Pawn polling.
6. **Reload.** Preserve the active snapshot on failed same-world replacement. Invalidate affected routes, handles and learning matches on successful replacement. Suspend and revalidate affected NPC orders. A round reset retires round-owned state. A plugin unload retires that owner's work. A world change retires all world bindings.
7. **Detach.** Stop admission and deliveries to retiring consumers. Release live claims and owned entities while engine access is valid. Cancel and join workers before releasing snapshots. Finish bounded persistence and dispose of runtime services once even when both detach callbacks fire. Test partial startup and repeated teardown.

## Proposed source layout

See the [source layout guide](source-layout.md) for current paths, dependency rules and migration checks.

| Location | Role |
| --- | --- |
| src/core/ | Portable math, geometry, containers and file utilities. |
| src/runtime/ | Runtime composition, identities, clock, events, configuration, job budgets, diagnostics and replay support. |
| src/integration/engine/ and src/integration/metamod/ | GoldSrc adapters, hook handlers and capability-gated ReHLDS and ReGameDLL integrations. |
| src/bsp/ and src/nav/ | Existing portable geometry and navigation services, with shared map ownership. |
| src/npc/ | Lifecycle, movement, perception, decision making, combat, abilities, animation, squads and tactics. |
| src/learning/ | Collection, classification, validation, persistence, policy and evaluation. |
| src/integration/amxx/ | One module entry and binding layer with native and forward groups for all services. |
| scripting/, configs/, tests/ and tools/ | Pawn contracts, optional plugins, settings, profiles, fixtures and standalone analysis. |

These are proposed responsibilities. Existing source links in the plans refer to the current checkout. Move files incrementally with the owning change. Keep portable code usable by the standalone laboratory.

## Build and deployment

Retain the existing platform names, `navmesh_amxx.dll` for Windows x86 and `navmesh_amxx_i386.so` for Linux i386. Package one project module for the selected platform. Use one verified AMXX loading path for Metamod integration. Avoid registering the same binary independently a second time. Confirm loader behavior and dependencies in a clean server installation before publishing instructions.

| Configuration | Purpose | Required checks |
| --- | --- | --- |
| Combined server build | Default deployment with NPC functionality configurable. | One SDK glue translation unit, both host entry sets, one runtime, one navigation snapshot per revision and one automatic frame owner. |
| Navigation-only use | Run the combined build with NPC simulation disabled. A reduced build may omit NPC code under the same module identity. | Existing navigation plugins and configured human observation work independently. Report omitted features explicitly. Install only one variant. |
| Portable core build | BUILD_AMXX_MODULE=OFF for offline tests and tools. | Exercise deterministic algorithms with injected inputs. Record live-only cases separately. |

The current [CMake target](../../CMakeLists.txt#L65), [Makefile](../../Makefile#L19) and [SDK hook table](../../sdk/amxmodx/public/sdk/amxxmodule.cpp#L418) establish the starting point. Future work must verify the SDK include chain, including the [archtypes.h dependency](../../sdk/hlsdk/dlls/extdll.h#L49), Metamod configuration, exports and actual dispatch. A compiled binary alone cannot establish these capabilities.

## Integration checkpoints

- **[NPC Phase 0](../npc/phases/00-feasibility.md)** — Run the ten feasibility experiments alongside N1. Record host wiring, engine limits and fallback decisions before selecting live NPC adapters.
- **N1, N6 and NPC 1–2** — Prove combined attachment, map readiness, duplicate polling protection, slot-free entity access and cleanup on both platforms. Run with and without the demo.
- **N2–N5, N7–N10 and NPC 3–5** — Compare shared navigation decisions with actual movement, perception and combat. Mark controller-dependent cases pending until the matching live phase.
- **NPC 6–9** — Repeat workloads with optional services off and on. Verify one budget, one damage event per committed impact and one owner per objective.
- **N11, N12 and NPC 10** — Exercise two Pawn owners, callback-triggered reload, optional features, clean installation, upgrade and rollback. Verify the archive contains one project binary per supported platform and matching public includes.

# Phase 0 — Combined module and slot-free NPC feasibility

[Layered architecture](../../architecture/layered-architecture.md) · [NPC roadmap](../architecture.md#development-roadmap) · [N1 baseline](../../navigation/phases/n01-loading-validation.md) · [NPC Phase 1](01-navigation.md)

**In progress.** The [automated trials](../../testing/stage-0-automation.md) and [Windows HLDS results](../../testing/stage-0-results.md) supersede the initial simulated baseline. See the [0.1 simulated host results and outstanding live trials](../../testing/stage-0-baseline.md#01-combined-host-probe), [0.2 entity trial](../../testing/stage-0-baseline.md#02-slot-free-entity-trial) and [0.3 model trial](../../testing/stage-0-baseline.md#03-model-trial). The Windows lab covers two waves, pause and resume of a legacy listener, async timing and strict rejection. Individual owner retirement and human trials remain open. The combined module is the selected architecture. This phase establishes which host hooks, entity settings and adapter paths can support it. Record observed results per server configuration before committing to controller details.

## Outcome

On a local server with every client slot occupied, an operator can load one Metamod-enabled AMXX module, verify one automatic frame callback, create an ordinary entity, display a model, move it across a short course, trace and exchange damage, and clean it up. The existing navigation demo can run alongside the experiment. A second run with the demo absent proves that the module owns its lifecycle.

Use scripted commands and a small controlled course. Full pathfinding, autonomous pursuit and production weapons belong to later phases. Keep test instrumentation opt-in and record which pieces are candidates for reuse.

## Evidence and test matrix

| Dimension | Record |
| --- | --- |
| Build | Commit, compiler, target architecture, SDK provenance, enabled adapter features, artifact digest and exported entry points. |
| Host | Windows x86 or Linux i386, engine, game DLL, Metamod and AMXX versions, optional extension APIs, plugin list and load order. |
| World | Map fingerprint, model and sequence set, movement settings, frame timing, maxClients, occupied slots, entity capacity and reserve. |
| Trial | Trigger, expected callback order, actual order, one runtime identity, owner generation, entity index and serial, before/after counters and first divergence. |
| Decision | Passed, failed, blocked or unsupported with reason, affected feature, alternative to test and downstream owner. |

Start with one fully identified server configuration per platform. Record additional HLDS, ReHLDS, original game DLL and ReGameDLL combinations separately as available. Require direct evidence for each advertised combination. Test optional integrations enabled and absent to catch accidental dependencies.

## Work sequence

### 0.1 Prove combined loading and frame ownership

**Relevant files** — [module configuration](../../../src/moduleconfig.h#L24), [SDK Metamod entry](../../../sdk/amxmodx/public/sdk/amxxmodule.cpp#L2274), [AMXX entry](../../../sdk/amxmodx/public/sdk/amxxmodule.cpp#L2473), [frame hook table](../../../sdk/amxmodx/public/sdk/amxxmodule.cpp#L418).

1. Check the SDK include chain, including archtypes.h, calling conventions, hook declarations and 32-bit dependencies. Build one project target per platform through the supported build paths. Verify both host entry sets and one copy of SDK glue.
2. Start from a clean installation. Record the actual attach order, registration window, precache window, activation, frame calls, deactivation and both detach callbacks. Associate each callback with the same runtime identity.
3. Verify the legacy navigation include and a minimal Pawn consumer. Exercise absent demo, manual polling, repeated polling and reload from a callback. Count simulation steps, completions and forward registrations.
4. Simulate partial startup and missing hooks. Fail dependent services with a diagnostic. Reject a second runtime initialization and clean up resources from the first successful stages.

**Exit check** — One installed module publishes its AMXX bindings and receives automatic Metamod frames. One engine frame advances the runtime once. Shutdown leaves no active worker or callback into retired storage.

### 0.2 Prove slot-free creation and removal

**Relevant files** — [entity allocation](../../../sdk/hlsdk/engine/eiface.h#L132), [entity identity](../../../sdk/hlsdk/engine/edict.h), [Phase 2](02-entity-lifecycle.md).

- Record client IDs and current entity counts before spawning. Create a controlled non-client entity on verified ground. Start with info_target and validate the game DLL spawn result before binding the final model, bounds and origin.
- Require a live index above maxClients, matching serial and no client flags. Observe client hooks, player count and both human observers during allocation and removal.
- Test failed placement, external removal and reuse of the same index. Keep deferred frees charged until confirmed. Simulate a low reserve with a test cap.

**Exit check** — Every client remains connected, an old handle fails after reuse and the owned entity count returns to baseline. Any path that consumes a client slot fails the baseline.

### 0.3 Verify model loading and rendering

**Relevant files** — [studio model data](../../../sdk/hlsdk/engine/studio.h), [entity fields](../../../sdk/hlsdk/engine/progdefs.h#L117).

- Use operator-provided test assets with known idle and movement sequences. Record precache timing and deduplication. Test a missing model and an attempted late precache.
- Compare an ordinary model and a player-style model at the same origin from two clients. Check scale, orientation, floor alignment, eye position, model bounds and visibility after leaving and reentering the area.
- Record supported model requirements, fallback idle behavior and the reason a profile must remain unavailable.

**Exit check** — Both clients see a stable body in the intended position. A failed optional model leaves other profiles and navigation usable.

### 0.4 Choose collision and interaction settings

**Relevant files** — [engine constants](../../../sdk/hlsdk/common/const.h#L72), [trace functions](../../../sdk/hlsdk/engine/eiface.h#L140), [N2 collision](../../navigation/phases/n02-bsp-contents-collision.md).

- Evaluate MOVETYPE_STEP and SOLID_SLIDEBOX as initial candidates. Record exact hull bounds, origin offsets, flags, collision filters and relinking behavior.
- Move a player into the entity from several directions, then move the entity into a player and another NPC. Check stairs, walls, slopes, doors, triggers, player clips and monster clips. Record which side receives touch events.
- Separate physical blocking, trigger eligibility and ray detection. Verify that a non-solid trigger cannot become a floor and that live occupancy prevents overlapping spawns.

**Exit check** — Publish a collision matrix with observed behavior for each actor pair. Unexpected pass-through, persistent embedding or duplicate touch effects require another configuration before enabling that interaction.

### 0.5 Select the movement integration strategy

**Relevant files** — [RunPlayerMove](../../../sdk/hlsdk/engine/eiface.h#L213), [player-indexed movement state](../../../sdk/hlsdk/pm_shared/pm_shared.c#L115), [Phase 3 movement](03-movement-traversal.md).

- Feed a short sequence of forward, side, stop and jump commands to the test controller. Record reference player movement with matching initial conditions. Keep all NPC scratch state indexed by the NPC lifetime.
- Compare velocity-driven engine motion and controller-driven swept motion. Capture before and after engine physics, actual displacement, gravity, support changes and touch callbacks. Verify a stationary body, a fall, a stair and a moving support.
- Vary frame duration, inject one delayed frame and compare end positions at equal simulation times. Identify the owner of displacement and external velocity in each configuration.

**Exit check** — Select a strategy with one physical integration per step, reliable ground contact and bounded divergence. Record limitations for Phase 3. A dependency on fake-client movement or client-indexed scratch data fails the slot-free requirement.

### 0.6 Establish trace and hit-group fidelity

**Relevant files** — [trace results](../../../sdk/hlsdk/engine/eiface.h#L74), [model hitboxes](../../../sdk/hlsdk/engine/studio.h#L70).

- Place known rays through the head, torso, limbs and empty space around the model. Repeat facing different directions and during crouch or idle transitions.
- Compare the engine trace with the expected model region and the pose visible to both observers. Include a brush or player between the ray origin and the NPC.
- Record generic versus region-specific hits and any differences with a player reference. Identify where historical pose testing or a separate hitbox resolver is required.

**Exit check** — Nearest obstruction and body contact are reliable. Document supported hit groups per model. Restrict precision damage claims to verified cases.

### 0.7 Trace damage, death and removal ownership

**Relevant files** — [damage callbacks](../../../sdk/hlsdk/dlls/cbase.h#L171), [Phase 5 combat](05-combat-damage-animation.md).

- Run one controlled player-to-NPC hit, one NPC-to-player hit and one NPC-to-NPC hit. Record trace, pre-damage, health delta, armor delta, attacker, inflictor and downstream notification order.
- Repeat with a cancelled hit, two simultaneous contacts, lethal damage and removal inside a callback. Inspect whether engine and optional game DLL adapters observe the same event.
- Select one authority per victim type. Identify unavailable hooks and supported alternatives. Verify removal without death awards and ownership cleanup when a listener unloads.

**Exit check** — Each baseline direction can produce exactly one intended health change. A blocked hit leaves health intact. A lethal outcome fires once. Record missing compatibility with additional game-mode hooks separately.

### 0.8 Verify animation, attachments and sound

**Relevant files** — [engine attachments](../../../sdk/hlsdk/engine/eiface.h#L194), [sound emission](../../../sdk/hlsdk/engine/eiface.h#L138), [Phase 4 hearing](04-perception-intelligence-pursuit.md).

- Play idle, movement, attack and death sequences. Attempt independent gait and aim blending. Document a full-body fallback for models with limited support.
- Test one attachment during motion, model replacement and removal. Record entity overhead and verify cleanup. Check sounds from two client positions and capture the actual event source.
- Restart or skip an animation frame during a scripted impact. Verify that playback cannot duplicate damage or create a second hearing event.

**Exit check** — Both observers see coherent transitions. One committed cue generates one expected event. The capability report describes which presentation features need a fallback.

### 0.9 Verify transmission and late visibility

**Relevant files** — [entity packing hook](../../../sdk/hlsdk/engine/eiface.h#L481), [N9 visibility](../../navigation/phases/n09-visibility-surface-data.md).

- Observe one NPC from clients in different rooms. Cross visibility boundaries, close and reopen a door, and move back into view during an action. Record what each client receives and displays.
- Test a late-joining observer in a separate run with a free connection slot. Recheck existing observers with a full roster. Exercise entity removal and immediate index reuse.
- Measure ordinary entity and attachment transmission with diagnostics disabled and enabled. Record missing instrumentation and approximate measurements explicitly.

**Exit check** — Clients recover the correct current pose and identity after visibility changes. A retired actor leaves no persistent body or attachment. Capture discrepancies for Phase 5 and Phase 6.

### 0.10 Establish an initial load baseline and handoff

**Relevant files** — [Phase 6 performance](06-horde-performance.md), [Phase 10 release](10-compatibility-release.md).

- Compare the game alone, the combined module with NPCs disabled, one stationary entity, one moving entity and a small group within reserve. Include navigation requests and an optional human observation trial.
- Record actual population, frame-time distribution, engine calls, queue age, worker state, entity counts, memory and available network counters. Repeat with the demo absent, then with multiple Pawn callers.
- Rotate maps, unload the test plugin, restart the server and compare equivalent idle states. Keep early measurements separate from supported horde limits.

**Exit check** — Publish the measured baseline, supported adapters, failure traces and unresolved decisions for each tested configuration. Phase 1 receives validated lifecycle assumptions. Phases 2–6 receive the corresponding live experiment results.

### 0.11 Audit hook results with neighboring plugins

**Reference** — [Hook audit](../../architecture/host-capabilities.md#hook-audit) and [existing conditional callbacks](../../../src/amxx/amxx_api.cpp#L188).

- Compare hook exports, calling conventions, pre/post registrations and return conventions with actual invocation traces. Exercise early returns with missing world data and unavailable services.
- Run an observer before and after the module. Reverse their order. Verify the original outcome, explicit Metamod result, one runtime and one automatic frame. Repeat partial attach, double polling and both detach orders.

**Exit check** — Each path preserves the declared result and original call count. A missing mandatory hook blocks the dependent host path.

### 0.12 Compare command timing against player movement

**Reference** — [Command and physics trials](../../architecture/host-capabilities.md#command-and-physics-trials).

- Record world epoch, actor lifetime, frame, command ordinal, elapsed milliseconds, button edges, support, pose and deadlines on a controlled course.
- Hold elapsed time constant while varying command grouping and frame rate. Include press and release within one frame, jump on landing, counter-strafe, duck and recoil. Compare each run with its corresponding player reference.
- Compare velocity ownership with controller-owned sweeps. Identify missed intermediate contacts and double integration.

**Exit check** — One owner per mode reproduces the approved command envelope. Mark unsupported timing cases explicitly and pass fixtures to Phase 3.

### 0.13 Establish native round authority

**Reference** — [Round authority](../../architecture/host-capabilities.md#round-authority).

- Exercise empty opposition with a live non-client actor, elimination, disconnect, timeout, objective completion and forced restart. Record native decisions alongside Pawn events.
- Attempt two scripted waves inside one native round. Repeat without optional extensions and check scores, restart timing and cleanup.

**Exit check** — Each mode has one verified outcome authority. Withhold incompatible custom modes without introducing fake clients.

### 0.14 Probe concentrated replication and prediction

**Reference** — [Concentrated room trial](../../runtime/resource-admission.md#concentrated-room-trial).

- Compare a bounded cluster with dispersed ordinary test entities. Include map objects, an adjacent plugin, moving collision, animation changes and removal bursts.
- Compare server intent with received poses and movement corrections for near, distant and joining observers. Run late joining separately from full-roster tests.

**Exit check** — Record the tested envelope, first discrepancy and missing instrumentation. NPC 6 must repeat with active actors before publishing a horde limit.

### 0.15 Prove owner retirement and reentrant delivery

**Reference** — [Delivery boundaries](../../runtime/runtime-transactions.md#delivery-boundaries).

- Establish the forward registration window and valid ID range including zero. Verify float transport, optional imports and loading of a precompiled consumer.
- Have one listener request clear and reload while another reads the same broadcast. Attempt nested polling. Pause, unload and replace one owner while another has pending work.

**Exit check** — No recursive delivery, stale read or cross-owner mutation occurs. Restrict scoped callbacks if individual retirement cannot be proven.

### 0.16 Establish the authored-map approval path

**Reference** — [Bootstrap an authored map](../../navigation/certification.md#bootstrap-an-authored-map).

- Prepare a reviewed fixture with exact inputs, one valid floor, a disconnected layer and expected failures for zero metadata, mismatched sources and equal-size replacement.
- At Stage 0 record the approval procedure and pending checks. Complete the live N2 and N3 comparisons in Stage 1. A test-only probe confers no production permission.
- Verify an approved stationary placement without N8. Keep candidate controller actions isolated until their own trials pass.

**Exit check** — Before NPC 2, an operator can reproduce a strict placement decision and reject changed inputs without the generation toolchain.

## Player learning contract

Use controlled test participants and local fixtures. Test a single post-movement observation source with NPC simulation disabled. Verify that manual polling does not double-count movement, and that disconnect, map change and reused client indices break continuity. Keep scripted NPC commands and reference captures out of the production human evidence store. Apply the [learning operating modes](../../learning/player-navigation-learning.md#operating-modes) to later live trials.

## Acceptance and fallback decisions

| Finding | Decision |
| --- | --- |
| Duplicate initialization or missing automatic frame delivery | Resolve host wiring before live NPC simulation. Portable NAV work can continue. |
| Entity consumes a client slot or cleanup touches a reused entity | Reject the entity path and repeat allocation and lifetime trials. |
| Double gravity or missed solid collision | Revisit motion ownership and repeat the course. |
| Generic hits only | Label the limitation and defer hit-group parity until verified. |
| Missing optional weapon attachment or advanced blending | Record model-specific fallbacks and repeat the melee case. |
| Duplicate damage, client loss or unsafe teardown | Block the affected live configuration until corrected. |
| Unavailable optional host extension | Disable dependent features and retest the base module. |

## Evidence required for architecture selection

Use the [host matrix](../../architecture/engine-integration.md#host-matrix). Include a player standing on an NPC, a changed collision filter and a callback from an optional damage plugin. Probe what compensation the host already applies before considering [historical hit evaluation](../combat-integration.md#historical-contact-experiment). Record limitations for unavailable functionality and reproducible first failures for required cases. Feed results into the [review register](../../architecture/architecture-review.md).

## Phase 0 completion checklist

- [ ] Trials 0.11–0.16 have evidence or a named blocked capability. Repeat the authored-map gate after N2 and N3.
- [ ] Both target platforms have recorded build, loader and hook results.
- [ ] A full roster survives entity allocation, removal and reuse.
- [ ] Collision and movement have an explicit owner and reproducible reference course.
- [ ] Damage, hit groups, presentation and client visibility have measured support boundaries.
- [ ] Navigation and human observation run independently of NPC simulation.
- [ ] Resource baselines and unresolved cases are assigned to later phases.

**Start with 0.1.** Verify the shared runtime and frame path before interpreting results from any entity experiment.

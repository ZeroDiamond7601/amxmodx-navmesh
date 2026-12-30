# Phase 10 — NPC compatibility and release validation

Test the exact combined artifact with navigation alone, human observation, and full NPC simulation. Verify both host entry paths, one runtime, one automatic frame owner and no duplicate registrations. [Layered architecture](../../architecture/layered-architecture.md)

[NPC roadmap](../architecture.md#development-roadmap) · [Phase 9](09-grenades-objectives-game-modes.md) · [Player learning](../../learning/player-navigation-learning.md#work-sequence) · [NAV release plan](../../navigation/phases/n12-release-verification.md)

**Planning only.** This is the proposed release procedure. Record evidence as each phase becomes available. Use the final candidate binaries for release decisions.

## Outcome

A maintainer can identify which NPC features work on a given Windows x86 or Linux i386 server, what population was tested, and how to reproduce a failed case. An operator can install a melee wave on a clean server, enable verified optional profiles, inspect a failure, upgrade and roll back. A full server retains every connected player throughout the slot-free NPC tests.

## Current repository and phase handoffs

| Source | Verification gap |
| --- | --- |
| [Build targets](../../../CMakeLists.txt#L60) and [Makefile](../../../Makefile#L19) | Existing build paths describe navigation. Extend the future matrix to the combined Metamod-enabled AMXX target and verify architecture and module discovery independently. |
| [Current CI](../../../.github/workflows/build.yml#L13) and [release job](../../../.github/workflows/build.yml#L159) | The workflow builds platform and Pawn artifacts and packages tagged releases. Require NPC integration results and verification of the assembled archive before enabling a corresponding release. |
| [NPC architecture](../architecture.md#module-boundaries) and [Phase 1 service](01-navigation.md) | Verify both host interfaces on one binary, one owner of live navigation data and supported attach, replacement and unload order. |
| [N11 compatibility](../../navigation/phases/n11-pawn-api-diagnostics.md) and [N12 release](../../navigation/phases/n12-release-verification.md) | Reuse matching dependency evidence. Repeat integration cases with NPC consumers, actual engine entities and the candidate server settings. |
| [Installation guide](../../../README.md#installation) | Check future instructions against clean installations with the actual NPC binaries, include, profiles, examples and external model requirements. |

## Proposed release contract

Define a release matrix by platform, engine and game DLL version, AMXX and Metamod configuration, navigation interface, NPC build, enabled features and game mode. Give each required combination a stable identifier. Record passed, failed, blocked, skipped with reason or inapplicable with rationale.

| Scope | Required evidence |
| --- | --- |
| Baseline | Discovery, spawn and cleanup, slot preservation, movement, sensing, pursuit, melee, death, complete wave and repeatable restart. |
| Armed profiles | Weapon support matrix, ammo and damage integrity, direct and obstructed fire, observer presentation and mixed-wave cost. |
| Human tactics | Squad ownership, message permissions, evidence-limited decisions and independent behavior when disabled. |
| Optional modes | Per-action integration authority, interruption, objective outcomes, resource cleanup and fallback capability. |
| Learning | Measured observation cost, isolated shadow mode, approved guidance, rollback, data lifecycle and held-out evidence. |
| Distribution | Matching binaries and includes, install and migration instructions, dependency diagnostics, known limitations and verified rollback. |

Block a baseline release for client-slot consumption, invalid movement, concealed-state tracking, duplicate damage, stale entity mutation, unbounded growth or a failed required build. Withhold an optional capability when its evidence is incomplete. Repeat baseline tests with that capability disabled. Record any narrower support claim in the package documentation.

## Player learning contract

Use the [server evaluation plan](../../learning/player-navigation-learning.md#work-sequence) and [navigation learning gates](../../navigation/phases/n12-release-verification.md#player-learning-contract). Evaluate collection, navigation guidance, decisions, tactical choices and mode priorities independently.

1. Freeze rules, candidate settings, baseline, map fingerprints, actor profiles, scenario seeds and success criteria before comparison. Split later rounds from tuning data. Reserve independent servers for community claims. Keep duplicate batches in one partition.
2. Run off, observe, shadow, apply and rollback on matched workloads. Compare active orders, claims, shots, damage and scores where policy behavior must remain identical. Record the incremental CPU, queue, memory and disk cost of each mode.
3. Measure arrival and stuck rates, contact acquisition, false pursuit, missed attacks, interrupted reloads, worst doorway wait, escort completion and wave outcomes. Report profile-specific results, uncertainty and negative findings.
4. Replay identical permitted observations while changing hidden targets. Keep seeds and legal world interactions consistent. Reject decisions that depend on unavailable information or bypass movement, combat or objective rules.
5. Test local-only operation, opt-in export, duplicate and malformed imports, incompatible revisions, source removal, retention and reset. Inspect exported fields for raw histories and identifiers. Preserve local evidence through cache replacement and failed upgrades.

If the live evidence is sparse, record the supported collection behavior and defer adaptive defaults. A successful offline replay establishes reproducibility. Live server measurements establish practical limits.

## Work sequence

### 10.1 Freeze the candidate and trace requirements

**Relevant files** — [NPC roadmap](../architecture.md#development-roadmap), [N12 evidence](../../navigation/phases/n12-release-verification.md).

- Inventory each Phase 0–9 exit check, identify the owning fixture and assign a platform, harness, expected outcome and responsible feature. Repeat the [Phase 0 feasibility probes](00-feasibility.md) on the packaged module. Link reused N12 evidence to matching dependency revisions.
- Record commit, binary digests, compiler and flags, dependency versions, asset manifest, map identity, server variables, profile revisions and enabled plugins. Freeze the candidate before live testing.
- Define required gates for the baseline and each optional capability. Preserve failed cases and the first divergent event. Re-run affected dependencies after fixes and repeat final package smoke tests.

**Exit check** — A reviewer can trace every advertised capability to a required result. Missing evidence cannot silently count as a pass.

### 10.2 Verify builds, discovery and public APIs

**Relevant files** — [CMake](../../../CMakeLists.txt), [module configuration](../../../src/moduleconfig.h), [Pawn compatibility plan](../../navigation/phases/n11-pawn-api-diagnostics.md).

- Build release artifacts for MSVC Win32 and Linux i386. Confirm binary architecture, runtime dependencies, engine exports and version negotiation. Compare supported alternative build paths.
- Exercise early and late module loading, incomplete hook setup, disabled NPC simulation and unavailable optional game DLL capabilities. Verify one runtime, one shared snapshot and a single completion budget when the demo also polls.
- Compare the released includes, registrations, defaults, error conventions, field units and forward signatures. Compile clean examples and representative existing navigation plugins. Run older compiled consumers where available.
- Test two owner plugins with simultaneous commands, callback reentry, duplicate removal, reload and unload. Verify that one consumer cannot clear another's requests or NPCs.

**Exit check** — Each platform loads one combined binary and reports available capabilities. Existing navigation consumers and new NPC examples coexist on the same server.

### 10.3 Prove slot-free lifecycle and recovery

**Relevant files** — [Phase 2 full-slot test](02-entity-lifecycle.md#L125), [Phase 5 combat](05-combat-damage-animation.md).

- Fill every client slot with test participants. Record user IDs, maxClients, entity indices and serials, connected count, manager counts and client connect events. Verify each NPC occupies an ordinary entity above the client range.
- Repeat the 100-cycle spawn and removal test, then simultaneous wave admission within a simulated capacity ceiling. Include blocked placements, missing assets, deferred frees, external removals and entity index reuse.
- Trigger death, infection, reset and shutdown during callbacks. Drain outstanding orders, routes, reservations, projectiles, reports and attachments. Verify former handles cannot affect replacements.
- Repeat with diagnostic plugins absent and present. Distinguish a navigation-only reload from world replacement. Confirm no stale action can reach a new map.

**Exit check** — Every test client remains connected during the full-slot trial. Counts return to the expected baseline after deferred cleanup. Administrative removal produces no kill or reward.

### 10.4 Verify player parity and sensory fairness

**Relevant files** — [Phase 3 replay](03-movement-traversal.md), [Phase 4 paired scenarios](04-perception-intelligence-pursuit.md), [Phase 5 hit resolution](05-combat-damage-animation.md).

- Replay controlled player inputs from matching initial states. Compare movement curves, stance transitions, jump apex, traversal timing, view and turn behavior, attack timing, hit groups, armor changes and ammunition.
- Use predeclared tolerances derived from repeated reference trials. Require exact deterministic outcomes where applicable. Report shot distribution comparisons separately from seeded replay results.
- Run autonomous versions with only objectives provided. Include occlusion during recognition, sound-only investigation, hidden exits, blind turns, an interrupted melee swing and an obstructed rifle shot.
- Record two remote observer perspectives for animation, attachments, sound and death. Compare server contacts with apparent pose. Publish any supported-model or latency limitations.

**Exit check** — Each enabled action has both an execution reference and an autonomous result. Identical permitted evidence produces the same decisions before a hidden target is revealed.

### 10.5 Exercise optional gameplay combinations

**Relevant files** — [Phase 7 weapons](07-weapons-ranged-combat.md), [Phase 8 squads](08-human-tactics-personalities.md), [Phase 9 modes](09-grenades-objectives-game-modes.md).

- Run a melee-only wave first. Add the rifle, expanded inventory, squad reports, objectives and throwables individually. Repeat the full supported combination and return to baseline.
- Prioritize interactions crossing subsystem boundaries. Include infection during a reload, projectile ownership after death, a team change during a report, escort interruption at extraction and a deadline coinciding with objective completion.
- Verify one authority per health change, inventory transfer and objective outcome. Confirm plugin-defined simulations and native game integrations report their actual capabilities. Test disabled or unavailable actions through normal Pawn calls.
- Compare repeated round ledgers and cleanup. Record which combinations are supported, disabled by default or pending further testing.

**Exit check** — Each supported mode completes or fails with the documented reason. Removing optional components restores a playable basic wave without stale claims or resources.

### 10.6 Establish the final performance envelope

**Relevant files** — [Phase 6 capacity baseline](06-horde-performance.md), [evaluation guide](../../navigation/modern-techniques.md#server-performance-and-evaluation).

- Repeat cold and warm trials for 1, 8, 16, 32 and 64 requested NPCs on each target platform. Respect reserved entity headroom. Report requested, admitted and sustained populations and the first limit encountered.
- Compare active players alone, melee waves, mixed armed squads and the heaviest supported objective mode. Include clustered effects, shared pursuits, opposing queues, mass death and moving barriers.
- Measure p95 and p99 frame time, worst frame, worker delay, memory, entity peaks, per-client network traffic, late actions, collision rate and worst individual wait. Compare matched runs with diagnostics disabled and enabled.
- Run an extended rotation covering repeated waves, reloads, reconnects and owner unload. Check memory and retained counts at equivalent idle points. Inject storage stalls and backlogs and verify recovery.

**Exit check** — Each recommended population has recorded hardware, map, mode, duration, performance limits and recovery behavior. A fast average cannot conceal delayed attacks or starvation.

### 10.7 Decide learning defaults and migration behavior

**Relevant files** — [learning stages](../../learning/player-navigation-learning.md), [operator controls](../../navigation/phases/n11-pawn-api-diagnostics.md#player-learning-contract).

- Execute the learning comparisons above. Review each policy separately against fixed costs and fixed behavior. Compare samples lost under load across maps and roles. Document representativeness limits.
- Upgrade and downgrade copies of profiles, settings and persistent evidence. Quarantine unsupported revisions. Verify stale learned links require renewed local validation and a failed migration keeps the last usable state.
- Test operator permissions, inspection, per-map disable, per-source removal, scoped reset and rollback. Confirm sharing starts disabled and local play survives missing external services.

**Exit check** — Every enabled learning feature has an evidence report and a tested off switch. Restoration reproduces baseline decisions with the same current conditions.

### 10.8 Verify the package and rehearse rollback

**Relevant files** — [package workflow](../../../.github/workflows/build.yml#L190), [installation guide](../../../README.md#installation).

- Inspect the assembled archive for one project binary per platform, includes, example sources and binaries, default profiles, configuration, dependency versions, installation paths and applicable licenses. List required operator-provided assets and exclude local maps, learning stores and personal settings.
- Extract that archive to clean Windows and Linux test installations. Follow the published instructions. Precache assets, load a map, spawn a walker, execute a pursuit and attack, finish the wave, restart and remove the test plugin.
- Rehearse upgrade and rollback using copies of an existing installation. Verify restoration of binaries, configuration and compatible evidence after an interrupted upgrade. Repeat discovery and the melee smoke test.
- Publish a candidate report with artifact identity, supported combinations, unresolved limitations, measured limits, migration steps and release decision. Bind approval to the archive actually tested. Distribution is a separate action.

**Exit check** — Both clean installations and rollback complete using the documented steps. The release decision identifies each passing, excluded and unresolved feature.

### Worked scenario — Candidate passes melee and fails a weapon test

Suppose both platforms pass the baseline wave and a Linux test reports duplicate damage during a shotgun discharge. Preserve the exact archive, model revision, game DLL build, shot ID, pellet traces, callback sequence and victim health deltas. Reproduce with a single shooter and target before repeating the larger wave.

1. Determine whether the defect is in shared damage handling, the optional weapon definition or one adapter. Run the knife, claw, reference rifle and shotgun against the same victim. Include one blocked shot and one lethal contact.
2. If a shared path is affected, mark the baseline blocked and rerun all consumers of that path after correction. If the fault is isolated to an optional capability, verify that configuration, Pawn grants and profile loading consistently keep the unsupported combination unavailable.
3. Rebuild the candidate after any binary, default configuration or packaging change. Record the new artifact identity. Repeat the affected cases on both targets, the full-slot smoke test and the relevant mixed wave.
4. Preserve the failing evidence and the passing rerun together. State the supported combinations and known limitation in release notes. A passing result for one build cannot substitute for a missing result on another.

The release report should include a row per feature and platform with candidate identity, scenario, observed outcome, evidence location, outstanding defect, fallback and decision. Record whether the test was synthetic, replayed, or observed on a live server so future maintainers can repeat it in the right environment.

## Acceptance matrix

| Scenario | Required result |
| --- | --- |
| Wrong architecture or missing required host interface | Early diagnostic and safe failure. |
| Legacy navigation plugin alongside NPC mode | Matching signatures and isolated handles. |
| Full client roster and repeated spawns | No client displacement or NPC client hooks. |
| Handle and entity index reuse | Stale commands rejected. |
| Player replay versus autonomous movement | Both results recorded per action. |
| Hidden target changes route | No decision change before evidence. |
| Interrupted combat and simultaneous lethal hits | Correct health changes and one death. |
| Infection during squad action | Former permissions and claims revoked. |
| Optional mode disabled | Baseline wave completes. |
| Maximum admitted mixed wave | Measured frame, entity and bandwidth limits. |
| Storage failure or stale import | Gameplay continues and local state survives. |
| Extended rotations and unload | Bounded retained resources. |
| Archive install and downgrade | Matching versions and usable rollback. |

## Final decision record

Use the [review register](../../architecture/architecture-review.md), [release stages](../../implementation-sequence.md#release-evidence) and [replay criteria](../../testing/testing-replay.md). Repeat Phase 0 probes and affected N12 checks against the exact installed build. Include plugin load order, late loading, missing assets, disabled extensions, configuration migration, client reconnect, high latency and rollback. Separate player rendering limits from server capacity and report unsupported combinations explicitly.

## Feature-specific support record

Publish one row per host and feature with actor types, prerequisites, workload, fixture ID, result, known limits and fallback. Separate static NAV, runtime obstacles, walking, melee, horde density, armed zombie, human tactics, custom objectives and [approved guidance](../../learning/evaluation.md).

Repeat from the packaged archive with optional integrations absent and with neighboring plugins active. Include [hook and round evidence](../../architecture/host-capabilities.md), observer recordings, overload limits, downgrade recovery and unresolved configurations. Withhold any optional claim lacking its own evidence.

## Phase 10 completion checklist

- [ ] Operators can determine which features pass together on the tested host and what remains available when one is disabled.
- [ ] Each release claim maps to evidence from the candidate build.
- [ ] Both target platforms pass full-slot lifecycle and Pawn compatibility tests.
- [ ] Movement, perception, combat and presentation have documented reference results.
- [ ] Optional weapons, squads and modes have independent support decisions.
- [ ] Capacity, stability and learning defaults have measured justification.
- [ ] Clean installation, migration and rollback pass on the verified archive.
- [ ] Known limitations and deferred capabilities appear in the release report.

**Start with 10.1 during Phase 0.** Preserve baseline fixtures and artifact identities as features arrive. Repeat the final checks on the packaged build after Phase 9.

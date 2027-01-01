# NavMesh Core documentation

[Project and installation](../README.md) · [Implementation status](implementation-status.md) · [Delivery sequence](implementation-sequence.md) · [Contributing](../CONTRIBUTING.md)

The 23 phase plans describe proposed changes. The [Pawn include](../scripting/include/navmesh.inc) and [demo](../scripting/navmesh_test.sma) describe the current interface.

## Where to start

| Goal | Reading path |
| --- | --- |
| Understand the design | [Layered architecture](architecture/layered-architecture.md) → [Source layout](architecture/source-layout.md) → [Review decisions](architecture/architecture-review.md) |
| Begin development | [Delivery sequence](implementation-sequence.md) → [NPC 0](npc/phases/00-feasibility.md) alongside [N1](navigation/phases/n01-loading-validation.md) → [Milestone tracker](implementation-status.md) |
| Build a first playable wave | [NPC architecture](npc/architecture.md) → [Map approval](navigation/certification.md) → [Movement](npc/movement-simulation.md) → [Combat](npc/combat-integration.md) |
| Evaluate player learning | [Server workflow](learning/player-navigation-learning.md) → [Evidence and withdrawal](learning/evaluation.md) |
| Check a change | [Testing and replay](testing/testing-replay.md) → [NAV acceptance](navigation/phases/n12-release-verification.md) → [NPC acceptance](npc/phases/10-compatibility-release.md) |
| Organize the GitHub project | [Repository presentation, issue queue and releases](github-repository.md) |

## Shared references

| Area | Documents |
| --- | --- |
| Architecture | [Layers](architecture/layered-architecture.md) · [Source layout](architecture/source-layout.md) · [Review register](architecture/architecture-review.md) · [Ownership](architecture/system-ownership.md) |
| Host | [Engine integration](architecture/engine-integration.md) · [Capabilities](architecture/host-capabilities.md) · [Configuration](architecture/configuration.md) |
| Runtime | [Clock and scheduling](runtime/simulation-scheduling.md) · [Admission](runtime/resource-admission.md) · [Transactions](runtime/runtime-transactions.md) · [Information boundaries](runtime/information-boundaries.md) |
| Navigation | [Roadmap](navigation/roadmap.md) · [Geometry](navigation/geometry-conventions.md) · [Certification](navigation/certification.md) · [Modern techniques](navigation/modern-techniques.md) · [Reference comparisons](navigation/reference-improvements.md) |
| NPC | [Architecture and roadmap](npc/architecture.md) · [Abilities](npc/abilities.md) · [Movement](npc/movement-simulation.md) · [Combat](npc/combat-integration.md) |
| Learning | [Architecture](learning/architecture.md) · [Server observations](learning/player-navigation-learning.md) · [Evaluation](learning/evaluation.md) |
| Verification | [Stage 0 automation](testing/stage-0-automation.md) · [Stage 0 baseline](testing/stage-0-baseline.md) · [Testing and replay](testing/testing-replay.md) · [Changelog](../CHANGELOG.md) |

## Phase directory

The two tracks overlap. Follow the delivery sequence for dependencies. Zero padding only affects filenames.

### NAV and BSP

| Phase | Plan | Milestones |
| --- | --- | ---: |
| N1 | [BSP and NAV loading, validation, map identity, and derived caches](navigation/phases/n01-loading-validation.md) | 7 |
| N2 | [BSP contents and collision](navigation/phases/n02-bsp-contents-collision.md) | 7 |
| N3 | [NAV geometry, spatial grid, and directed connectivity](navigation/phases/n03-nav-geometry-connectivity.md) | 8 |
| N4 | [Pathfinding, route costs, and smoothing](navigation/phases/n04-pathfinding-smoothing.md) | 8 |
| N5 | [Movement profiles and traversal](navigation/phases/n05-movement-traversal.md) | 8 |
| N6 | [Async pathfinding, lifecycle, and player learning budgets](navigation/phases/n06-async-lifecycle.md) | 8 |
| N7 | [Dynamic obstacles and runtime navigation](navigation/phases/n07-runtime-obstacles.md) | 8 |
| N8 | [NAV generation, editing, and validation](navigation/phases/n08-nav-generation-editing.md) | 8 |
| N9 | [Visibility, audibility, lighting, and surface data](navigation/phases/n09-visibility-surface-data.md) | 8 |
| N10 | [Tactical queries and shared routes](navigation/phases/n10-tactical-queries-shared-routes.md) | 8 |
| N11 | [Pawn API, operator controls and diagnostics](navigation/phases/n11-pawn-api-diagnostics.md) | 8 |
| N12 | [Compatibility, performance and release verification](navigation/phases/n12-release-verification.md) | 8 |

### NPC

| Phase | Plan | Milestones |
| --- | --- | ---: |
| Phase 0 | [Combined module and slot-free NPC feasibility](npc/phases/00-feasibility.md) | 16 |
| Phase 1 | [Shared navigation and route correctness](npc/phases/01-navigation.md) | 6 |
| Phase 2 | [Entity lifecycle, profiles, collision, and Pawn control](npc/phases/02-entity-lifecycle.md) | 6 |
| Phase 3 | [Player-like movement and traversal](npc/phases/03-movement-traversal.md) | 8 |
| Phase 4 | [Perception, intelligence and pursuit](npc/phases/04-perception-intelligence-pursuit.md) | 8 |
| Phase 5 | [Player-like combat, damage and animation](npc/phases/05-combat-damage-animation.md) | 8 |
| Phase 6 | [Horde performance and diagnostics](npc/phases/06-horde-performance.md) | 8 |
| Phase 7 | [Expanded weapons and ranged combat](npc/phases/07-weapons-ranged-combat.md) | 8 |
| Phase 8 | [Human tactics, squads and personalities](npc/phases/08-human-tactics-personalities.md) | 8 |
| Phase 9 | [Grenades, objectives and game mode integration](npc/phases/09-grenades-objectives-game-modes.md) | 8 |
| Phase 10 | [NPC compatibility and release validation](npc/phases/10-compatibility-release.md) | 8 |

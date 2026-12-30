# Implementation sequence and dependencies

[Review register](architecture/architecture-review.md) · [Phase 0](npc/phases/00-feasibility.md) · [Test strategy](testing/testing-replay.md)

The project has 12 NAV phases and 11 NPC phases including Phase 0. The plans contain 186 numbered milestones. The stages below order those milestones across teams and define the earliest useful integration tests.

## Delivery stages

| Stage | Work to schedule | Exit and fallback |
| --- | --- | --- |
| 0 | NPC 0.1–0.16, N1 baseline, N12 and NPC 10 evidence manifests | Record hook results, command timing, round authority, client limits, owner lifetime and bootstrap findings. Complete 0.16 after N2–N3. Portable work can proceed while a host configuration is blocked. |
| 1 | N1–N3 plus the movement profile and action vocabulary from N5 | [Certify an authored room](navigation/certification.md) with known ground, disconnected floors and live placement checks. Record unavailable host-only checks. |
| 2 | N4–N6 and NPC 1 | One internal service and the existing Pawn interface agree on valid routes, partial outcomes and cancellation. Use a synthetic capability set until the controller passes. |
| 3 | NPC 2–3 with minimal live blocker checks from N7 and a simple forward route from N4 | Spawn a full-slot walker, follow a command, stop safely and remove it. Start with walking only. Gate each additional action independently. |
| 4 | Complete N7 and basic N9 perception with Phase 4 fixtures | A door both interrupts a route and blocks sight. Hearing uses verified events. Fall back to direct checks when potential sets are unavailable. |
| 5 | NPC 4–5 melee path and reachable approach subset of N10 | A walker pursues a player, misses when the player dodges, lands a later hit and dies. Use a minimal Pawn fixture for the first full-slot melee wave and reset. Gate rifle, learning and infection separately. |
| 6 | Small-group NPC 6 trials with basic N7 contention and N10 fixtures | Repeat the wave with competing walkers, a blocked ladder and measured client delivery. Keep the population within the tested room limit. |
| 7 | N8, remaining N9 and full N10 | Regenerate the room, reload the bundle and compare shared and individual routes. Use synthetic consumers before scaling. |
| 8 | Complete NPC 6 and repeat N10 under load | Measure congestion, service delays, attack slots and [per-client limits](runtime/resource-admission.md) before claiming horde capacity. |
| 9 | NPC 7–9 in dependency order | Verify weapon resolution, squad communications and tactical variants before mode integration. Verify optional abilities, objectives, faction changes, ownership and custom Pawn modes. |
| 10 | Final N11, N12, NPC 10 and optional [learning evaluation](learning/evaluation.md) | Test the packaged artifacts, migration and rollback. Publish only measured feature combinations. |

## Work that starts early

- Introduce N11 diagnostics, compatibility fixtures and version checks with the first corresponding API. Keep the original demo in the regression suite. Add only the public surface a stage can exercise.
- Begin N12 and NPC 10 evidence collection at Stage 0. Run targeted regressions after every milestone. Version candidate reports by binary and dependency identity.
- Start learning with synthetic observations. Enable local observation on consenting deployments after N1 identity, N3 matching and N6 budgets pass. Apply guidance only after N10 evaluation and operator approval.
- Keep experiments behind independent capability flags. A disabled shared field uses individual search. An unavailable position query blocks placement. A missing presentation feature uses a documented fallback only where gameplay stays valid.

## Resolving dependency cycles

| Dependency | Early proof | Final proof |
| --- | --- | --- |
| N4 needs N5 and N5 uses routes | Hand-authored actions, fixed profile and zero heuristic | Replay controller-verified actions and unreachable variants. |
| NPC 3 consumes N7 and N10 | One follower, direct live occupancy and basic lease checks | Group contention, field refresh and hard invalidation. |
| N8 needs N9 | Geometry export with explicit pending tactical sections | Refresh visibility and compare reveal order after reload. |
| N10 needs a horde | Synthetic consumers on the same revision | NPC 6 measures actual collisions, arrivals and bandwidth. |
| N12 and NPC 10 overlap | Core and host integration with NPC simulation disabled | Repeat affected cases with the actual packaged NPC runtime. |

## First playable acceptance

Carry one authored room from Stage 0 through Stage 6. Reuse the same actor profile, door, approach, human dodge and return hit. Record first divergence by stage. A full roster must survive spawn, approach, attack, death and reset with every slot still owned by the original clients. Use [host capability evidence](architecture/host-capabilities.md) for round authority. The scripted harness can exercise a compatible wave within one native round before Phase 9. Withhold custom round claims until verified.

## Release evidence

Use experimental for isolated probes, development for integrated fixtures, alpha for a playable melee wave, beta for a measured population envelope and release candidate for a frozen package. Stable requires passing documented compatibility, recovery and clean installation gates. A later milestone can reopen an earlier decision. Record the affected fixtures and rerun them before promoting a build.

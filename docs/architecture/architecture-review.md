# Architecture review and decision register

[Combined module](layered-architecture.md) · [Delivery order](../implementation-sequence.md) · [NAV roadmap](../navigation/roadmap.md) · [NPC roadmap](../npc/architecture.md)

**Design status** — One Metamod-enabled AMXX module is the deployment decision. The following register maps each review issue to a design rule and a future verification step. All runtime results remain pending. Keep phase numbers stable when scheduling work across roadmaps.

## Second review decisions

The 23 plans contain 94 NAV and 92 NPC milestones. The six additional experiments extend Phase 0. These are design decisions with pending verification. The [delivery sequence](../implementation-sequence.md) controls integration order.

| Contract | Responsible phases | Evidence needed before enabling the feature |
| --- | --- | --- |
| [Host capabilities](host-capabilities.md) | NPC 0.11–0.15, N11, NPC 9–10 | Neighboring hooks, client timing, native win conditions, individual retirement and concentrated delivery |
| [Geometry conventions](../navigation/geometry-conventions.md) | N1–N5, N8–N9, NPC 3 | Independent boundary sweeps, moving brushes, consistent floor and stance conversions |
| [Navigation certification](../navigation/certification.md) | NPC 0.16, N1–N3, N5, N8, NPC 1–3 | Reviewed authored room, private action trials and failure after input changes |
| [Resource admission](../runtime/resource-admission.md) | N6, N12, NPC 2, 5–7, 10 | Bounded memory and service delay, visible bodies and complete accepted attacks |
| [Runtime transactions](../runtime/runtime-transactions.md) | N6–N7, N11, NPC 2–3, 5, 7, 9 | Pinned broadcast, stale lease release, failed spawn, conversion and nested resets |
| [Information boundaries](../runtime/information-boundaries.md) | N7, N9–N10, NPC 4, 6, 8–9 | Paired hidden occupancy, private spawn vetoes and communication expiry |
| [Learning evaluation](../learning/evaluation.md) | N4, N6, N10–N12 and optional NPC guidance | Split cohorts, exposure bias, controlled comparisons and withdrawal during pending work |

Additional algorithm gates belong to N4 for timed labels and smoothing, N7 and N10 for reopening and negative cache invalidation, N8 for minimized generation failures and N12 for independent correctness references. Keep ordinary search, deterministic decisions and measured workload limits as fallbacks.

## Decisions and evidence

| Review issue | Design decision | Required evidence |
| --- | --- | --- |
| Engine feasibility arrives late | Run [Phase 0](../npc/phases/00-feasibility.md) alongside N1. | One automatic frame, a non-client entity on a full server and clean teardown. |
| Engine integrations overlap | Use the [engine adapter](engine-integration.md) and declare supported operations per host. | Callback sequence and missing-capability tests with optional extensions absent. |
| Physics may run twice | Select one displacement owner per movement mode using [movement trials](../npc/movement-simulation.md). | Equal-time replay of gravity, collisions and moving support. |
| Damage and hit groups depend on the host | Establish [damage authority and latency rules](../npc/combat-integration.md) per victim and attack type. | Trace one transaction through all enabled callbacks and compare observer poses. |
| Shared responsibilities | Follow the [ownership and identity contract](system-ownership.md). | Two plugins, an internal NPC and one ladder cannot obtain conflicting leases. |
| Lifecycle changes at death | Use one actor lifecycle from Phase 2 through Phase 9. | Simultaneous lethal contact, infection, removal and index reuse. |
| N4 consumes N5 permissions | Define [capability revisions](../npc/abilities.md) before finalizing search state. | A change of equipment invalidates an affected jump before takeoff. |
| Internal area blockage | Use local connectivity between entry and exit regions. | A wall cutting an area breaks the direct route even when both endpoints share its ID. |
| N8 depends on N9 | Publish geometry and mark tactical completeness separately. | Missing encounter analysis differs from a verified empty crossing. |
| Global path clearing | Preserve legacy global scope only for legacy published handles. | Concurrent owner-scoped Pawn and NPC results survive a legacy clear. |
| Shared knowledge leaks | Partition fields by authorized information and keep reinforcement decisions private to the mode. | Paired hidden-exit trials give identical goals before the reveal. |
| Competing performance budgets | Use [one scheduler](../runtime/simulation-scheduling.md) and one benchmark matrix. | Frame accounting covers both products without charging shared work twice. |
| Divergent learning defaults | Use [one policy lifecycle](../learning/architecture.md) and [configuration precedence](configuration.md). | Source removal, reset and shadow mode reproduce the intended policy. |
| Reference rifle versus full inventory | Phase 5 owns a single direct-fire reference. Phase 7 extends that implementation. | The original rifle and melee fixtures still pass after adding inventory. |
| Parity thresholds and release overlap | Freeze [replay criteria](../testing/testing-replay.md) before testing. N12 certifies portable and live navigation. NPC 10 certifies the integrated package. | Report verified feature and build combinations individually. |

## Navigation correctness decisions

1. **Identity.** Preserve the exact BSP and NAV fingerprints, provenance, format and policy version. Bind verified pairs to a reviewed manifest. Cache identity and current-world identity serve different purposes. See [N1](../navigation/phases/n01-loading-validation.md#pairing-policy).
2. **Geometry.** Distinguish area, connected region inside the area, directed portal and traversal action. Store usable intervals after accounting for body dimensions once. Resolve shared boundaries consistently in matching and search. Test overlapping floors and connected surfaces at tolerance limits.
3. **Search.** Start with a reference state that retains region, entry, posture and movement mode where they change successors. Time-dependent routes require a supported arrival model. Collapse states only after proving equivalent legal successors and costs. Compare against an independent solver.
4. **Dynamic repair.** Clip temporary obstruction footprints by floor and hull. Recompute affected local regions and their portal adjacency. Check reachability between the actual start and destination even within one area. If repair exceeds budget, mark the region uncertain, hold at a safe stop and queue recomputation. Remove transient regions on restoration.
5. **Publication.** Verify the whole revision before activating it. A restart during export must find either the previous verified set or the complete replacement. Recompute dependent annotations on profile, geometry or visibility changes.

## Questions requiring experiments

- Which engine builds expose the required hooks and what minimum optional dependencies does each feature need?
- Which entity settings provide reliable collision, movement, model presentation and damage interception?
- Which hit groups and historical poses can the server reproduce within the measured time and memory limits?
- What populations remain usable on the intended hardware and connected clients?
- Which optional algorithms and learned policies improve held-out workloads?

Record each answer with build, fixture, evidence and limitations. Update the owning design document when a decision changes. A completed document records intent. A passed release gate requires a measured result.

# N8 — NAV generation, editing, and validation

Keep mesh construction portable. Run live verification through the shared engine adapter and publish approved revisions through N1. Verify that both Pawn paths and NPC cursors reject retired geometry after a patch. [Layered architecture](../../architecture/layered-architecture.md)

[NAV and BSP roadmap](../roadmap.md#goal-and-sequence) · [N3 geometry](n03-nav-geometry-connectivity.md) · [N5 traversal](n05-movement-traversal.md) · [N7 obstacles](n07-runtime-obstacles.md) · [Player learning](../../learning/player-navigation-learning.md#work-sequence)

**Planning only.** The observations below come from source inspection. The pipeline, controls, fixtures, and checks are proposed work. Full integration depends on the contracts planned in N1–N7.

## Outcome

An operator can generate a mesh from a BSP, repair a small region of an authored mesh, or audit an existing NAV without changing it. Each operation produces a reproducible report showing where agents can go, which actions they need, what changed, and why a candidate is safe or unsafe to publish.

For example, players repeatedly duck through a vent and drop into a lower room. The review should distinguish a missing vent floor from a missing entrance or a missing drop. A crouching zombie may pass through and drop if its controller can demonstrate both actions. A taller gun user may need another route. Neither profile gains a reverse climb from the descent.

N8 owns offline construction, review, and verification. N7 handles changing blockers, N10 consumes approved guidance, N11 exposes controls, and N12 measures outcomes. NPC behavior and a graphical editor are outside this phase.

## Current behavior to reproduce

| Source | Observation and regression risk |
| --- | --- |
| [Options and results](../../../src/nav/nav_generator.h#L13) | Defaults include 25-unit spacing, 18-unit steps, 45-unit jumps and 300-unit drops. Counts and elapsed time give little detail about rejected samples. The progress callback has no cancellation result. |
| [Full generation](../../../src/nav/nav_generator.cpp#L228) | Generation clears the destination and prepares v5 output early. Entity and ladder seed candidates precede the upward-face fallback. A nonempty candidate list can still yield no usable ground. |
| [Node lookup](../../../src/nav/nav_generator.cpp#L70) and [area construction](../../../src/nav/nav_generator.cpp#L118) | Rounded XY and a vertical tolerance select a node. Rectangle tests check closure, attributes and planarity. Coverage is marked during construction. Test stacked layers, failed creation and narrow strips left by the [rectangle search](../../../src/nav/nav_generator.cpp#L480). |
| [Full expansion](../../../src/nav/nav_generator.cpp#L370) and [seeded expansion](../../../src/nav/nav_generator.cpp#L815) | Height limits and stance tests differ. Point rays can rescue a failed hull check. The same passage can receive different classifications or admit a body that cannot fit. |
| [Grid insertion](../../../src/nav/nav_grid.cpp#L57), [drops](../../../src/nav/nav_generator.cpp#L552) and [finalization](../../../src/nav/nav_generator.cpp#L671) | An empty grid ignores insertion. Full generation queries drop destinations and builds ladders before its final grid rebuild. [Ladder attachment](../../../src/nav/nav_file.cpp#L496) uses nearby areas. A ladder count alone cannot prove connectivity. |
| [Merge pass](../../../src/nav/nav_generator.cpp#L566) and [result](../../../src/nav/nav_generator.cpp#L680) | Pairwise merges rewire edges and remove areas after initial connection counting. A nonempty mesh can report success even if a required route is absent. |
| [Seeded fill](../../../src/nav/nav_generator.cpp#L721) and [seams](../../../src/nav/nav_generator.cpp#L960) | Existing extents and center heights guide exclusion. Side probes and center-height comparisons can connect both ways before corner smoothing. Check shared width, slope and direction again after fitting. |
| [Editing](../../../src/nav/nav_file.cpp#L537) | Creation uses the current maximum ID plus one. Removal disconnects adjacency and updates the grid. Duplication copies attributes and place. Center deltas can infer direction. Audit other references and ID reuse after each operation. |
| [PostLoad and Save](../../../src/nav/nav_file.cpp#L349) | Reference resolution can leave missing targets. Save emits v5, narrows place fields, caps hiding spots, approaches and per-encounter spot lists at 255, and returns without a final stream/close check. |
| [File generation](../../../src/nav/nav_generator.cpp#L690) and [batch jobs](../../../src/nav/nav_generator.cpp#L1047) | Saving follows generation completion. Jobs sharing an output directory derive names from input stems. Existing files can be reported as successful skips. Distinguish verified output from a skipped job. |

## Proposed build contract

1. **Freeze inputs.** Capture N1 BSP and optional base NAV fingerprints, source format, generator version, bounds, tolerances, seed list, movement profiles, map rules and optional evidence revision. Validate finite values, ranges and allocation limits before sampling.
2. **Stage privately.** Audit uses a read-only snapshot. Full builds start empty. Patches and manual edits start from a private copy with an explicit change boundary. Record source IDs and provenance separately from temporary handles. Keep engine objects out of workers.
3. **Build in dependency order.** Sample floors → fit areas → index → derive walk portals → merge → rebuild index and portals → attach special actions and ladders → derive tactical records → validate. Invalidate spatial queries whenever bounds change. Never query an unbuilt or stale index.
4. **Review the difference.** Compare added, removed and changed areas, directed edges, metadata and reachable goals per profile against the frozen baseline. Report unresolved findings and the exact set of affected derived data. Approval binds to this revision.
5. **Verify and publish.** Require clean blocking checks, explicit approval and a matching base revision. Verify exported data before replacing files. Activate a complete snapshot through N6 at a safe boundary. Keep the previous verified revision available for rollback.

Keep stock v4/v5 data, rebuildable annotations and approved learning overlays separate. Label which features survive a stock-only load. A required special action that the target cannot express blocks a claim of equivalent stock behavior.

## Player learning contract

Use the [server learning stages](../../learning/player-navigation-learning.md#work-sequence), [N3 matching](n03-nav-geometry-connectivity.md#player-learning-contract), [N5 execution checks](n05-movement-traversal.md#player-learning-contract), [N6 budgets](n06-async-lifecycle.md#player-learning-contract) and [N7 context](n07-runtime-obstacles.md#player-learning-contract).

| Evidence | Review action |
| --- | --- |
| BSP-only server or repeated unmatched supported positions | Cluster coarse floor-aware cells into candidate seeds. Inspect coverage with bounded local generation. Re-match against a staged mesh before proposing edges. |
| Stable directed crossings between mapped areas | Check existing portals, alternate area matches and pending proposals. Group by departure and landing regions, floor, direction, stance, action and ability requirements. |
| Slow travel through a valid portal | Forward timing to N10. Inspect N7 obstruction history before proposing a geometry change. |
| Boost, moving platform, breakable, door or scripted teleport | Preserve the prerequisite and observed state. Require a known action and rule binding. Quarantine unexplained movement, respawns and sampling gaps. |

Servers may contribute with no NPCs present. Bound observation and queue work per frame. Retain anonymous aggregates, cap repeated contributions, record independent round/session support, failures, recency and map/rules compatibility. Avoid persistent player identifiers and raw movement histories. Treat sparse or conflicting evidence as uncertain. Lack of traffic never justifies deleting an authored connection.

Use **discovered → validated → approved → active** with a disabled state and recorded rejection reasons. Show the operator supporting and contradictory evidence, route benefit, geometry checks, controller replay results and affected profiles. Observation and shadow evaluation leave routing unchanged. Require explicit approval for topology even when cost learning is automatic. Activate eligible links in a removable overlay. Missing floor geometry goes through the patch workflow separately.

After a split, merge, deletion or BSP change, invalidate affected matches and approvals. Reassociate only unambiguous compatible evidence using spatial anchors and provenance, then repeat validation. Never transfer approval by numeric ID alone. Disabling the overlay must restore the verified base routes.

## Work sequence

### N8.1 — Establish the baseline and report format

**Relevant files** — [generator header](../../../src/nav/nav_generator.h), [generator](../../../src/nav/nav_generator.cpp), [mesh I/O](../../../src/nav/nav_file.cpp).

- Build a future standalone fixture runner around full generation, seeded fill, audit and reload. Capture the current behavior before altering algorithms.
- Start with a two-level room containing a legal descent, a ladder and a disconnected spawn. Record grid readiness, endpoint candidates, resolved links, directed reachability and counts before and after reload.
- Define stable finding codes, severity, stage, profile, coordinates, entity/area IDs, expected condition, measured value and suggested repair. Sort by stable keys. Separate elapsed time and memory from deterministic content.

**Exit check** — A report identifies the first stage where an expected crossing disappears, even when the mesh and ladder counts are positive.

### N8.2 — Unify seeds and floor sampling

**Relevant files** — [seed collection](../../../src/nav/nav_generator.cpp#L250), [local traces](../../../src/nav/nav_generator.cpp#L741), [N2 queries](n02-bsp-contents-collision.md#proposed-query-contract).

- Share one sampler across full builds and patches. Rank and deduplicate spawn, objective, ladder, explicit and optional evidence seeds. Trace to support and report each rejection. Fall back when all candidates fail and scan uncovered plausible regions within budget.
- Retain distinct supported layers per XY cell. Sample slope, support, headroom, lateral clearance, water and stance transitions with N2 hulls and N5 profiles. Refine near thin vents, steps and discontinuities within a hard sample cap.
- Separate walking from jump discovery. Use point rays for diagnostics only after a failed body sweep. Exclude temporary barricades and preserve conditional brush boundaries for N7.

**Exit check** — Full and local builds agree on common interior samples at step, crouch and slope thresholds. Stacked rooms stay separate.

### N8.3 — Fit areas and rebuild connectivity

**Relevant files** — [area fitting](../../../src/nav/nav_generator.cpp#L167), [merge logic](../../../src/nav/nav_generator.cpp#L566), [grid](../../../src/nav/nav_grid.cpp).

- Compare the current shrinking rectangles with deterministic width/height expansion on long corridors. Commit sample coverage only after successful fitting. Account for every eligible cell or report why it was dropped.
- Index all provisional areas before lookups. Use spatial neighbors and N3 shared boundaries to derive directed portals. Compare indexed answers with exhaustive scans on small fixtures.
- Permit merges only across compatible floor, stance, clearance, attributes, place and interaction boundaries. Check interior height residuals and external portal preservation. Reject merges that erase a bottleneck or introduce a shortcut.
- Rebuild the final grid, incoming edges and portal geometry. Recount unique directed links from the final graph.

**Exit check** — Merge on/off preserves required routes and forbidden crossings. No removed area remains discoverable.

### N8.4 — Resolve special traversal and tactical data

**Relevant files** — [drop discovery](../../../src/nav/nav_generator.cpp#L534), [ladder construction](../../../src/nav/nav_file.cpp#L496), [N5 movement](n05-movement-traversal.md#proposed-movement-contract).

- Search ledges and gaps for directed drops, jumps, vaults and climbs. Test takeoff space, swept trajectory, landing support and safe recovery. Require live physics and controller verification before enabling uncertain special actions.
- Attach ladder approaches and exits independently by floor, facing, reach and clearance. Record unattached ends. Bind doors, breakables and teleports to N7 conditions without assuming they are permanently open.
- Generate supported hiding spots from cover samples. Validate approach and encounter references against final paths. Mark visibility-dependent records pending N9 if unavailable. Preserve valid authored records and disclose unsupported generation.

**Exit check** — A ladder reaches its intended floor, a blocked dismount fails, and a drop never implies an ascent. A profile that cannot perform an action cannot route through it.

### N8.5 — Make local repairs and edits reversible

**Relevant files** — [seeded fill](../../../src/nav/nav_generator.cpp#L721), [seam fitting](../../../src/nav/nav_generator.cpp#L982), [mesh edits](../../../src/nav/nav_file.cpp#L537).

- Bound fill by region, layer, node count and time. Read a neighbor margin for seam checks. Protect authored areas outside the patch. Mark clipped frontiers incomplete for review.
- Match actual shared intervals and compare heights along them. Recheck support and clearance after corner changes. Validate each direction independently and list every existing neighbor whose links must change.
- Stage create, duplicate, delete, resize, split, merge, connect, disconnect, flag and place edits as reversible transactions. Maintain old-to-new ID mappings including one-to-many splits. Resolve or reject ambiguous ladder, spot, approach and encounter references.
- Recompute affected bounds, portals and annotations. Invalidate dependent paths, fields, obstacle bindings and learning matches. Compare incremental results against a full rebuild before relying on local invalidation.

**Exit check** — Undo restores the baseline, redo reproduces the diff, and a rejected patch leaves unrelated geometry, metadata and live queries untouched.

### N8.6 — Gate publication on mesh quality

**Relevant files** — [reference resolution](../../../src/nav/nav_file.cpp#L349), [N3 connectivity](n03-nav-geometry-connectivity.md), [N4 routes](n04-pathfinding-smoothing.md).

- Block duplicate IDs, dangling required references, invalid place indices, nonfinite or degenerate geometry, unsupported floors, embedded areas and illegal enabled transitions. Distinguish same-floor overlap from legal vertical stacking.
- Check portal width and height across the crossing, head clearance, duplicate edges, impossible actions and dangling ladder ends. Quarantine failed candidates. Report suspect one-way links separately from intentional drops.
- Compute weak and strongly connected components plus directed spawn-to-goal and escape reachability per profile and obstacle scenario. Compare against configured required routes. Flag unexplained islands and optional unreachable goals for review.
- Allow documented intentional isolation scoped to a map revision and finding. Preserve warnings in the report. Never waive broken references or unsafe movement through an isolation annotation.

**Exit check** — A weakly connected map with an impossible return route fails its required return test. An intentional one-way escape passes its own scenario.

### N8.7 — Review discoveries from live servers

**Relevant files** — [player learning](../../learning/player-navigation-learning.md), [runtime obstacles](n07-runtime-obstacles.md), [seeded generation](../../../src/nav/nav_generator.cpp#L721).

- Replay synthetic aggregates through the review workflow. Compare base and candidate route results on held-out rounds. Rank repairs by newly reachable goals, corroboration and risk.
- Show separate decisions for a new area, a plain portal and an ability-specific action. Deduplicate across servers only for compatible inputs. Prevent a single busy server or repeated loop from dominating approval.
- Exercise stale revisions, operator rejection, overlay disable and revalidation after edits. Record why a proposed change remained inactive.

**Exit check** — Repeated vent descents produce one directed proposal. An unsupported boost stays inactive and observation alone changes no routes.

### N8.8 — Verify export, cancellation and batch operation

**Relevant files** — [writer](../../../src/nav/nav_file.cpp#L380), [file and batch generation](../../../src/nav/nav_generator.cpp#L690), [N1 cache contract](n01-loading-validation.md#derived-data-cache-contract), [N6 lifecycle](n06-async-lifecycle.md).

- Preflight every field width, count, string length and reference. Reject silent truncation. Make v4-to-v5 conversion explicit and preserve the original by default. Check encounter position quantization against the encoded byte.
- Write a sibling temporary file, check writes, flush and close, then reload into a fresh mesh. Compare IDs, corners, flags, places, directed links and tactical records. Rebuild BSP-derived ladders and compare endpoints and route outcomes separately.
- Recheck destination revision and approval before switching the active revision manifest. Keep compatible sidecars tied to the verified fingerprint. On failure retain the prior usable revision and report the failed stage.
- Sort jobs, detect destination collisions before dispatch, cap workers by memory and CPU, and poll cancellation during expensive passes. Report skipped, cancelled, failed and verified jobs separately. Reserve completion for the final verified result.

**Exit check** — Injected short writes, close errors, cancellation and reload mismatches leave the original intact. Serial and parallel builds produce equivalent per-map reports.

## Acceptance matrix

| Fixture | Required result |
| --- | --- |
| All entity seeds invalid | Fallback finds supported ground or explains empty output. |
| Two floors over identical XY | No cross-floor walking link or false overlap. |
| Thin vent and low beam | Only profiles with verified clearance pass. |
| Stair beside a steep ramp | Full and seeded classifications agree at the boundary. |
| Long strip beside a door | Coverage survives fitting and the interaction boundary survives merging. |
| Fresh grid with drop and ladder | Endpoints resolve before save and after reload. |
| Jump under an overhang | Clear point rays cannot override a blocked hull. |
| Seeded repair beside an authored slope | Seam checks pass in each permitted direction with no unrelated edits. |
| Split followed by deletion and ID reuse | No stale tactical, obstacle or learning reference survives. |
| Spawn behind a one-way choke | Directed scenario failure identifies the affected profile and goal. |
| Player loop, boost and transient barricade | No automatic shortcut or permanent blockage. |
| Approved link after a BSP revision | Activation waits for renewed verification and approval. |
| v4 input and 256 hiding spots on one area | Conversion is explicit and overflow blocks export. |
| Same-stem batch inputs and interrupted save | No destination collision or partial replacement. |

## Quality report and interrupted publication

Measure verified walkable sample coverage, matched independent player crossings, missed legal connections, illegal enabled actions, required goal reachability, detour ratios, area density, build time and peak memory. Include denominators and unknown samples. Evaluate adaptive sampling and incremental tile builds against full builds, especially at tile seams, stacked floors and unusually large areas.

Stage a revision directory containing the NAV, required sidecars and a manifest with fingerprints, section versions, dependencies and completeness. Close, reload and validate the set before switching a single active manifest reference. Preserve the previous revision through restart verification. Treat stock NAV export as a separate explicit output. Test interruption after each file and on both sides of activation. N9 completes pending tactical analysis by issuing a new compatible revision. [Replay strategy](../../testing/testing-replay.md)

## Independent generation checks

Generate small procedural rooms with known connectivity and mutate one portal, step, thin obstacle, floor overlap or tile seam at a time. Compare directed reachability with an independent exhaustive oracle. Rebuild from reordered inputs and compare canonical exports across platforms. Document unsupported geometry and reject unverified links.

On a controller failure minimize the responsible room, profile, settings and controlled command sequence. Add it to [certification](../certification.md) and replay the old failure before approving a correction. Production observations can nominate a fixture, never edit the live mesh.

## N8 completion checklist

- [ ] Mutation, deterministic export and controller counterexamples are covered independently of the generator.
- [ ] Generation, seeded repair and audit share geometry rules and reproducible diagnostics.
- [ ] Final graph counts, grid queries, special actions and required routes agree before and after reload.
- [ ] Edit rollback and incremental invalidation match the full rebuild baseline.
- [ ] Server discoveries remain reviewable, profile-specific and reversible.
- [ ] Export and batch failure tests protect authored files and active snapshots.
- [ ] N9 receives pending visibility work, N10 receives verified connectivity, N11 receives review controls and N12 receives fixtures and comparable reports.

**Start with N8.1.** Trace the same descent and ladder through a fresh build, an explicit grid rebuild and a clean reload. This isolates index ordering from sampling, attachment and serialization failures before changing the generator.

# N3 — NAV geometry, spatial grid, and directed connectivity

Publish the grid, area identities and graph together through the internal navigation service. NPC controllers and Learning Core use the same floor-matching rules. Test both against a replaced snapshot. [Layered architecture](../../architecture/layered-architecture.md)

[NAV and BSP roadmap](../roadmap.md#goal-and-sequence) · [N1 map identity](n01-loading-validation.md#derived-data-cache-contract) · [N2 collision queries](n02-bsp-contents-collision.md#proposed-query-contract) · [Player learning](../../learning/player-navigation-learning.md#work-sequence)

**Planning only.** The observations below come from the current source. The contracts, test fixtures, and measurements are proposed. N1 and N2 remain design dependencies.

## Outcome

A player walks under a bridge, crosses a doorway, then drops from a ledge. The system must identify the lower floor, count the doorway crossing once, and preserve the direction of the drop. If the player later reaches an unmapped balcony, the observation should identify a coverage gap without inventing a walkable connection.

N3 supplies trustworthy area geometry, spatial candidates, directed crossing records, and revision-safe identities to both navigation and player learning. The same results should be available with NPC simulation disabled.

**Scope boundary.** N1 validates source records and publishes map generations. N2 checks static support and body clearance. N3 determines which areas and crossings are plausible. N4 searches and smooths routes. N5 authorizes movement actions. N6 budgets live collection and async work. N8 validates proposed links and mesh generation. N10 applies approved guidance. N3 can be tested entirely with synthetic geometry and movement sequences.

## Current behavior to reproduce

| Source | Observation and consequence |
| --- | --- |
| [NavArea geometry](../../../src/nav/nav_area.cpp#L25) and [corner setters](../../../src/nav/nav_area.h#L27) | The center uses only northwest and southeast heights. Updating northeast and southwest does not refresh it. The four-corner surface returned by `GetZ` can disagree with the center used by search. |
| [Closest point](../../../src/nav/nav_area.cpp#L71) and [overlap](../../../src/nav/nav_area.cpp#L181) | Closest point clamps XY and samples the surface there. This is a vertical projection on a slope. Overlap currently tests XY alone, so stacked floors share a footprint. |
| [Grid lookup](../../../src/nav/nav_grid.cpp#L111) | Containment replaces equal-height candidates with the last one visited. Nearest lookup accepts a direct hit within 50 vertical units before enforcing the caller's radius, limits expansion to ten rings, and adds a vertical penalty above 120 units. |
| [Mesh wrappers](../../../src/nav/nav_file.h#L27) and [Pawn lookup](../../../src/amxx/amxx_nav_natives.cpp#L171) | The mesh wrapper uses the grid's default 40-unit height tolerance. Pawn checks a custom tolerance afterward, too late to recover a previously rejected candidate. Several natives scan the full area array to recover an index. |
| [Portal construction](../../../src/nav/nav_area.cpp#L137) and [connection creation](../../../src/nav/nav_file.cpp#L494) | Reversing disjoint interval bounds manufactures width. The crossing height comes from the source only. Inferring direction from center displacement can misclassify offset neighbors. |
| [Area edits](../../../src/nav/nav_file.cpp#L443) and [reference records](../../../src/nav/nav_types.h#L69) | Creation scans IDs and can reuse a deleted highest ID. Removal disconnects neighbors but other records also contain area, spot, or ladder references. Array positions shift after deletion. |
| [Generator](../../../src/nav/nav_generator.cpp#L529) and [grid insertion](../../../src/nav/nav_grid.cpp#L57) | An uninitialized grid silently skips insertion, including the ID map. The full generator queries drop destinations and builds ladders before its final rebuild. Merge and flood-fill paths also change extents directly. |

## Proposed spatial query contract

Use finite world coordinates in GoldSrc units. The movement matcher receives feet coordinates plus posture and support information. Convert a player origin once at the observation boundary. Keep raw Pawn world-coordinate calls compatible.

| Query | Meaning | Required result |
| --- | --- | --- |
| Containing area | Inside the XY footprint and within the supplied absolute floor-height tolerance | Candidate floor height and residual. Deterministic single-result selection for legacy calls. |
| Nearest projection | Rank by 3D distance to the XY-clamped surface sample within an inclusive radius | Area, projected point, and actual distance. Document that this differs from exact Euclidean minimization over a curved patch. |
| Candidate set | Enumerate plausible areas across nearby cells and vertical layers before applying contextual rules | Distinct candidates, stable ordering, and an explicit truncation flag if a work budget is exhausted |
| Supported match | Evaluate candidates against N2 support, body clearance, posture, and motion history | Confirmed, ambiguous, unmatched, or unavailable, with reasons |
| Directed crossing | Inspect one outgoing connection and its geometric evidence | Portal interval, floor heights on both sides, usable portions, required validation, and cause of rejection |

Keep geometric distance separate from movement preferences. A nearer floor across a wall may be a valid proximity result but cannot establish access. Use stable area ID as the last tie-breaker for equivalent legacy results. Preserve ties for learning so deterministic ordering cannot manufacture confidence.

## Player learning contract

The [learning plan](../../learning/player-navigation-learning.md) distinguishes observing movement from applying learned guidance. N3 owns the matching rules and replay fixtures for L2. Live sampling, permanent aggregates, approvals, and routing changes belong to later work.

| Match state | Example | Permitted evidence |
| --- | --- | --- |
| Confirmed | Supported feet on one plausible floor with consistent motion | Area occupancy. A directed edge observation additionally requires a confirmed crossing. |
| Ambiguous | Shared seam, unresolved floors, or truncated candidate list | Hold briefly for more context, then discard unresolved transitions. No edge count. |
| Unmatched | Reliable support outside NAV coverage | Coarse floor-aware coverage evidence or an unverified link suggestion. No forced nearest-area assignment. |
| Unavailable | No valid geometry, stale generation, missing support evidence, or invalid sample | End the observation sequence. No failure or traversal count. |

Airborne movement is a pending transition. Keep the last supported departure and wait for a supported landing. Intermediate XY projections must not produce visits to areas below the flight. Treat ladders, platforms, boosts, and teleports separately. Keep an unknown transition unclassified when the movement source is uncertain.

## Work sequence

### N3.1 — Build geometry and movement baselines

**Relevant files:** [area definitions](../../../src/nav/nav_area.h), [grid interface](../../../src/nav/nav_grid.h), [N1 fixtures](n01-loading-validation.md#work-sequence), [N2 acceptance cases](n02-bsp-contents-collision.md#acceptance-matrix).

1. Extend the proposed core test target with small authored graphs using sparse IDs, different insertion orders, negative coordinates, cell boundaries, long rectangles, stacked floors, and asymmetric slopes.
2. Build an independent exhaustive reference over all areas using the declared projection metric. Calculate expected heights and interval intersections from fixture coordinates independently of the production grid and portal helpers.
3. Prepare timestamped synthetic foot samples with expected floor, area, and crossing labels. Include seam jitter, a bridge underpass, stairs, a jump over a third area, a one-way drop, a teleport, and missing samples.
4. Record current C++ and Pawn outputs before changing semantics. Separate intentional corrections from API regressions. Replay fixtures with different cell sizes and reordered area records.

**Exit check:** The baseline demonstrates center-height disagreement, out-of-radius selection, late height filtering, insertion-order ties, and positive width for separated intervals.

### N3.2 — Make four-corner geometry authoritative

**Relevant files:** [NavArea](../../../src/nav/nav_area.cpp#L25), [NavExtent](../../../src/nav/nav_types.h#L56), [NAV loader](../../../src/nav/nav_file.cpp#L145).

- Treat `lo.z` and `hi.z` as heights at opposite corners. Derive the vertical range from all four corners. Preserve the stored corner representation for serialization and existing extent accessors.
- Refresh derived center, height bounds, and slope information after either extent or corner changes. Reject zero-width, inverted XY, and non-finite geometry before publication. A downward slope is valid.
- Define separate predicates for positive XY overlap, shared edge, point contact, and vertically separated surfaces. Compare heights across the overlap, including interior crossings where two sloped surfaces change vertical order. Use N2 floor checks when geometry alone cannot establish support.
- Distinguish a projection from an exact closest-surface solution. Keep the inexpensive projection as the initial contract. Evaluate an exact method only if measured slope errors affect assignment.

**Exit check:** For NW, NE, SE, SW heights of 0, 40, 0, 40, the midpoint height and center Z are both 20. Changing a corner updates the result. Two floors sharing XY are not reported as duplicate walk surfaces solely because their footprints coincide.

### N3.3 — Correct grid coverage and candidate retrieval

**Relevant files:** [NavGrid](../../../src/nav/nav_grid.cpp#L21), [mesh queries](../../../src/nav/nav_file.h#L24), [Pawn area queries](../../../src/amxx/amxx_nav_natives.cpp#L109).

1. Apply the caller's radius and vertical tolerance before returning any candidate. Include exact limits. Define zero as requiring an exact match for that dimension. Reject negative or non-finite limits. Carry the requested height tolerance through all wrappers.
2. Compute conservative cell bounds for the whole query, including outside-grid positions. Deduplicate areas spanning many cells. Stop only when every unvisited cell has a distance lower bound worse than the current result or requested radius. Replace the silent ten-ring limit with explicit bounded work for candidate queries.
3. Keep exact legacy queries complete. If a budgeted learning query ends early, mark it truncated. Never label an incomplete search as uncovered space.
4. Return multiple vertical candidates from an overlapping cell. Apply deterministic sorting by the requested metric, then stable ID. Keep contextual scoring and the existing height penalty outside the strict distance filter.
5. Benchmark candidate counts, duplicate visits, and bytes per grid against an exhaustive scan. Test the existing 300-unit cell size and alternatives on compact and vertically dense fixtures.

**Exit check:** Indexed results agree with the reference across permutations. A point 30 units above a flat area with a radius of 5 misses. A 60-unit height tolerance accepts a point 55 units above that floor when no closer area exists. A valid distant candidate beyond ten cells remains discoverable.

### N3.4 — Validate directed portals and crossing geometry

**Relevant files:** [ComputePortal](../../../src/nav/nav_area.cpp#L137), [ConnectAreas](../../../src/nav/nav_file.cpp#L494), [current route reconstruction](../../../src/nav/nav_path.cpp#L221), [reference review](../reference-improvements.md#directed-links-and-portals).

- Verify facing edges and separation along the crossing axis before intersecting lateral spans. Derive candidate directions from the shared boundary. Flag conflicts with authored directions. Preserve intentional non-walk links for N5 review.
- Treat negative overlap as disjoint and a single shared corner as zero width. Keep raw opening width, wall clearance, and usable center intervals distinct. A hull that exactly fits may have a single valid center despite positive raw width.
- Evaluate both floor heights along the portal, including changes in step height across a sloped doorway. Record signed rise or drop, support, and validated subintervals. Use N2 hull sweeps and avoid subtracting body width twice from already inset geometry.
- Classify edges as walkable for the tested profile, requiring a special action, geometrically blocked, or unverified. NAV-only data can describe a portal but cannot prove BSP clearance. An absent reverse edge alone does not imply a drop.
- Expose crossing geometry for both N4 route selection and L2 player matching. Preserve the source and destination, direction, and crossing interval even when multiple actions later connect the same area pair.

**Exit check:** Two disjoint spans never form a walk portal. An offset doorway uses the correct shared boundary. A sloped opening can be traversable on only one side. A confirmed drop never implies a climb.

### N3.5 — Build a revisioned directed graph

**Relevant files:** [connections and references](../../../src/nav/nav_types.h#L69), [post-load resolution](../../../src/nav/nav_file.cpp#L264), [runtime graph proposal](../modern-techniques.md#geometry-and-runtime-data).

1. Keep authored NAV records editable. Derive an immutable compressed sparse row (CSR) graph with area offsets, destination indices, directions, and references to crossing records. Maintain direct file-ID-to-index and index-to-ID mappings. Preserve Pawn array order independently of any internal reordering.
2. Build a predecessor index referencing each original outgoing edge exactly once. Preserve forward action and cost semantics. Reverse reachability must never insert a reverse walk edge.
3. Report self-links, duplicate edge identities, dangling targets, invalid directions, isolated areas, and weakly versus strongly connected components. Keep geometric feasibility separate from raw connectivity and profile-specific reachability.
4. Bind derived structures to N1 map identity and a topology revision. Use dense indices only within their snapshot. Exclude search costs, parent pointers, mutable occupancy, and player observations from the static graph.
5. Compare memory, build time, and outgoing and incoming iteration costs against current adjacency vectors. Prototype hierarchical regions on large fixtures only after exact connectivity passes. Measure detours and missed connections against unrestricted traversal before recommending a hierarchy.

**Exit check:** In A → B ↔ C, reverse reachability from C includes A, B, and C. Reverse reachability from A includes only A. The graph has two strongly connected components and one weakly connected component. Every predecessor resolves to the original forward edge.

### N3.6 — Make edits and generation safe for all references

**Relevant files:** [edit operations](../../../src/nav/nav_file.cpp#L443), [grid removal](../../../src/nav/nav_grid.cpp#L81), [generation](../../../src/nav/nav_generator.cpp#L529), [N1 publication rules](n01-loading-validation.md#work-sequence).

- Stage creates, duplicates, extent changes, connects, disconnects, merges, and deletions. Remove old grid memberships using the old footprint or rebuild from the staged collection. Reinitialize bounds when areas extend beyond the current grid.
- Maintain ID lookup independently of spatial readiness. Prevent silent ID wraparound or reuse within a revision history. A duplicate receives a new identity. Record which attributes it inherits and leave unrelated tactical references behind.
- Reconcile adjacency, approaches, encounters, spot references, ladders, and dependent routes before retiring old storage. Never redirect references to a surviving merge target without validating the resulting geometry.
- Require a ready index before generation looks up drop destinations. Rebuild after merging and before ladder resolution. Apply the same readiness checks after seeded fill. Keep generation heuristics and save changes in N8.
- Publish related indices and graph data together. Invalidate old cursors, route replies, and in-progress observation pairs. A rejected edit leaves the active revision unchanged. Compare each incremental result to a fresh rebuild.

**Exit check:** Moving an area across cells leaves no stale hit. Removing an area referenced by a ladder or encounter leaves no dangling pointer. Deleting the highest ID and creating a new area cannot transfer earlier observations to the replacement.

### N3.7 — Match player movement without modifying the mesh

**Relevant documents:** [Player learning L1–L5](../../learning/player-navigation-learning.md#work-sequence), [N2 support queries](n02-bsp-contents-collision.md#proposed-query-contract).

1. Accept a bounded sequence of foot samples with simulation time, support state, posture, movement category, and map and graph revision. Use synthetic sequences for N3. Discard continuity after resets, teleports, long gaps, or a revision change.
2. Retrieve nearby candidates, reject incompatible floor or body evidence, then rank by horizontal projection error, height residual, movement direction, previous confirmed area, and plausible travel in elapsed time. Compare the best alternatives. Preserve ambiguity when the evidence cannot separate them.
3. Hold the previous match briefly near a seam. Confirm a crossing only after the motion crosses a compatible directed portal and destination support is established. Count one event per committed crossing. Never infer that all intermediate edges on a shortest route were used between sparse samples.
4. Pair airborne departure and landing separately from ordinary walks. Repeated supported motion outside the mesh contributes coarse coverage evidence. A movement against a one-way edge or across an unsupported gap can become a review candidate, never a new live edge.
5. Associate evidence with source fingerprints, topology revision, stable area IDs, edge direction and crossing identity, and movement rules. Preserve the original evidence after edits but quarantine it from the new graph until a geometry-aware remap verifies both ends, direction, and action. Split and merge ambiguity requires review.
6. Measure floor misclassification, false and missed crossings, ambiguity rate, unmatched coverage, and work per sample. Compare simple seam hysteresis with a short sequence-based matcher only where necessary. Use aggregate diagnostics and discard temporary histories according to L1.

**Exit check:** The bridge replay records zero upper-floor visits. Jitter at a doorway records zero crossings until a genuine passage, which counts once. A jump over an intervening area records no visit there. Observation mode leaves adjacency, route weights, and saved files unchanged.

### N3.8 — Verify Pawn compatibility and hand off to N4

**Relevant files:** [Pawn declarations](../../../scripting/include/navmesh.inc#L711), [native implementations](../../../src/amxx/amxx_nav_natives.cpp#L109), [demo](../../../scripting/navmesh_test.sma).

- Preserve existing signatures, return sentinels, and distinctions between file IDs, Pawn indices, and route handles. Check sparse IDs and index zero. Validate direction arguments consistently, including the documented any-direction sentinel.
- Replace repeated full scans in ID, nearest, containing, neighbor, and route-segment lookup with revision-aware mappings. Verify any corrected center, radius, and tie behavior in release notes.
- Specify a future diagnostic view showing candidate floors, projected points, residuals, raw and usable portals, directed arrows, and match rejection reasons. Keep historical player identities out of the view.
- Test the unchanged demo on Windows x86 and Linux i386. Compare cold, cached, rebuilt, and edited graphs. Record the map fingerprint, graph revision, query coordinates, limits, result IDs, and reason for each discrepancy.

**Exit check:** Existing valid callers receive the expected index types and defaults. N4 can consume a stable directed graph and portal data without depending on the learning collector.

## Acceptance matrix

| Fixture | Required observation |
| --- | --- |
| Four unequal corner contributions | Cached center agrees with bilinear midpoint after every edit. |
| Negative coordinates, shared boundaries, and shuffled insertion | Reference and indexed candidates agree. Ties are stable and visible to learning. |
| Radius smaller than vertical residual | No direct-hit bypass. |
| Larger caller height tolerance | The grid considers the requested range before filtering. |
| Wide area spanning many cells | One candidate per area. A truncated search cannot imply missing coverage. |
| Bridge above a corridor | Correct supporting floor throughout the replay. |
| Disjoint spans, corner contact, or separated parallel edges | No fabricated walkable portal. |
| Partially obstructed, sloped doorway | Crossing evidence refers to the legal interval and direction. |
| One-way drop and reverse lookup | Predecessors preserve travel direction and original action. |
| Doorway jitter, then a crossing | Zero false transitions and one confirmed event. |
| Teleport, launch over another floor, or missing samples | No invented intermediate visits or route counts. |
| Valid support beyond NAV coverage | Unmatched evidence remains separate from the graph. |
| Delete, duplicate, merge, or move an area | Rebuilt indices agree. Old observations never attach by index alone. |
| Reload between two samples | No cross-generation event, even with identical file IDs. |

## Regions within an area

Keep authored area IDs stable. Give each derived connected floor region its own revision-local identity. Identify an edge by source region, destination region, usable portal interval and action variant. A split invalidates all ambiguous player matches. Use consistent boundary ownership and report unresolved seams.

Build profile-specific reachability summaries. Test strongly connected components and candidate choke points by removing a crossing and recomputing directed reachability. An undirected articulation point alone cannot establish a mandatory route. Stress a very large area spanning many grid cells. Compare unique candidate retrieval and memory with exhaustive lookup. [Review decisions](../../architecture/architecture-review.md#navigation-correctness-decisions)

## Revision-local region identity

Identify a runtime region by graph generation, overlay connectivity revision, parent area and local component. Rebuild component membership after splits or merges. Resolve live endpoints again from position and layer before reusing cursors or fields. Numeric component order carries no identity across revisions.

Apply the [floor and portal rules](../geometry-conventions.md#predicate-policy) across lookup, generation and smoothing. Permute area order and repeat exact corner, stacked floor and split then rejoined room tests against exhaustive local connectivity.

## N3 completion checklist

- [ ] Old component IDs cannot reconnect opposite sides of a barrier after renumbering.
- [ ] Geometry and grid fixtures agree with independent references across cell sizes, record orders, and height tolerances.
- [ ] Raw adjacency, verified portals, and profile-dependent feasibility remain distinct. Incoming and outgoing indices agree.
- [ ] Edit and generator checkpoints prevent stale references. Failed changes leave the published graph intact.
- [ ] Synthetic player replays cover supported, ambiguous, unmatched, airborne, and unavailable cases. Observing cannot change a route.
- [ ] Evidence identity and remap rules survive cache rebuilds, edits, and reloads. No live player collection is required to pass N3.
- [ ] Pawn compatibility, runtime graph memory, build cost, and candidate-query timings are recorded on both supported platforms.
- [ ] N4 receives validated geometry and graph data. L2 receives candidate and crossing rules. N5 and N8 receive unverified transitions with reasons.

Start with the asymmetric four-corner area, the stacked bridge, and the disjoint portal. Together they expose how a geometric error can become both a bad route and a false learning event.

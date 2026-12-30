# N2 — BSP contents and collision

Keep BSP collision in portable C++. The Metamod adapter supplies live comparison traces and explicit filters for world, brushes, players and NPCs. Record hull, scope and world revision before comparing results. [Layered architecture](../../architecture/layered-architecture.md)

[Back to the NAV and BSP roadmap](../roadmap.md#goal-and-sequence) · [N1 loading plan](n01-loading-validation.md) · [Modern navigation techniques](../modern-techniques.md#geometry-and-runtime-data)

**Planning only.** The current behavior below comes from source inspection. Proposed contracts, tests, and engine comparisons are future work. N1's validated snapshots and fixtures are prerequisites for final acceptance.

## Outcome

A point ray can pass through a vent while a standing walker cannot. N2 must explain whether the walker starts embedded, hits the entrance, fits only when crouching, or lacks a supporting floor. A failed query must never authorize movement. The same geometry should produce consistent answers for the map generator, pathfinder, Pawn plugins, and the future NPC spawn validator.

**Scope boundary.** N2 owns static contents, collision, surface identification, and the primitives for testing movement. N3 validates NAV geometry. N4 chooses routes and shortcuts. N5 decides which actions a profile can perform. N7 tracks live doors, barricades, and other moving entities. N8 generates links and clearance annotations. N9 handles detailed material and lighting analysis. Live engine calls in N2 serve as a comparison tool.

## Current behavior to reproduce

| Source | Observation and consequence |
| --- | --- |
| [BSPFile::GetLeafIDAtPoint and GetContents](../../../src/bsp/bsp_file.cpp#L205) | Leaf lookup starts at node zero. Contents lookup starts at the world point root but indexes clipnodes. A negative point-tree child identifies a leaf, while a negative clipnode child encodes contents. The two queries can disagree. |
| [TraceNodeRecursive and TraceClipnodeRecursive](../../../src/bsp/bsp_file.cpp#L898) | A solid terminal returns immediately. Neither routine populates the solid-state flags. Invalid indices and depth exhaustion can return the same boolean as a clear trace. |
| [TraceWorld and TraceModel](../../../src/bsp/bsp_file.cpp#L1023) | Output initialization follows some early returns. A short point probe near a hull endpoint can replace the reported hit plane when looking for a texture. Model selection alone carries no live transform. |
| [FindFaceOnNode](../../../src/bsp/bsp_file.cpp#L871) | A single face is accepted directly. Multiple faces can fall back to the nearest centroid. These shortcuts can assign a plausible but unverified texture or light sample. |
| [GetGround](../../../src/bsp/bsp_file.cpp#L1087) | The method tries the requested hull, then potentially a crouching hull and a point. A positive fraction is required. The returned endpoint does not identify the successful hull or distinguish its origin from floor contact. |
| [NAV generator](../../../src/nav/nav_generator.cpp#L399) and [path smoothing](../../../src/nav/nav_path.cpp#L242) | Generation can accept feet and waist rays after hull checks fail. Flood fill also traces selected brush models. Smoothing uses an elevated point ray and accepts fractions of at least 0.99. These checks cannot establish full-body clearance. |
| [Pawn bindings](../../../src/amxx/amxx_bsp_natives.cpp#L338) and [public include](../../../scripting/include/navmesh.inc#L213) | Line and hull calls report a hit boolean. The existing `_ex` forms add texture output. They do not expose a complete trace status, fraction, or solid flags. |

## Proposed query contract

Use an explicit validity result alongside collision fields. Preserve the current public hull identifiers in [bsp_types.h](../../../src/bsp/bsp_types.h#L33). Test point, standing, large, and crouching hulls independently. Verify each engine hull mapping and origin convention before comparing results.

| Case | Required observation | Strict movement decision |
| --- | --- | --- |
| Clear sweep | Valid, no obstruction, fraction 1, endpoint equals destination | Clearance passes. Check support separately. |
| Entry from open space | First blocking boundary, bounded fraction, consistent endpoint and outward normal | Stop before the obstruction |
| Starts solid and exits | `startsolid` true, `allsolid` false | Reject initial placement even if the endpoint is clear |
| Entirely solid | Both flags true, no valid impact plane | Reject |
| Zero-length probe | Classify occupancy at the requested origin without inventing a normal | Use for position clearance only |
| Missing map, invalid input, unsupported hull, or traversal error | Explicit reason, initialized outputs, no usable hit metadata | Reject or defer |

For embedded starts, measure the engine's fraction and endpoint conventions rather than deriving flags from the fraction. Record raw contents separately from blocking policy. Preserve the requested hull, model index, coordinate frame, and validity of plane and surface fields. A hull sweep returns the hull origin at impact. A ground query must label the supported feet position and any estimated contact separately.

## Work sequence

### N2.1 — Establish fixtures and engine comparisons

**Relevant files:** [N1 fixtures](n01-loading-validation.md#work-sequence), [BSP declarations](../../../src/bsp/bsp_file.h), [engine trace interface](../../../sdk/hlsdk/engine/eiface.h#L77), [demo plugin](../../../scripting/navmesh_test.sma).

1. Extend the proposed core test target with synthetic planes, leaves, clipnodes, and brush models. Include deliberately different point and hull trees so using the wrong array cannot accidentally pass.
2. Build a geometry set covering flat ground, a sloped plane, stairs, a thin wall, a low ceiling, a narrow vent, a ledge, stacked floors, and a water volume. Specify expected outcomes independently of the implementation.
3. Plan a server-side comparison command for point contents, line, hull, and model traces. Run engine calls on the main thread. Record build, map fingerprint, hull bounds, start and end, ignored entity, brush pose, collision filters, and both results.
4. Compare like geometry. Isolate world-only rays from live actors and solid brushes. If the engine hits a separate entity, classify the sample as a scope mismatch and repeat against controlled geometry. Keep commercial map files outside automated fixtures.
5. Establish tolerances for fraction, endpoint distance, and normal angle from controlled boundary cases before running the full suite. Require exact agreement on validity and solid flags for comparable inputs. Report ambiguous edge contacts separately.

**Exit check:** A recorded query can be replayed offline and on a matching server. The baseline exposes the wrong-tree lookup, embedded-start flags, and silent ground fallback.

### N2.2 — Correct point contents and bound traversal

**Relevant files:** [BSP records and contents](../../../src/bsp/bsp_types.h), [point queries](../../../src/bsp/bsp_file.cpp#L205), [leaf contents](../../../src/bsp/bsp_file.cpp#L408).

- Resolve point queries from the requested model's point root. Walk BSP nodes, decode negative children as leaf indices, validate the final index, then read the leaf's contents. Share this logic between world leaf and point-contents queries.
- Keep hull occupancy on the selected clipnode tree. Decode its terminal contents directly. Check every root, child, plane, finite coordinate, and traversal budget even for post-load queries.
- Specify how points exactly on a plane select a side. Compare empty space, solid, water, slime, lava, sky, and directional currents where fixtures permit. Record any engine normalization of currents separately from raw leaf values.
- Preserve legacy missing-data behavior only at the compatibility boundary. Strict code must distinguish an invalid query from empty space.

**Exit check:** Every valid world point agrees with the contents of its resolved leaf. A nonzero model root, invalid terminal, or cyclic test graph cannot cause an unbounded walk or a false clear result.

### N2.3 — Reconstruct reliable point and hull sweeps

**Relevant files:** [BSPTraceResult](../../../src/bsp/bsp_types.h#L156), [recursive traces](../../../src/bsp/bsp_file.cpp#L898), [TraceModel](../../../src/bsp/bsp_file.cpp#L1043).

1. Initialize results before validation. Distinguish invalid requests, clear traversal, and collision internally. Verify that requesting no output structure gives the same hit decision as requesting full details.
2. Track initial occupancy, whether any open interval was visited, and the first blocking entry. Continue far enough to distinguish a solid start that exits from full containment. Include a start-inside, exit, and re-entry case.
3. Visit the near interval first, preserve global segment fractions through splits, and retain the actual boundary plane. Check reverse-direction hits, plane distance sign, and normal orientation. Invalidate the plane for fully embedded traces.
4. Measure engine contact offsets on both sides of axial and slanted planes. Document how to handle parallel, grazing, endpoint-only, very short, and zero-length queries. Never use a generic near-one fraction threshold as proof of clearance.
5. Use the compiled hull representation once. Avoid adding a second body expansion. Reject unsupported custom hulls for strict use until a separate verified method exists.

**Exit check:** All four hulls pass the solid-state matrix. A near-end obstruction remains blocking. Reusing a result after an invalid request cannot expose an earlier hit.

### N2.4 — Separate world, brush, and surface results

**Relevant files:** [TraceWorld](../../../src/bsp/bsp_file.cpp#L1023), [face selection](../../../src/bsp/bsp_file.cpp#L871), [BSP entity parsing](../../../src/bsp/bsp_entity.cpp), [flood-fill brush scan](../../../src/nav/nav_generator.cpp#L744).

- Define three explicit static queries: world model only, one selected brush model, and world plus a caller-approved set of static brushes. Record the winning model and fraction. Resolve ties deterministically and combine occupancy flags across candidates.
- Verify model coordinates, pivot, origin, and transform against a known translated and rotated brush. Transform hits back to query space. Test point and hull behavior separately. Mark unsupported poses unavailable if parity cannot be established. Do not treat a trigger or a movable door as permanent floor by default.
- Keep collision planes independent of render-surface lookup. Check polygon containment even for a single candidate. At seams or invisible clip surfaces, return unknown or explicitly approximate metadata when a face cannot be verified. A texture probe must never alter the original collision plane or fraction.
- Check texture, material, and face-light consumers with adjacent coplanar faces using different textures. Keep surface enrichment optional for high-volume movement sweeps.

**Exit check:** Adding surface metadata does not change the collision result. World-only and selected-model tests identify the expected blocker. A non-solid trigger does not become a walkable platform.

### N2.5 — Define strict ground, clearance, and direct travel queries

**Relevant files:** [GetGround](../../../src/bsp/bsp_file.cpp#L1087), [generator movement checks](../../../src/nav/nav_generator.cpp#L421), [NPC placement contract](../../npc/phases/02-entity-lifecycle.md#work-sequence).

- Accept an explicit body origin or foot position and convert once. Return floor height, supported origin, drop distance, normal, slope, and hull used. Test already-grounded positions separately from starts inside the floor.
- Add strict occupancy, standing, crouching, ceiling, and clearance checks. A standing test fails in a crouch-only vent. An optional diagnostic may report that crouching succeeds. Keep any legacy fallback confined to its documented wrapper.
- Build direct walking checks from body sweeps and continuous support checks. Use caller-supplied step, slope, and drop limits. Evaluate stepping with upward clearance, horizontal movement, and supported descent. Detect narrow gaps and ledge loss even when the hull can pass straight over them.
- Define water-depth queries using bounded contents transitions. For wall thickness, report the first contiguous solid interval along a point ray. Return an incomplete result when the bounded search never exits. Test two walls separated by air.
- Make unknown support, unsupported posture, bad input, and insufficient clearance distinguishable. N4 and N5 decide whether to detour or request another action.

**Exit check:** A standing walker rejects a low vent, unsupported shortcut, steep slope, and blocked step. An explicitly crouching body can pass a valid vent. A grounded body reports zero support distance within the measured tolerance.

### N2.6 — Evaluate clearance fields and trajectory sweeps

**Relevant documents:** [Modern geometry techniques](../modern-techniques.md#geometry-and-runtime-data), [N1 cache dependencies](n01-loading-validation.md#derived-data-cache-contract).

1. Compare sparse clearance tiles against exact hull queries on a bridge over a corridor. Key samples by vertical layer, static geometry identity, resolution, and body assumptions. Mark uncertain cells unknown. Verify that the sampler never borrows clearance from another floor.
2. Benchmark candidate filtering at several resolutions. Record peak memory, preprocessing time, rejected valid positions, and unsafe candidates. Require exact confirmation before approving movement. Keep the direct-query path available without cached data.
3. Specify a swept-trajectory check for a supplied motion curve. Subdivide by travel distance and curvature with a bounded error and work limit. Check takeoff, overhead clearance, flight, landing body fit, and support. Return inconclusive if the budget is exhausted.
4. Compare short arcs against recorded server motion under matching gravity and hull settings. Include a thin beam near the apex, low landing ceiling, and an unsupported landing. Leave launch selection and link generation to N5 and N8.

**Exit check:** The reference cases distinguish clear, blocked, and inconclusive motion. Record whether clearance preprocessing earns its memory cost. N2 can complete using exact queries if the optimization offers no measurable benefit.

### N2.7 — Migrate callers and verify compatibility

**Relevant files:** [Pawn natives](../../../src/amxx/amxx_bsp_natives.cpp), [navmesh.inc](../../../scripting/include/navmesh.inc), [path builder](../../../src/nav/nav_path.cpp), [NAV generator](../../../src/nav/nav_generator.cpp).

- Preserve existing Pawn signatures, hull IDs, optional outputs, and NAV aliases. Document the intentional contents correction and any measured endpoint differences. Introduce a separate detailed query contract rather than changing the meaning of the existing texture-returning `_ex` calls.
- Test unloaded maps, invalid hulls, invalid model indices, missing optional outputs, small texture buffers, and repeated calls with reused output arrays. Ensure legacy hit booleans are never the sole validity check in strict consumers.
- Audit both full generation and seeded flood fill. Distinguish point samples used to find a candidate floor from hull checks that authorize a link. Record where standing and crouching origin offsets are applied. Prevent failure of a required hull sweep from being overridden by feet and waist rays.
- Provide N4 with failing shortcut fixtures and an exact direct-walk query. N8 receives the same fixtures for generation. Keep route optimization and mesh generation changes in their owning phases.
- Run the unchanged demo and a future detailed comparison harness on Windows x86 and Linux i386. Save minimized mismatch cases with map identity, coordinates, expected scope, and results.

**Exit check:** Existing valid Pawn callers compile and run. Detailed queries expose invalidity, solid flags, and support explicitly. Every affected consumer has a documented migration or a regression test assigned to its phase.

## Acceptance matrix

| Fixture | Required observation |
| --- | --- |
| Point and collision trees disagree | Point contents follow the resolved BSP leaf. Hull occupancy follows its own tree. |
| Embedded start, exit, then re-entry | Starts solid, encounters open space, and never reports full containment. |
| Zero-length probe inside solid | Occupied with no fabricated collision plane. |
| Grazing corner or hit in final 1% of travel | Measured boundary policy applies. A confirmed hit blocks movement. |
| Crouch-only vent | Standing fails, crouching succeeds, point visibility remains independent. |
| Sloping floor and low step under a beam | Ground slope and head clearance are checked independently. |
| Narrow pit under an unobstructed sweep | Straight-line clearance passes but walking support fails. |
| Two coplanar textures or invisible clip plane | Surface provenance is explicit. Collision geometry remains unchanged. |
| Transformed brush and overlapping trigger | Correct model and query space are reported, or unsupported scope is explicit. |
| Stacked floors and stale clearance tiles | Correct layer is selected and stale data is ignored. |
| Thin beam along a jump arc | Collision or inconclusive result. No unverified clearance. |
| Invalid input after an earlier hit | No stale plane, texture, contents, or successful movement result. |

## Filter parity fixtures

Use one purpose-specific [collision filter contract](../../architecture/engine-integration.md#collision-filter-contract) across placement, traversal, vision and combat. Compare point and compiled hull traces at the same doorway with player clips, monster clips and a non-solid trigger. Record intentional differences, start-solid exits, contact normal tolerances and moving brush transforms. Test two entities sharing an index across lifetimes so an obsolete exclusion cannot hide a new blocker.

## Differential collision suite

Apply [geometry conventions](../geometry-conventions.md) to analytic rooms and the live host. Sweep both directions at seams, near slope and step limits and from start-solid positions. Compare fraction, normal, terminal contents, support and contact identity within measured bounds.

Move and rotate a brush while holding the static BSP fixed. Sample transform and hull at the same instant. Report static, transformed and live results separately. A changed runtime contact cannot silently change the static reference.

## N2 completion checklist

- [ ] Each supported filter and hull has independent boundary evidence and a minimized discrepancy fixture for failures.
- [ ] N1 fixtures cover separate point and hull trees, valid and invalid terminals, transformed models, and optional surface data.
- [ ] Engine comparison records include query scope, build, hull mapping, tolerances, and explanations for every unresolved discrepancy.
- [ ] Contents, solid flags, fractions, normals, and support are consistent for all supported static cases. Unknown geometry cannot approve traversal.
- [ ] Strict queries never silently shrink a hull. Legacy Pawn behavior and intentional corrections are documented and tested.
- [ ] Clearance and trajectory experiments have recorded costs, fallback behavior, and explicit limits. No live entity state enters the static cache.
- [ ] N3 receives reliable floor and portal checks. N4 receives shortcut fixtures. N5 receives traversal primitives. N7–N9 receive brush, generation, and surface boundaries.

Start with the mismatched point and clip trees and the two embedded-start traces. They isolate the contents and solid-state errors before surface lookup or movement rules complicate diagnosis.

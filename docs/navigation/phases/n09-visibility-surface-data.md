# N9 — Visibility, audibility, lighting, and surface data

NavMesh Core provides static evidence. The shared engine adapter performs live checks, NPC Core owns recognition, and AMXX reports status. Test that an unavailable hook cannot produce a confirmed sighting. [Layered architecture](../../architecture/layered-architecture.md)

[NAV and BSP roadmap](../roadmap.md#goal-and-sequence) · [N2 query contract](n02-bsp-contents-collision.md#proposed-query-contract) · [N7 obstacles](n07-runtime-obstacles.md) · [N8 generation](n08-nav-generation-editing.md) · [Player learning](../../learning/player-navigation-learning.md#work-sequence)

**Planning only.** Current behavior comes from source inspection. The contracts, fixtures, measurements and controls below are proposed work. No live player collection is needed to develop the baseline.

## Outcome

Give callers enough information to decide whether a direct check is worthwhile, what a trace actually hit, and how reliable the result is. Preserve the difference between potential visibility, a clear ray and an NPC recognizing a target. Apply the same distinction to potential audibility, a sound estimate and an NPC reacting.

Consider a player running across a metal catwalk above a zombie. The two leaves may share visibility while an opaque panel blocks a standing eye ray. A footstep event could still reach the zombie under the game mode's hearing rules. A human guard might see the player's head from a different angle. Historical traffic on the catwalk can guide a search after contact is lost. It cannot reveal which player is there now.

N2 supplies collision and verified face identity. N9 enriches those results and supplies potential sets, direct trace evidence and sampled exposure. N7 supplies changing obstacle state. N10 ranks tactical choices. NPC Core owns attention, memory, recognition and reactions.

## Current behavior to reproduce

| Source | Observation and regression risk |
| --- | --- |
| [Leaf checks](../../../src/bsp/bsp_file.cpp#L243) and [point helpers](../../../src/bsp/bsp_file.cpp#L378) | CheckVis returns true for missing VIS, invalid leaves, same-leaf pairs and invalid offsets. Point helpers resolve two leaves and perform potential checks. No eye ray, range or sound event is required. |
| [PVS size](../../../src/bsp/bsp_file.h#L36), [decompression](../../../src/bsp/bsp_file.cpp#L273) and [counts](../../../src/bsp/bsp_file.cpp#L361) | Row size uses all leaves. Counting maps leaf k to bit k − 1. A bad offset can fill the row with ones. A truncated stream can leave zeroed bytes and still report success. Check boundaries against [world model visleafs](../../../src/bsp/bsp_types.h#L113). |
| [PAS expansion and pair checks](../../../src/bsp/bsp_file.cpp#L307) | DecompressPAS unions the source PVS with rows selected by that original PVS. CheckPAS separately checks intermediate leaves. Both can repeat decompression and allocation. Compare their behavior when an intermediate row is missing. |
| [Pawn row access](../../../src/amxx/amxx_bsp_natives.cpp#L176) and [include](../../../scripting/include/navmesh.inc#L133) | The wrappers allocate a row and copy up to the requested number of bytes into cells. The include describes precomputed PAS while the implementation derives it. Changing row length or fallback semantics could affect plugins. |
| [Face selection](../../../src/bsp/bsp_file.cpp#L871) and [texture tracing](../../../src/bsp/bsp_file.cpp#L1067) | A single node face wins immediately. Multiple candidates can fall back to the nearest centroid. A plausible texture on an adjacent face can contaminate material and light samples. |
| [Material rules](../../../src/bsp/bsp_file.cpp#L534) and [flags](../../../src/bsp/bsp_file.cpp#L581) | Name prefixes and substring matches classify surfaces. Unmatched nonempty names fall back to concrete. Flags use the first matching texinfo record. Two faces sharing a texture can require different treatment. |
| [Surface light](../../../src/bsp/bsp_file.cpp#L616) and [point light](../../../src/bsp/bsp_file.cpp#L731) | Face sampling projects onto a 16-unit grid, clamps coordinates and bilinearly samples one RGB plane. Missing light data can return success with white at 255. Point sampling traces the world. The face carries [four style slots](../../../src/bsp/bsp_types.h#L142). |
| [Leaf ambient](../../../src/bsp/bsp_file.cpp#L413) and [Pawn description](../../../scripting/include/navmesh.inc#L332) | Four stored channels are exposed as lighting/audio. The accessor reads leaf bytes without sampling a lightmap. Treat channel interpretation as a separate compatibility check. |

## Proposed query contract

Each answer carries a value when available, status, reason, source revision and evidence type. Distinguish valid, approximate, unavailable, invalid input, malformed data, stale and budget-deferred results. A valid negative remains distinct from an unanswered query.

| Request | Evidence returned | Caller rule |
| --- | --- | --- |
| Potential visibility (PVS) | Ordered leaf pair or complete validated bit row | Cull only on a trusted negative under a compatible visibility policy. Unknown keeps the candidate for direct checks. |
| Potential audibility (PAS) | Derived row, method and completeness | Use for coarse prioritization. A positive alone cannot create a hearing event. |
| Sight sample | Eye and target samples, clear/blocked rays, hit reason and obstacle revision | Require current checks for live decisions. Partial coverage cannot certify complete concealment. |
| Sound estimate | Actual event class, range, attenuation components, listener profile and uncertainty | Apply caller thresholds and expiry. Preserve unknown occlusion and missing inputs. |
| Surface sample | Model, face, texture coordinates, flags, material and mapping source | Keep each field independently valid. Preserve N2 hit position, plane and fraction. |
| Lighting | Sample location, RGB, brightness, styles and evaluation mode | Distinguish static surface light from live style evaluation, ambient channels and estimated area illumination. |

For a missed frame budget, defer low-priority work. An unresolved sight check cannot confirm a target or authorize a hidden spawn. Keep legacy Pawn behavior documented and isolate compatibility defaults at the boundary. Plan status-aware access with N11.

## Player learning contract

Extend [L3 aggregation](../../learning/player-navigation-learning.md#work-sequence) with optional context on matched crossings. A server without NPCs can contribute. Default to local observation when enabled. Keep sharing separately opt-in.

| Observation | Permitted use | Limitation |
| --- | --- | --- |
| Repeated movement through a lit corridor or shaded vent | Compare directional travel times and route choices within equivalent movement and obstacle conditions. | Traffic alone cannot establish stealth, safety or preference for darkness. |
| Verified ground contact and a server-reported footstep | Compare event frequency by material, stance and movement class. Flag unexpected mappings for review. | A floor texture alone cannot establish emission or reception. |
| Clear and blocked sample rays along an approach | Prioritize blind-corner audits and compare sampled exposure with N8 encounter annotations. | A clear ray cannot establish that a human noticed someone. |
| Missing VIS, ambiguous faces, stale doors or unavailable styles | Count coverage gaps and prioritize fixtures. | Exclude these from measurements requiring the missing field. Never record unknown light as darkness or full brightness. |

Aggregate by BSP/NAV fingerprints, directed crossing, profile, rules, sampler and mapping versions, and coarse obstacle context. Keep static and live samples separate. Record eligible opportunities, valid samples, missing reasons and independent round support. Cap repeated contributions, decay old evidence and avoid retaining player identifiers, raw view histories or live opponent locations.

Use N6 frame and storage budgets. Reuse validated samples where possible and record dropped observations to reveal sampling bias. With BSP alone, summarize coarse floor-aware coverage for N8. Require a reliable NAV match before assigning route statistics.

In **observe** mode publish diagnostics only. In **shadow** compare candidate guidance against baseline decisions on held-out rounds. In **apply** allow N10 to consume approved, bounded historical summaries. No mode changes VIS bits, material mappings, lightmaps, collision or perception thresholds automatically. Reset incompatible summaries and verify that disabling guidance restores baseline decisions.

## Work sequence

### N9.1 — Freeze reference behavior and fixtures

**Relevant files** — [BSP interface](../../../src/bsp/bsp_file.h), [BSP types](../../../src/bsp/bsp_types.h), [Pawn include](../../../scripting/include/navmesh.inc).

- Build an offline fixture set with hand-authored expected rows, known face polygons, tiny RGB grids and explicit style weights. Record legacy C++ and Pawn outcomes separately from the expected answers.
- Capture ordered leaf IDs, raw offsets, decoded bytes, hit face, projected coordinates, sampled values and fallback reasons. Compare selected known-map points with engine observations on the server thread.
- Separate deterministic results from timing, allocation and cache counters. Record mismatches by stage so a leaf lookup failure cannot masquerade as a lighting error.

**Exit check** — Reproduce a missing-light fallback and a same-leaf potential positive behind an obstruction. Each has a distinct explanation.

### N9.2 — Specify one bounded PVS decoder

**Relevant files** — [leaf lookup](../../../src/bsp/bsp_file.cpp#L205), [PVS checks](../../../src/bsp/bsp_file.cpp#L243), [row size](../../../src/bsp/bsp_file.h#L36).

- Reconcile world visleafs, total leaves, reserved leaf zero and public buffer size. Verify the first and last valid bits around 7, 8, 9, 16 and 17 visible leaves. Mask padding before counting or combining rows.
- Distinguish absent VIS and the no-row sentinel from out-of-range offsets. Bound input and output independently. Detect dangling zero markers, zero-length runs, overlong runs and premature end of data.
- Derive pair checks, counts and exports from the same validated semantics. Define same-leaf handling explicitly. Validate the full row before returning a short caller-requested prefix.

**Exit check** — Every valid ordered pair agrees with the reference mask and count. No partial decode becomes a trusted negative.

### N9.3 — Validate derived PAS and sound estimates

**Relevant files** — [PAS routines](../../../src/bsp/bsp_file.cpp#L307), [point wrappers](../../../src/amxx/amxx_bsp_natives.cpp#L138).

- Compare the existing union with independent fixture rows and engine results where available. Use the original source mask to select contributors. Test a chain where repeatedly expanding newly added bits would reach one room too far.
- Propagate incomplete contributors. Keep verified positive evidence and mark unresolved negatives uncertain. Specify event-source and listener ordering without assuming symmetry.
- Model event volume, class, distance falloff, listener sensitivity and optional obstruction loss as configurable inputs. Test doors, water and material modifiers separately. Report every applied term and label estimates when live inputs are missing.

**Exit check** — Pair and row PAS agree. A nearby footstep and a distant gunshot can produce different estimates for the same leaf pair. Silence creates no event.

### N9.4 — Cache rows and batch candidate filtering

**Relevant files** — [BSP lifetime](../../../src/bsp/bsp_file.cpp#L29), [N6 lifecycle](n06-async-lifecycle.md), [modern techniques](../modern-techniques.md).

- Key immutable rows by BSP revision, source leaf, row type and decoder policy. Use a byte-limited cache with eviction, bounded worker scratch space and an uncached fallback. Prevent stale publication after unload or replacement.
- Group requests by source leaf in contiguous arrays. Preserve input order and per-item status. Filter by range, view cone and trusted potential data before scheduling direct traces.
- Compare scalar and optional SIMD filters on boundary distances, grazing hull bounds, stacked floors, duplicate candidates and partial vector batches. Keep scalar handling for uncertain boundaries.
- Measure cold and warm latency, high-percentile frame cost, allocations, bytes retained, evictions and traces avoided under horde loads. Set defaults from measurements.

**Exit check** — Scalar, batched, cached and forced-eviction results agree. Map replacement during a batch cannot deliver old rows to new requests.

### N9.5 — Resolve faces, coordinates and materials

**Relevant files** — [face lookup](../../../src/bsp/bsp_file.cpp#L871), [material mapping](../../../src/bsp/bsp_file.cpp#L534), [WAD lookup](../../../src/bsp/wad_file.cpp#L142).

- Consume N2 face confidence. Check plane distance, polygon containment, signed edge order and brush-local transforms. Keep seams and invisible clip hits explicit. Project S/T with the selected face's texinfo and test negative, scaled and rotated coordinates.
- Preserve original texture names. Define deterministic precedence for map overrides, configured material tables, built-in heuristics and unknown. Version mappings and report conflicts, missing external textures and fallback use.
- Distinguish texture masking, actual opacity, fluid, sky, animation, collision and breakability. Resolve entity rules and current destruction state through N7. A glass name alone grants no permission to see, shoot or walk through a brush.

**Exit check** — Adjacent faces sharing a plane or texture retain their own metadata. Overrides change classification without changing the collision result.

### N9.6 — Verify lightmaps and ambient data

**Relevant files** — [light sampling](../../../src/bsp/bsp_file.cpp#L616), [leaf channels](../../../src/bsp/bsp_file.cpp#L413), [Pawn light queries](../../../src/amxx/amxx_bsp_natives.cpp#L1016).

- Validate projected bounds, grid dimensions, offsets and full RGB spans for every active style. Test style terminators and invalid later planes. Reject off-face points before clamping numerical edge noise.
- Compare exact corners, midpoint interpolation, negative texture origins and weighted brightness with hand-calculated samples. Keep raw RGB separate from display correction. Report static-only results when live style weights are unavailable.
- Verify leaf channel meanings against known samples. Keep ambient sound channels separate from illumination. For area brightness report sample locations, coverage and spread across supported surfaces. Avoid extrapolating a single floor luxel to an entire room.

**Exit check** — A black sample, a white sample, an unlit face, an invalid light span and a missing live style each produce distinguishable evidence.

### N9.7 — Connect live sight checks and tactical analysis

**Relevant files** — [N7 runtime contract](n07-runtime-obstacles.md#proposed-runtime-contract), [N8 generation](n08-nav-generation-editing.md), [tactical references](../reference-improvements.md#horde-navigation-and-tactical-queries).

- Sample profile-specific eyes and target bounds at standing and crouched heights. Combine N2 static traces with current N7 blockers and game-mode transparency rules. Recheck changed dependencies before consuming a result.
- Complete N8 visibility-dependent encounters by sampling each directed approach. Record spot ID, first reveal distance normalized along the crossing, coverage and revision. Distinguish unfinished analysis from a verified empty list.
- Supply N10 with exposure samples and per-observer spawn vetoes. Require current checks for every relevant observer and a separate occupancy test. Return no eligible location if concealment cannot be verified.

**Exit check** — Reversing a corner changes reveal order. Opening a door changes current sight without rebuilding static PVS. A second observer can veto a reinforcement point.

### N9.8 — Replay learning and verify integration

**Relevant files** — [Pawn bindings](../../../src/amxx/amxx_bsp_natives.cpp), [player learning](../../learning/player-navigation-learning.md), [N6 budgets](n06-async-lifecycle.md#player-learning-contract).

- Replay synthetic crossings with repeated traffic, missing samples, mismatched material versions and mid-crossing door changes. Compare eligible opportunities with collected samples by context.
- Test legacy Pawn byte counts, small buffers, invalid IDs and output defaults. Document compatibility differences and propose N11 diagnostics for row bits, trace causes, face selection, material provenance, style contributions and cache pressure.
- Compare off, observe, shadow and apply on identical inputs. Measure held-out prediction error, coverage and server cost. Reject guidance that relies on hidden state or fails rollback.

**Exit check** — Observation leaves decisions unchanged. Approved history can rank legal choices while identical live inputs produce identical sight and sound evidence in every mode.

## Acceptance matrix

| Fixture | Required result |
| --- | --- |
| Reserved leaf zero and a final partial byte | No shifted bits or padding counted as leaves. |
| Absent VIS, invalid offset and truncated run | Distinct diagnostics and no unjustified rejection. |
| Small Pawn output buffer | Correct prefix and copy count without a partial cached row. |
| Four-room PAS chain | Expansion stops at the documented depth. |
| Same potential pair with different sound levels | Event-specific estimates retain attenuation details. |
| Cache disabled, tiny cache and concurrent replacement | Equivalent valid answers and no stale publication. |
| Stacked catwalk and grazing view cone | Scalar and optimized candidate lists agree. |
| Coplanar textures and invisible clip surface | Verified face or explicit uncertainty with unchanged collision. |
| Animated masked brush and broken glass | Material, visibility and interaction state stay independent. |
| Missing WAD and custom material override | Mapping source and unavailable fields remain visible. |
| Known RGB grid with two styles | Interpolation and style contributions match reference values. |
| Leaf ambient channels without lightmaps | No fabricated surface brightness. |
| Blind corner and door transition | Directional encounters and current sight remain distinguishable. |
| Two observers and an exhausted trace budget | No unverified hidden spawn. |
| Repeated human routes and stale context | Capped evidence, no invented perception and reversible guidance. |

## Sensory evidence and enrichment

Carry potential-set result, physical ray, field of view, noticeability, recognition and attack eligibility as distinct stages. N9 supplies the first two and evidence such as illumination. Phase 4 owns the next three. Combat rechecks eligibility at impact. Test unreliable lighting, peripheral motion, temporary smoke, flash recovery, ambient masking and a sound directly above the listener. Keep direction and uncertainty explicit.

Cache only observations with valid dependencies. A changed observer pose, moving cover or expired smoke invalidates affected dynamic samples. Publish completed N8 encounter sections against the original map and graph fingerprints. [Engine filters](../../architecture/engine-integration.md#collision-filter-contract) · [Learning rules](../../learning/architecture.md)

## Evidence lifetime and cost

Use the [perception sequence](../../runtime/information-boundaries.md#perception-and-memory) to prioritize direct traces. Test a crouching target partially exposed at a moving brush, an eye crossing a leaf boundary and a door changing while a worker result waits. Invalidate stale pose and occluder dependencies before reuse.

Compare received client pose, potential visibility, actual sight, hearing and weapon contact as separate observations. Probe sound through joined rooms and material uncertainty at seams. A late coarse query cannot refresh old sensory evidence.

## N9 completion checklist

- [ ] Only current, authorized observations enter target memory and uncertain materials cannot authorize penetration.
- [ ] Point, pair, row and count semantics agree across valid fixtures and expose fallback behavior.
- [ ] Cached, uncached and batched queries satisfy the same contract within measured budgets.
- [ ] Face, material, style and ambient evidence is independently verifiable.
- [ ] N8 receives directional encounter results and N10 receives exposure and audibility inputs with uncertainty.
- [ ] Server learning respects evidence quality, privacy, mode boundaries and rollback.
- [ ] N11 receives compatibility and diagnostic requirements. N12 receives deterministic fixtures and performance baselines.

**Start with N9.1 and N9.2.** Verify the last visible bit, short rows and missing-data behavior before optimizing. A cache can reproduce a decoding mistake consistently across every downstream query.

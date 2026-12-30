# N11 — Pawn API, operator controls and diagnostics

One AMXX binding layer registers navigation and optional NPC APIs. Test two plugin lifetimes alongside an internal NPC consumer. Legacy clearing affects legacy paths only. Verify automatic delivery without the demo and shared limits when it polls. [Layered architecture](../../architecture/layered-architecture.md)

[NAV and BSP roadmap](../roadmap.md#goal-and-sequence) · [N6 lifecycle](n06-async-lifecycle.md) · [N10 tactical queries](n10-tactical-queries-shared-routes.md) · [Player learning](../../learning/player-navigation-learning.md#work-sequence) · [N12 release](n12-release-verification.md)

**Planning only.** The current include, bindings and demo establish the compatibility baseline. Proposed API families describe behavior. Final names and signatures follow a compatibility review.

## Outcome

An existing Pawn plugin can still load a map and request a path. A newer plugin can explain why a tall zombie cannot use a vent, inspect the rejected portal, and distinguish missing geometry from a temporary obstruction. An operator can review server learning without exposing live enemy positions or changing gameplay.

Deliver three views of the same result. Pawn receives bounded, typed outputs. Authorized operators see a concise explanation and optional overlay. An offline developer can replay the decision using the same core rules.

## Current behavior to reproduce

| Source | Observation and regression risk |
| --- | --- |
| [Include](../../../scripting/include/navmesh.inc) and [registration entry points](../../../src/amxx/amxx_api.cpp#L12) | A static name comparison finds 97 native declarations matching 97 registration names and the include declares two forwards. Name parity leaves types, defaults, buffer units and runtime semantics to verify. |
| [Area queries](../../../scripting/include/navmesh.inc#L703) and [segment lookup](../../../src/amxx/amxx_nav_natives.cpp#L611) | Area ID and index are different. Segment lookup scans current areas by pointer to return an index. Reload can invalidate the caller's interpretation of a previous result. |
| [Path storage](../../../src/amxx/amxx_api.cpp#L3) and [clear all](../../../src/amxx/amxx_nav_natives.cpp#L709) | Active paths share a global table. Clearing it affects all consumers. A path ID alone does not describe ownership or map revision. |
| [Completion polling](../../../src/amxx/amxx_nav_natives.cpp#L564), [conditional frame hook](../../../src/amxx/amxx_api.cpp#L111) and [module configuration](../../../src/moduleconfig.h#L31) | Pawn can poll manually. Automatic frame processing depends on Metamod integration. Verify the actual build and prevent double delivery or budget overruns when both paths run. |
| [Demo callback](../../../scripting/navmesh_test.sma#L68) | The demo tracks a limited task range and destroys successful paths after processing the global forward. Exercise unrelated requests, IDs above 255 and disconnected clients. |
| [Demo commands](../../../scripting/navmesh_test.sma#L21) | Existing chat commands use ADMIN_ALL and include paths, PVS, ground and lighting probes. Sensitive overlays and state-changing controls need separate authorization. |
| [Core target](../../../CMakeLists.txt#L60) | A standalone library exists. The async manager and Pawn bindings are module sources. Offline replay must declare which services it simulates. |

## Proposed public contract

| Topic | Rule |
| --- | --- |
| Compatibility | Freeze existing names, numeric enums, tags, parameter order, defaults, return conventions and forwards. Describe any unavoidable correction with old and new examples, migration steps and release impact. |
| Capability discovery | Report interface version and available features independently of BSP/NAV loaded state. Show how optional consumers load safely when a newer native is absent. |
| Coordinates and identity | State origin convention, hull reference, units, direction, index base and sentinel for each field. Pair transient indices with their map revision. Keep area IDs, entity references, requests and path handles distinct. |
| Output | Separate query status from valid zero values. Define which outputs change on failure. Specify capacity in cells, bytes, vectors or characters, terminator rules, written count and required size. Support bounded pages tied to a stable revision. |
| Lifetime | Bind new requests and results to an N6 consumer instance. Document creation, cancellation, completion, release, invalidation and callback reentrancy. Never expose raw engine or C++ pointers. |
| Cost | Mark calls as constant-time reads, bounded synchronous queries, queued jobs or offline operations. Expose busy, deferred, stale, unsupported, partial and failed states with stable reason codes. |

## Player learning contract

Use [L5 persistence](../../learning/player-navigation-learning.md#work-sequence), [N8 review](n08-nav-generation-editing.md#player-learning-contract), [N9 evidence limits](n09-visibility-surface-data.md#player-learning-contract) and [N10 guidance](n10-tactical-queries-shared-routes.md#player-learning-contract).

- Keep off, observe, shadow and apply distinct. Display configured and effective mode, fallback reason, map identity, evidence age, dropped samples, storage use and last successful update. Recommend local observe for first deployment. Sharing requires separate opt-in.
- Separate permissions for inspection, mode changes, evidence management and topology approval. Check permissions at execution time. Audit operator actions by revision and outcome without including player histories.
- Provide notice text, per-map exclusion, retention, size limits, pause, review, export, import preview, per-source rollback and scoped reset. Distinguish turning off guidance, clearing derived caches and erasing persistent evidence.
- Exchange anonymous aggregate bins only. Validate schema, bounds, fingerprints, movement rules, provenance and duplicate batch IDs. Cap source influence and suppress unsupported groups. Quarantine incompatible data. Imported proposals require fresh local review.
- Stage changes privately, display their impact and recheck the base revision before activation. Failed imports leave the active policy intact. Storage or sharing failures cannot stall navigation. Start with manual local files. Defer network synchronization.

## Work sequence

### N11.1 — Audit the interface and freeze compatibility examples

**Relevant files** — [include](../../../scripting/include/navmesh.inc), [BSP bindings](../../../src/amxx/amxx_bsp_natives.cpp), [NAV bindings](../../../src/amxx/amxx_nav_natives.cpp), [README Pawn usage](../../../README.md#pawn-usage).

- Build a comparison table for declarations, registrations, handlers, documentation and examples. Include return tags, optional references, counts, float conversions, strings and enum values. Track both forward registrations and dispatch sites.
- Preserve source fixtures compiled with the baseline include and representative previously compiled plugins where available. Exercise default and explicit arguments, missing maps, partial loads and unload.
- Classify mismatches as documentation, implementation, compatibility exception or additive feature. Record a decision for each before extending the API.

**Exit check** — Every existing binding and forward has an expected observable result and a named compatibility test. No unexplained drift remains.

### N11.2 — Standardize query results and bounded data transfer

**Relevant files** — [PVS export](../../../src/amxx/amxx_bsp_natives.cpp#L182), [NAV access](../../../scripting/include/navmesh.inc#L695).

- Specify status-aware alternatives for ambiguous zero, false, empty and fallback results. Preserve legacy behavior through documented adapters. Return per-request diagnostics so another call cannot overwrite an asynchronous error.
- Test negative, zero, exact and short capacities, invalid indices, nonfinite vectors, missing optional outputs and truncated strings. Check dimension arithmetic and untouched guard cells.
- Design count and page access for large lists and heatmaps. Reject continuation after revision change. Bound calls per frame and provide a cheap summary first.

**Exit check** — A valid dark sample, unavailable lightmap and invalid face are distinguishable. A changed map cannot silently mix two pages of results.

### N11.3 — Define the extended query families

**Relevant files** — [BSP contract](n02-bsp-contents-collision.md#proposed-query-contract), [route contract](n04-pathfinding-smoothing.md), [tactical contract](n10-tactical-queries-shared-routes.md).

| Family | Minimum proposed outputs |
| --- | --- |
| Map and validation | Active revisions, load report, compatibility status, issue counts and paged findings. |
| Collision and position | Hit fraction, start-solid status, normal, floor support, ceiling, hull fit, model and face confidence. |
| NAV geometry | Floor-aware match, incoming and outgoing portals, usable width, approach and encounter data. |
| Routes and traversal | Requested and reached endpoints, partial reason, cost components, action, takeoff, landing and profile constraints. |
| Runtime obstacles | Affected passage, state, required interaction, waiting estimate and revision. |
| Visibility and surfaces | Potential sets, direct evidence, unknown reasons, material source and light sampling mode. |
| Tactical queries | Reachable bands, ranked positions, field samples, eligibility and rejection reasons. |

- Prioritize one vertical example from map load through movement validation and cleanup. Keep expensive generation, bulk validation and replay away from synchronous frame callbacks.
- Define a graceful fallback for every optional family. A plugin that lacks tactical support must still be able to request an ordinary path.

**Exit check** — A plugin can explain a rejected vent crossing using public data alone and can recover when an optional feature is unavailable.

### N11.4 — Verify handle ownership and forward delivery

**Relevant files** — [AMXX lifecycle](../../../src/amxx/amxx_api.cpp), [demo](../../../scripting/navmesh_test.sma#L87), [N6 ownership](n06-async-lifecycle.md).

- Document the legacy broadcast and global clear semantics explicitly. Design owner-scoped requests, cleanup and result delivery for new consumers. Isolate new handles from legacy global cleanup and test migration with both interfaces active.
- Track requests by complete ticket and consumer lifetime. Associate demo requests with a connection generation so a reused player slot cannot inherit a result. Ignore unrelated callbacks and release only owned paths.
- Verify callback thread, ordering, float transport and accepted terminal outcomes. Handle cancellation, callback-triggered destruction, plugin unload, map change and repeated polling in the same frame.

**Exit check** — Two plugins submit interleaved requests beyond ID 255. Neither consumes or releases the other's scoped result. Retired consumers receive no late callbacks.

### N11.5 — Design operator diagnostics and overlays

**Relevant files** — [demo commands](../../../scripting/navmesh_test.sma#L19), [N7 runtime decisions](n07-runtime-obstacles.md).

- Keep basic examples available. Put expensive or sensitive views behind explicit server permissions, rate limits and viewer-specific output. Restrict range, primitive counts, update frequency and lifetime. Clear views on disconnect and reload.
- Display areas, floors, islands, portals, path endpoints, partial paths, jump arcs, ladders, drops, obstacle bounds and reservations. Include hulls, normals, materials, brightness, leaves and ray results.
- Add fields, bottlenecks, danger, occupancy, spawn rejection and learning coverage layers. Label arrows and states with text or symbols alongside color. Avoid live hidden opponent information in player-facing views.
- Provide a text inspection path with request ID, revisions, first failed check, measured value and relevant constraint. Record overlay overhead separately.

**Exit check** — An authorized operator can explain a failed path without relying on color. Ordinary clients cannot obtain restricted overlays or mutate navigation.

### N11.6 — Stage learning controls and review tools

**Relevant files** — [learning plan](../../learning/player-navigation-learning.md), [N8 review](n08-nav-generation-editing.md).

- Define an operator walkthrough from enabling local observation to reviewing a crossing, shadow comparison, applying a bounded policy and reverting it. Display sample support, uncertainty, rejected reasons and affected profiles.
- Separate cost approval from new-link review. Preview imports and resets by source, affected maps, conflicts and expected invalidations. Confirm destructive actions against the displayed revision.
- Test duplicate batches, mixed gravity, edited meshes, failed disk writes, expired retention and disabled sharing. Keep large file work off the server thread.

**Exit check** — An operator can remove one imported contribution while retaining local evidence. A cost update cannot activate a new link.

### N11.7 — Specify the standalone navigation laboratory

**Relevant files** — [build targets](../../../CMakeLists.txt#L49), [evaluation guide](../modern-techniques.md#server-performance-and-evaluation).

- Link the future replay tool to nav_core. Define a versioned scenario with input fingerprints, profile, seed, event timeline, budget, expected outputs and tolerances. Use local assets by reference and synthetic fixtures for distribution.
- Start with repeatable headless runs. Compare paths, action legality, expansions, cache decisions, field arrows and score breakdowns. Add inspection views for clearance, traffic, danger and rejected candidates.
- Mark simulated events and unsupported engine behavior explicitly. Re-run physics, plugin lifetime and actual frame cost cases on a live test server. Keep raw player recordings outside the replay format.

**Exit check** — A deterministic scenario reproduces a reported failure offline and identifies which live checks remain necessary.

### N11.8 — Deliver migration and consumer examples

**Relevant files** — [installation guide](../../../README.md#installation), [Pawn demo](../../../scripting/navmesh_test.sma), [NPC Phase 1](../../npc/phases/01-navigation.md).

- Prepare examples for legacy sync and async usage, profile-aware routing, a shared field, obstacle invalidation, diagnostics and local learning. Include cancellation and cleanup on every failure branch.
- Document API availability by version, buffer sizing, handle lifetime, supported build configurations and migration from ambiguous results. Keep proposed features out of released examples until available.
- Give N12 a compatibility manifest, expected callback traces, replay corpus, package inventory and live verification checklist.

**Exit check** — A clean installation can compile the baseline and new examples, reproduce one failed query and release all resources.

## Acceptance matrix

| Fixture | Required result |
| --- | --- |
| Existing source and precompiled plugin | Expected bindings, defaults and forward behavior preserved. |
| Missing optional native | Capability fallback works without a load failure. |
| Zero result and unavailable input | Different extended statuses. |
| Short row, vector or string output | Documented count and intact guard cells. |
| Area ID differs from index | Correct conversion and revision check. |
| Reload between pages | Explicit stale continuation. |
| Two plugins and reused player slot | Scoped ownership survives unrelated callbacks. |
| Manual and automatic dispatch | At most one terminal delivery per accepted live request. |
| Unauthorized overlay or reset | Denied without disclosure or state change. |
| Duplicate or incompatible import | No double count or automatic approval. |
| Storage failure and rollback | Current navigation and local evidence remain usable. |
| Offline versus live trace | Environment-dependent differences explicitly recorded. |

## Public interface maintenance

Maintain a versioned inventory for existing and proposed native families with argument units, owner, cost class, supported build, cancellation and deprecation status. Plan generated reference pages from that inventory and compare them with actual registrations. Verify batch and scalar answers share validation and per-plugin resource limits. Test legacy clear-all while another plugin holds a scoped result and the NPC controller is reading its own route. [Service ownership](../../architecture/system-ownership.md) · [Feature registry](../../architecture/configuration.md)

## Load and delivery compatibility

Test old bytecode, newly compiled consumers and an optional family absent at load time. Prove import resolution before relying on a capability query. Where unavailable, separate optional imports from the baseline consumer. Exercise ID exhaustion, truncated buffers, nested native calls, paused consumers and conflicting administrative writes.

Apply the [broadcast transaction](../../runtime/runtime-transactions.md#delivery-boundaries). Document which mutations queue, which fail synchronously and when reads expire. Verify diagnostics permissions and [owner retirement](../../architecture/host-capabilities.md#hook-audit) before exposing scoped delivery.

## N11 completion checklist

- [ ] An absent optional family leaves the baseline consumer loadable and nested calls preserve ownership.
- [ ] Native and forward compatibility matrix reviewed and exercised.
- [ ] Query families have bounded outputs, stable statuses and lifecycle examples.
- [ ] Concurrent plugin tests cover ownership, cleanup and reentrancy.
- [ ] Diagnostics remain permission-scoped and within measured limits.
- [ ] Learning modes, review, retention, import and rollback are independently testable.
- [ ] N12 receives reproducible scenarios and installation examples.

**Start with N11.1.** Record the current interface before adding natives. Use two independent consumers of the global path forward as the first lifecycle regression.

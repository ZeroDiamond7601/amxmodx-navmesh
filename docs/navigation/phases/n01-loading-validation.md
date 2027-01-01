# N1 — BSP and NAV loading, validation, map identity, and derived caches

Route Metamod activation and Pawn load requests through the same resolver and snapshot owner. Test an automatic load followed by demo initialization and a deliberate reload. Verify readiness notifications and generation changes separately. [Layered architecture](../../architecture/layered-architecture.md)

[Back to the NAV and BSP roadmap](../roadmap.md#goal-and-sequence) · [NPC Phase 1 handoff](../../npc/phases/01-navigation.md#current-execution-paths)

**Tested on Windows x86.** Live checks include replacement with 32 requests outstanding, strict denial before publication and cache-disabled path delivery. See the [automated matrix](../../testing/stage-0-automation.md) and [host report](../../testing/stage-0-results.md) for scope and outstanding platform checks. [N1.1 baseline results](../../testing/stage-0-baseline.md#n11-loader-baseline) cover the original selection and failure behavior. See [N1.2 file selection](../../testing/stage-0-baseline.md#n12-map-selection-and-identity) and [N1.3 BSP validation](../../testing/stage-0-baseline.md#n13-bsp-candidate-validation).

## Outcome

Suppose both `cstrike/maps` and `czero/maps` contain a map called `arena`. A CS server must pick the intended BSP, explain where it found the NAV, and never silently use geometry from one game with navigation from the other. If a replacement NAV is truncated, the working same-world pair should remain usable. If the engine changes worlds, no query may continue using the previous world's data.

**Scope boundary.** N1 establishes structurally valid inputs, coherent ownership, and explicit readiness. N2 verifies physical collision and contents. N3 checks the geometric quality of the graph. N6 expands concurrency, cancellation, and consumer isolation. N8 owns generation, editing, and save fidelity. N1 must still prevent existing jobs and handles from accessing replaced storage.

## Current behavior to reproduce

| Source | Current behavior and consequence |
| --- | --- |
| [BSP natives](../../../src/amxx/amxx_bsp_natives.cpp) and [NAV natives](../../../src/amxx/amxx_nav_natives.cpp) | Both use the [shared resolver](../../../src/core/io/map_source.cpp). A missing or ambiguous source fails before the native drains workers or clears handles. |
| [Module lifecycle](../../../src/amxx/amxx_api.cpp) and [module configuration](../../../src/moduleconfig.h) | The default build uses AMXX callbacks. The combined probe observes activation without loading a second copy. The [demo](../../../scripting/navmesh_test.sma) explicitly loads BSP, then NAV. Verify which paths run in each build. |
| [BSP loader](../../../src/bsp/bsp_file.cpp) | Disk and memory loads share a [candidate validator](../../../src/bsp/loading/validation.cpp). Failed BSP replacements preserve the active views and report a reason. Memory loads accept an optional logical name. |
| [NAV loader](../../../src/nav/nav_file.cpp) | Reads NAV v4/v5 and a stored BSP size. The candidate parser bounds allocations and resolves required references before indexing. See the [test guide](../../testing/stage-0-automation.md). |
| [NAV grid](../../../src/nav/nav_grid.cpp) and [area records](../../../src/nav/nav_types.h) | The ID map assigns entries by ID. Duplicate IDs can obscure earlier areas. Coordinates become grid dimensions and indices. Validate both before building the grid. |
| [Path manager](../../../src/nav/async_pathfinder.cpp) and [route storage](../../../src/nav/nav_path.h) | Worker jobs use the global BSP and NAV. Path segments hold area and ladder pointers. Both loaders validate and prepare ladders before retiring the active generation. |

## Proposed load contract

Keep `bsp_load_map(name)`, `nav_load(name = "")`, `nav_unload()`, loaded queries, and `nav_on_map_loaded(bsp_loaded, nav_loaded, area_count)` compatible with [navmesh.inc](../../../scripting/include/navmesh.inc). Use `nav_load_pair(name)` when both components must commit together. Two existing Pawn calls remain two separate transactions.

| Published state | Permitted operations | Restrictions |
| --- | --- | --- |
| Empty | Inspect status and attempt a load | No map queries |
| BSP only | Query available BSP features | No NAV routes or linked ladders |
| NAV only | Legacy graph queries | No BSP-derived clearance, smoothing, or ladder binding |
| Unverified pair | Independent component queries with an explicit diagnostic | No geometry-dependent routing or strict NPC use |
| Compatible pair | Legacy combined static queries and provisional ladder analysis | Require verification before strict NPC use or cross-file cache approval. |
| Verified pair | Strict combined queries and validated derived data | Live use also requires matching world and current physical checks. |

Loading and failure describe an **attempt**, separate from the published state. Record both the last attempt and the active snapshot. A failed request must never imply that its requested map is active.

### Pairing policy

- **Verified** requires a compatible pair and trusted evidence binding both exact fingerprints, such as a reviewed manifest or verified generator record. Revalidate when either input changes.
- **Compatible** requires matching map names, an approved source relationship, and a matching nonzero NAV-recorded BSP byte count. For engine-bound queries, also check the current game and world. Equal sizes alone cannot establish identical geometry.
- **Unverified** covers missing provenance, anonymous memory buffers, and unknown or zero size metadata. In compatibility mode allow isolated component queries with a warning. Strict paired requests fail unless the missing evidence is supplied and validated.
- **Conflicting** covers different names, incompatible sources, or a known size mismatch. Reject the paired request. Never feed conflicting data into combined queries, even in compatibility mode.
- **Standalone replacement** of one component for another map publishes only the requested valid component and drops its incompatible counterpart. A same-map attempt to attach a conflicting counterpart fails and preserves the active snapshot. Explicitly document this distinction for existing plugins.

These are proposed defaults. Verify cross-game NAV reuse and legacy zero-size files against representative installations before finalizing the policy.

## Derived data cache contract

N1 defines how future [navigation preprocessing](../modern-techniques.md#geometry-and-runtime-data) can be reused safely. Prove the contract with a small synthetic section. The algorithms that produce real sections belong to their respective phases. Preserve the original BSP and NAV files and keep optional author-created tags separate from disposable caches.

### Identity and dependencies

Use three distinct identifiers. The logical source identifies the game, map, and approved source relationship. A content fingerprint identifies the exact bytes parsed for each input, including equal-size revisions. A runtime generation identifies a single publication and rejects stale work even if identical bytes are reloaded. Never use a cache hit to elevate an unverified BSP/NAV pair to compatible. The NAV header's BSP size alone cannot establish which exact BSP an unfamiliar NAV was authored against.

Each section declares only the inputs it needs. Include its own schema and producer version, plus a deterministic representation of any relevant settings. A missing dependency invalidates that section and its dependents.

| Candidate section | Future producer | Required inputs beyond section version |
| --- | --- | --- |
| Dense area IDs, CSR adjacency, predecessors | N3 | Validated NAV fingerprint, graph construction rules, and any topology-altering tags |
| Static clearance tiles | N2, N8 | BSP fingerprint, sample resolution, floor layers, and hull assumptions. Include NAV identity when tiles follow area boundaries. |
| Verified portals, ladders, and jump links | N3, N5, N8 | Both files, verified pairing, movement profile, gravity and trajectory settings as applicable |
| Region hierarchy and ALT tables | N3, N4 | Exact derived graph identity, direction rules, landmark selection, and optimistic cost model |
| Static visibility analysis | N9 | BSP fingerprint and visibility rules, plus NAV identity for area-based results |
| Authored custom metadata | Map author | Separate versioned companion file tied to the mesh revision and area IDs. Preserve the source if validation fails. |

Keep live door states, destructible objects, reservations, occupancy, pending requests, handles, per-player pursuit fields, and learned session penalties out of the static cache. Keep any future offline tuning dataset explicitly versioned and separately managed.

## Work sequence

### N1.1 — Record the baseline and build deterministic fixtures

**Relevant files:** [CMakeLists.txt](../../../CMakeLists.txt), [Makefile](../../../Makefile), [CI workflow](../../../.github/workflows/build.yml), [Pawn demo](../../../scripting/navmesh_test.sma).

1. Plan a CTest target linked to `nav_core` with `BUILD_AMXX_MODULE=OFF`. Keep parser and resolver tests independent of a running server. Retain Windows x86 and Linux i386 module builds and the existing Pawn compilation job.
2. Define small synthetic BSP v30 and NAV v4/v5 fixtures with documented record offsets and expected decoded values. Include a valid world, a brush model, two connected areas with non-contiguous IDs, a v5 place directory, and optional tactical records. Avoid relying exclusively on the current writer as the reference.
3. Create isolated directory layouts for CS, CZ, relative `maps/`, missing files, and same-named maps with different sizes. Include a same-size collision case to demonstrate the limits of size matching. Keep commercial map assets local.
4. Capture current outcomes for explicit names, explicit paths, empty NAV name, BSP-first, NAV-first, unload, failed reload, area counts, forward timing, and previously issued handles. Mark intentional corrections separately from compatibility regressions.
5. Compare zero, matching, and mismatched BSP sizes with ReGameDLL's separate sanity-check and normal load paths. Record the distinction between warnings and rejection. Include a valid base NAV with missing or stale optional metadata. See [reference compatibility cases](../reference-improvements.md#file-compatibility).

**Exit check:** Each fixture has a known identity and expected result. The baseline reproduces mixed-source selection and destructive same-world failure without modifying a game installation.

### N1.2 — Unify file selection and source identity

**Relevant files:** [BSP path helper](../../../src/amxx/amxx_bsp_natives.cpp), [NAV path helper](../../../src/amxx/amxx_nav_natives.cpp), [server activation](../../../src/amxx/amxx_api.cpp).

1. Use one resolver for the two natives, paired load, and any enabled automatic loader. Separate logical map names, explicit filenames, and memory buffers. Pass the active game root into the resolver. Verify how each supported build obtains that root without depending on Metamod-only globals.
2. For a bare name, search the active game's maps directory first. Prefer the selected BSP's sibling NAV. Evaluate other configured roots in a documented order, and require explicit approval in configuration for cross-game pairing. If the game root is unavailable and matching names are ambiguous, report ambiguity.
3. Preserve explicit file selection. Check the final extension, handle platform path separators and case rules, reject truncation, and report a missing explicit file directly. Never retry it as an unrelated bare name. Resolve empty `nav_load()` from the active named BSP or return a missing-context error.
4. Store logical name, selected path, game root, source type, actual byte count, format version, and world identity. Let memory callers supply provenance explicitly. Resolve and parse the same opened data so a second lookup cannot quietly select another file.
5. Record attempted locations and the reason for each rejection in verbose diagnostics. Prefer a concise summary for normal logs.

6. Record a content fingerprint from the exact validated input bytes for each source. Select a stable, documented fingerprint method and include its identifier in the cache format. Test equal-size revisions and renamed files. Treat timestamps and file lengths as hints only.

**Exit check:** CS and CZ each select their own pair regardless of working directory. Bare names, long names, mixed case, missing siblings, explicit paths, and ambiguous sources have deterministic results on both platforms. Replacing bytes without changing size or timestamp invalidates dependent sections.

### N1.3 — Validate BSP structure before exposing views

**Relevant files:** [BSPFile](../../../src/bsp/bsp_file.cpp), [BSP record types](../../../src/bsp/bsp_types.h), [entity parser](../../../src/bsp/bsp_entity.cpp).

- Check file size, successful reads, header version, and every lump range before exposing pointers. Require whole records for fixed-size lumps. Check count arithmetic and alignment on the supported targets. Keep variable-length texture, entity, visibility, and lighting data under separate rules.
- Validate world model presence, point-hull roots and node-to-leaf references, collision hull roots and clipnode contents, plane references, and finite coordinates. Respect the different negative-child encodings. Detect cycles and bound traversal without rejecting valid shared subtrees.
- Validate face ranges, surfedges including orientation, edges, vertices, texinfo, marksurfaces, and leaf ranges. Check texture directory entries and data offsets, accounting for legitimate external textures. Validate light and visibility offsets and their supported absent-data markers.
- Distinguish an absent optional feature from malformed data. Reject unsafe structural references. If optional data can be isolated safely, mark the feature unavailable and report why. Validate entity block termination and brush model references before deriving ladders.
- Ensure disk and memory loads produce equivalent geometry and diagnostics. Keep the byte buffer alive for every parsed view. Failure must destroy only the candidate.

**Exit check:** Valid minimal and representative maps load. Truncation, partial records, cyclic nodes, invalid references, and malformed optional sections produce the expected failure or explicit feature status. No query can reach a rejected view.

### N1.4 — Validate NAV records and references before indexing

**Relevant files:** [NAV loader](../../../src/nav/nav_file.cpp), [NAV types](../../../src/nav/nav_types.h), [grid](../../../src/nav/nav_grid.cpp), [area geometry](../../../src/nav/nav_area.cpp).

1. Validate magic, versions 4 and 5, stored BSP size, version-specific fields, string lengths, and area count. Check every read against remaining bytes. Bound allocation by remaining records and a documented memory budget before reserving adjacency, hiding spots, approaches, encounters, and spot lists.
2. Reject duplicate or reserved area IDs, invalid direction values, non-finite corners, impossible horizontal bounds, and unsafe grid dimensions before indexing. Preserve legitimate slopes, distinct vertical floors, and valid one-way links.
3. Build a temporary ID directory, then resolve references. Require adjacency targets to exist. Define allowed zero or absent references for each optional field using valid samples. Validate place IDs, hiding spot references, approaches, and encounter endpoints. Report the source area and field for any rejected record.
4. Make post-load validation return a meaningful status and honor it before publishing readiness. Verify the grid can find every ID and preserves the file ID versus array-index distinction. Document handling of unsupported trailing data.
5. Test identical acceptance rules for file and memory input. Record the decoded v4/v5 values before any conversion by the v5 writer.

**Exit check:** Both supported versions load with correct links and places. Truncated lists, oversized counts, duplicate IDs, bad references, and invalid coordinates fail predictably without retaining partial state.

### N1.5 — Publish coherent snapshots and invalidate stale work

**Relevant files:** [BSP storage](../../../src/bsp/bsp_file.h), [NAV ownership](../../../src/nav/nav_file.h), [module globals](../../../src/amxx/amxx_api.h), [async manager](../../../src/nav/async_pathfinder.cpp).

1. Stage a candidate outside the active objects. Give it explicit ownership of raw bytes, area allocations, grid references, and derived ladders. Avoid shallow copies of pointer-owning data. Measure peak memory with old and new data resident on 32-bit builds. Reject an over-budget attempt cleanly.
2. Validate both sources and apply the pairing policy before building cross-file data. For standalone requests, attach only a compatible or verified counterpart. Never mutate the active NAV's ladders while validating a candidate BSP.
3. On a rejected same-world attempt, discard the candidate and preserve the active generation, paths, and pending work. On a real world change, immediately retire the old world and reject its queued results, even if the new map is missing.
4. For a successful replacement, pause admission, advance the generation, drain readers, invalidate dependent handles and queued deliveries, and publish the prepared data as one main-thread operation. Resume admissions before notifying plugins. Do not hold map or path locks during forwards.
5. Stamp jobs at enqueue and recheck generation during delivery, including after a callback triggers another load. Cover BSP-only reloads, ladder rebuilds, NAV unload, deactivation, and shutdown. Use the existing single worker for N1. Leave pool sizing and request prioritization to N6.

**Exit check:** A failed same-world reload retains a usable old route. A committed replacement invalidates it. No delayed result refers to a retired world, area, or ladder. A callback can request a reload without deadlocking.

### N1.6 — Report outcomes and verify Pawn compatibility

**Relevant files:** [Pawn include](../../../scripting/include/navmesh.inc), [forward dispatch](../../../src/amxx/amxx_api.cpp), [demo](../../../scripting/navmesh_test.sma), [README](../../../README.md).

- Keep existing return types and arguments. Distinguish successful individual loads from readiness for combined queries. Preserve the existing load forward's signature and fire it once per successful load transaction after publication. Failed attempts must not emit a success event.
- Define queryable diagnostics for the last attempt, active generation, component readiness, pair status, selected files, versions, expected and actual BSP sizes, and warnings. Include a file offset, lump, or area ID where available. Avoid log spam during repeated queries.
- Exercise a future admin diagnostic command against a healthy pair, an isolated NAV, an unavailable optional BSP feature, and a rejected reload. The operator should be able to tell what is still active and which input needs replacement.
- Compile the unchanged demo, verify actual forward registration and dispatch on both targets, and record whether any existing behavior changes. Document fallback rules, explicit paths, strict mode, manual versus automatic loading, and the two-call transaction boundary.

**Exit check:** A Pawn caller can identify loaded components, diagnose a mismatch, and avoid using an unverified pair. Existing valid calls continue to work with the demo enabled or disabled.

### N1.7 — Validate cache reuse and cold-load fallback

**Relevant files:** [BSP storage](../../../src/bsp/bsp_file.h), [NAV ownership](../../../src/nav/nav_file.h), [grid](../../../src/nav/nav_grid.cpp), and [module lifecycle](../../../src/amxx/amxx_api.cpp). This milestone exercises the entire load sequence. Cache reads belong after input validation and before the N1.5 publication step.

1. Define an optional cache location and a versioned header with a format identifier, byte order, fixed-width fields, dependency records, section directory, lengths, and integrity checks. Store stable IDs or validated offsets. Never serialize native pointers, compiler-specific object layouts, or engine indices.
2. Validate the primary files and pairing first. Bound file size, section count, offsets, lengths, decoded memory, and record counts before allocation. Reject invalid directories as a whole. Isolate independently damaged sections when the directory remains trustworthy. Validate decoded references before use.
3. Compare each section's dependencies against the staged candidate. Rebuild missing or stale required data from validated sources. Skip optional accelerators when no valid section fits the memory budget. Preserve a baseline query path with caching disabled.
4. Limit peak resident memory across the active snapshot, staged replacement, temporary buffers, and retained tables. On further edits or a world change, discard late preprocessing results whose generation or dependencies no longer match.
5. Write to a temporary sibling, check write and close results, and atomically replace only a completed cache for the intended identity. Handle read-only directories, interrupted writes, and concurrent instances. An optional cache write failure must not roll back a successful map load or overwrite authored metadata.
6. Report a per-section hit, miss, rejection reason, rebuild or fallback, retained bytes, and elapsed time through the N1.6 diagnostics. Compare disabled, cold, warm, partially stale, and corrupt runs using the same queries. Record setup time and peak memory before deciding which sections deserve persistence.

**Exit check:** Validated map data and query results agree with caching disabled, enabled, or unavailable. Corrupt sections cannot bypass input checks, change pairing status, or make an otherwise usable map fail. Replacing a cache cannot emit a second map-loaded event.

## Acceptance matrix

| Case | Expected result |
| --- | --- |
| Same map name in CS and CZ | Active game wins. No silent cross-game pairing. |
| Equal file sizes, conflicting provenance | Size alone cannot override the source conflict. |
| Valid BSP and missing NAV | BSP-only request succeeds. Required-pair request fails. |
| Valid NAV without BSP | Graph-only access. No BSP-dependent queries. |
| NAV stored size zero or unavailable | Diagnostic in compatibility mode. Strict pairing refused. |
| Known size mismatch during same-world paired reload | Report both sizes. Keep prior generation and handles. |
| Invalid BSP record or NAV reference | Reject candidate with component and location. No partial publication. |
| Successful BSP-only replacement with active paths | Invalidate dependent paths, then rebuild compatible derived data before notifying callers. |
| World changes and new files fail | Retire previous world. No stale paths, callbacks, or fallback to old geometry. |
| Reload during completion dispatch | Remaining obsolete results are suppressed. No duplicate forward or deadlock. |
| Same filename, size, and timestamp with changed BSP bytes | Reject BSP-dependent sections. Reassess pairing separately. |
| NAV edit with unchanged BSP | Rebuild graph and graph-dependent data. Retain only independent BSP sections. |
| Gravity, hull, or minimum cost policy changes | Invalidate affected traversal or heuristic data and downstream dependencies. |
| Identical inputs reloaded in a new world generation | Static data may be reused after validation. All previous runtime tickets and bindings expire. |
| Truncated cache, unknown version, excessive allocation, or interrupted write | Use the baseline or rebuild from primary inputs within budget. Preserve the last valid cache where possible. |
| Missing or read-only cache directory | Valid primary files remain usable. Report storage limitations without repeated log spam. |
| Warm cache with missing or rejected primary input | Never supply the missing map from cached data. Apply the same-world rollback or world-change policy. |

## Pair verification and memory limits

Require a reviewed pairing manifest or a verified generation record for strict NPC operation. For an otherwise compatible legacy pair, offer an explicit validation and approval workflow. Record the exact input fingerprints, profile and audit revision. A changed input invalidates that approval. Keep legacy static queries available at their documented confidence level.

Before reload, account for the active world, pinned retired worlds, candidate, parse scratch and cache decode peak together. Reject or defer an over-budget candidate before retiring the active snapshot. Test interrupted migrations, obsolete formats, repeated failed loads and equal-size replacements under a constrained 32-bit budget. [Configuration](../../architecture/configuration.md) · [Ownership](../../architecture/system-ownership.md)

## Approval before generation

Use the [authored-map workflow](../certification.md) for the Stage 1 room. A reviewed manifest cannot override a missing or zero recorded size. Retain isolated inspection and require a separately audited corrected or regenerated candidate. Treat structural acceptance, trusted pairing and live placement as separate outcomes.

Interrupt a publication before and after switching the active reference. Restart with an incompatible world and with insufficient [peak memory](../../runtime/resource-admission.md). Recover a complete compatible revision or report unavailable. Include retained worker snapshots in the peak.

## N1 completion checklist

- [ ] An authored pair passes without N8 and changed bytes, incomplete writes and unverified metadata fail safely.
- [ ] Synthetic fixtures and local map comparisons cover file and memory loaders, both games, both NAV versions, and supported platforms.
- [ ] Resolution and validation policies have documented limits, warning behavior, and deterministic diagnostics.
- [ ] Standalone and combined readiness are independently observable. No mismatched pair reaches geometry-dependent routing.
- [ ] Rollback, reload, unload, and callback tests cover active jobs and handles. Repeated cycles return owned allocations to baseline.
- [ ] Existing Pawn signatures and valid usage pass compatibility checks. Intentional corrections are documented.
- [ ] N2 receives a reliable BSP snapshot and fixture set. N3 receives validated area records. N6 inherits generation and ownership rules.
- [ ] Cache-disabled, cold, warm, and damaged-cache fixtures agree on readiness, stable IDs, geometry, and query outputs. Logs identify which dependencies caused rebuilds.
- [ ] Document cache format, invalidation rules, memory ceilings, fallback behavior, and measured load costs. Never require cache persistence for a valid map to work.

Start with the conflicting CS/CZ directory fixture and the failed same-world reload fixture. They establish the two user-visible guarantees before parser or lifecycle refactoring begins.

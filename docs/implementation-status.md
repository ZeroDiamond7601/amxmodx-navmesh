# Implementation status

[Documentation](README.md) · [Delivery sequence](implementation-sequence.md) · [Test strategy](testing/testing-replay.md)

This tracker covers the reviewed changes to NavMesh Core. The existing BSP, NAV and Pawn code is the baseline. A row tracks the complete acceptance work for a milestone, even when parts already exist.

| Scope | Phases | Milestones | Planned | In progress | Implemented | Tested | Verified | Blocked |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| [NAV and BSP](#navigation-and-bsp) | 12 | 94 | 87 | 0 | 0 | 7 | 0 | 0 |
| [NPC](#npc) | 11 | 92 | 76 | 15 | 0 | 1 | 0 | 0 |
| Total | 23 | 186 | 163 | 15 | 0 | 8 | 0 | 0 |

## Updating a milestone

Use the milestone ID to open its plan. Update the row and totals together. Link the change, test report or reproducible evidence in the last column. Record the tested host, scope and limitations for conditional outcomes. Reopen a row if a dependency invalidates its evidence.

| Status | Required evidence |
| --- | --- |
| Planned | Scope and acceptance criteria are documented. |
| In progress | Work has begun. Identify the active change or experiment. |
| Implemented | The planned code or experiment exists. Validation remains pending. |
| Tested | Applicable automated checks pass. Link the results. |
| Verified | The milestone exit check and required integration or live-host trials pass for the named scope. |
| Blocked | Identify the unmet dependency, affected scope and next action. |

Begin with [NPC 0](npc/phases/00-feasibility.md) and [N1](navigation/phases/n01-loading-validation.md) together. The order below groups related work for lookup.

## Navigation and BSP

### N1 — BSP and NAV loading, validation, map identity, and derived caches

| ID | Milestone | Status | Evidence or blocker |
| --- | --- | --- | --- |
| [N1.1](navigation/phases/n01-loading-validation.md#n11--record-the-baseline-and-build-deterministic-fixtures) | Record the baseline and build deterministic fixtures | Tested | [Win32 fixtures and native outcomes](testing/stage-0-baseline.md#n11-loader-baseline) |
| [N1.2](navigation/phases/n01-loading-validation.md#n12--unify-file-selection-and-source-identity) | Unify file selection and source identity | Tested | [Win32 loader and HLDS evidence](testing/stage-0-results.md#n1-loaders) · Linux pending |
| [N1.3](navigation/phases/n01-loading-validation.md#n13--validate-bsp-structure-before-exposing-views) | Validate BSP structure before exposing views | Tested | [Win32 malformed fixtures and nine local maps](testing/stage-0-baseline.md#n13-bsp-candidate-validation) |
| [N1.4](navigation/phases/n01-loading-validation.md#n14--validate-nav-records-and-references-before-indexing) | Validate NAV records and references before indexing | Tested | [Win32 loader and HLDS evidence](testing/stage-0-results.md#n1-loaders) · Linux pending |
| [N1.5](navigation/phases/n01-loading-validation.md#n15--publish-coherent-snapshots-and-invalidate-stale-work) | Publish coherent snapshots and invalidate stale work | Tested | [Win32 loader and HLDS evidence](testing/stage-0-results.md#n1-loaders) · Live burst retirement passed. Linux pending |
| [N1.6](navigation/phases/n01-loading-validation.md#n16--report-outcomes-and-verify-pawn-compatibility) | Report outcomes and verify Pawn compatibility | Tested | [Win32 loader and HLDS evidence](testing/stage-0-results.md#n1-loaders) · Linux pending |
| [N1.7](navigation/phases/n01-loading-validation.md#n17--validate-cache-reuse-and-cold-load-fallback) | Validate cache reuse and cold-load fallback | Tested | [Win32 loader and HLDS evidence](testing/stage-0-results.md#n1-loaders) · Cache on/off passed. Linux pending |

### N2 — BSP contents and collision

| ID | Milestone | Status | Evidence or blocker |
| --- | --- | --- | --- |
| [N2.1](navigation/phases/n02-bsp-contents-collision.md#n21--establish-fixtures-and-engine-comparisons) | Establish fixtures and engine comparisons | Planned | — |
| [N2.2](navigation/phases/n02-bsp-contents-collision.md#n22--correct-point-contents-and-bound-traversal) | Correct point contents and bound traversal | Planned | — |
| [N2.3](navigation/phases/n02-bsp-contents-collision.md#n23--reconstruct-reliable-point-and-hull-sweeps) | Reconstruct reliable point and hull sweeps | Planned | — |
| [N2.4](navigation/phases/n02-bsp-contents-collision.md#n24--separate-world-brush-and-surface-results) | Separate world, brush, and surface results | Planned | — |
| [N2.5](navigation/phases/n02-bsp-contents-collision.md#n25--define-strict-ground-clearance-and-direct-travel-queries) | Define strict ground, clearance, and direct travel queries | Planned | — |
| [N2.6](navigation/phases/n02-bsp-contents-collision.md#n26--evaluate-clearance-fields-and-trajectory-sweeps) | Evaluate clearance fields and trajectory sweeps | Planned | — |
| [N2.7](navigation/phases/n02-bsp-contents-collision.md#n27--migrate-callers-and-verify-compatibility) | Migrate callers and verify compatibility | Planned | — |

### N3 — NAV geometry, spatial grid, and directed connectivity

| ID | Milestone | Status | Evidence or blocker |
| --- | --- | --- | --- |
| [N3.1](navigation/phases/n03-nav-geometry-connectivity.md#n31--build-geometry-and-movement-baselines) | Build geometry and movement baselines | Planned | — |
| [N3.2](navigation/phases/n03-nav-geometry-connectivity.md#n32--make-four-corner-geometry-authoritative) | Make four-corner geometry authoritative | Planned | — |
| [N3.3](navigation/phases/n03-nav-geometry-connectivity.md#n33--correct-grid-coverage-and-candidate-retrieval) | Correct grid coverage and candidate retrieval | Planned | — |
| [N3.4](navigation/phases/n03-nav-geometry-connectivity.md#n34--validate-directed-portals-and-crossing-geometry) | Validate directed portals and crossing geometry | Planned | — |
| [N3.5](navigation/phases/n03-nav-geometry-connectivity.md#n35--build-a-revisioned-directed-graph) | Build a revisioned directed graph | Planned | — |
| [N3.6](navigation/phases/n03-nav-geometry-connectivity.md#n36--make-edits-and-generation-safe-for-all-references) | Make edits and generation safe for all references | Planned | — |
| [N3.7](navigation/phases/n03-nav-geometry-connectivity.md#n37--match-player-movement-without-modifying-the-mesh) | Match player movement without modifying the mesh | Planned | — |
| [N3.8](navigation/phases/n03-nav-geometry-connectivity.md#n38--verify-pawn-compatibility-and-hand-off-to-n4) | Verify Pawn compatibility and hand off to N4 | Planned | — |

### N4 — Pathfinding, route costs, and smoothing

| ID | Milestone | Status | Evidence or blocker |
| --- | --- | --- | --- |
| [N4.1](navigation/phases/n04-pathfinding-smoothing.md#n41--establish-reference-searches-and-replay-fixtures) | Establish reference searches and replay fixtures | Planned | — |
| [N4.2](navigation/phases/n04-pathfinding-smoothing.md#n42--resolve-endpoints-and-classify-partial-progress) | Resolve endpoints and classify partial progress | Planned | — |
| [N4.3](navigation/phases/n04-pathfinding-smoothing.md#n43--isolate-search-state-and-correct-a) | Isolate search state and correct A* | Planned | — |
| [N4.4](navigation/phases/n04-pathfinding-smoothing.md#n44--define-costs-and-exercise-learning-modes) | Define costs and exercise learning modes | Planned | — |
| [N4.5](navigation/phases/n04-pathfinding-smoothing.md#n45--reconstruct-a-validated-corridor) | Reconstruct a validated corridor | Planned | — |
| [N4.6](navigation/phases/n04-pathfinding-smoothing.md#n46--smooth-corridors-without-changing-route-meaning) | Smooth corridors without changing route meaning | Planned | — |
| [N4.7](navigation/phases/n04-pathfinding-smoothing.md#n47--finalize-distance-queries-and-local-corridor-repair) | Finalize distance queries and local corridor repair | Planned | — |
| [N4.8](navigation/phases/n04-pathfinding-smoothing.md#n48--benchmark-alt-and-verify-delivery) | Benchmark ALT and verify delivery | Planned | — |

### N5 — Movement profiles and traversal

| ID | Milestone | Status | Evidence or blocker |
| --- | --- | --- | --- |
| [N5.1](navigation/phases/n05-movement-traversal.md#n51--establish-a-movement-reference-suite) | Establish a movement reference suite | Planned | — |
| [N5.2](navigation/phases/n05-movement-traversal.md#n52--centralize-capability-and-action-evaluation) | Centralize capability and action evaluation | Planned | — |
| [N5.3](navigation/phases/n05-movement-traversal.md#n53--verify-walking-stepping-and-posture-transitions) | Verify walking, stepping, and posture transitions | Planned | — |
| [N5.4](navigation/phases/n05-movement-traversal.md#n54--validate-jumps-crouch-jumps-and-controlled-drops) | Validate jumps, crouch jumps, and controlled drops | Planned | — |
| [N5.5](navigation/phases/n05-movement-traversal.md#n55--resolve-ladder-faces-mounts-and-dismounts) | Resolve ladder faces, mounts, and dismounts | Planned | — |
| [N5.6](navigation/phases/n05-movement-traversal.md#n56--connect-actions-to-search-costs-and-execution) | Connect actions to search, costs, and execution | Planned | — |
| [N5.7](navigation/phases/n05-movement-traversal.md#n57--replay-player-demonstrations-and-test-approval-boundaries) | Replay player demonstrations and test approval boundaries | Planned | — |
| [N5.8](navigation/phases/n05-movement-traversal.md#n58--verify-compatibility-and-publish-the-handoff) | Verify compatibility and publish the handoff | Planned | — |

### N6 — Async pathfinding, lifecycle, and player learning budgets

| ID | Milestone | Status | Evidence or blocker |
| --- | --- | --- | --- |
| [N6.1](navigation/phases/n06-async-lifecycle.md#n61--establish-lifecycle-traces-and-deterministic-race-fixtures) | Establish lifecycle traces and deterministic race fixtures | Planned | — |
| [N6.2](navigation/phases/n06-async-lifecycle.md#n62--introduce-bounded-admission-and-consumer-identities) | Introduce bounded admission and consumer identities | Planned | — |
| [N6.3](navigation/phases/n06-async-lifecycle.md#n63--isolate-workers-and-make-cancellation-cooperative) | Isolate workers and make cancellation cooperative | Planned | — |
| [N6.4](navigation/phases/n06-async-lifecycle.md#n64--schedule-work-within-server-budgets) | Schedule work within server budgets | Planned | — |
| [N6.5](navigation/phases/n06-async-lifecycle.md#n65--publish-handles-and-deliver-callbacks-safely) | Publish handles and deliver callbacks safely | Planned | — |
| [N6.6](navigation/phases/n06-async-lifecycle.md#n66--coordinate-replacement-unload-and-shutdown) | Coordinate replacement, unload, and shutdown | Planned | — |
| [N6.7](navigation/phases/n06-async-lifecycle.md#n67--prove-learning-isolation-under-load) | Prove learning isolation under load | Planned | — |
| [N6.8](navigation/phases/n06-async-lifecycle.md#n68--verify-shared-access-and-choose-release-settings) | Verify shared access and choose release settings | Planned | — |

### N7 — Dynamic obstacles and runtime navigation

| ID | Milestone | Status | Evidence or blocker |
| --- | --- | --- | --- |
| [N7.1](navigation/phases/n07-runtime-obstacles.md#n71--build-a-controlled-runtime-baseline) | Build a controlled runtime baseline | Planned | — |
| [N7.2](navigation/phases/n07-runtime-obstacles.md#n72--track-entities-ownership-and-lifecycle) | Track entities, ownership, and lifecycle | Planned | — |
| [N7.3](navigation/phases/n07-runtime-obstacles.md#n73--map-dynamic-geometry-to-affected-routes) | Map dynamic geometry to affected routes | Planned | — |
| [N7.4](navigation/phases/n07-runtime-obstacles.md#n74--resolve-doors-breakables-and-game-mode-rules) | Resolve doors, breakables, and game-mode rules | Planned | — |
| [N7.5](navigation/phases/n07-runtime-obstacles.md#n75--handle-timed-passages-triggers-and-reservations) | Handle timed passages, triggers, and reservations | Planned | — |
| [N7.6](navigation/phases/n07-runtime-obstacles.md#n76--publish-restrictions-and-invalidate-affected-searches) | Publish restrictions and invalidate affected searches | Planned | — |
| [N7.7](navigation/phases/n07-runtime-obstacles.md#n77--replay-player-learning-with-changing-obstacles) | Replay player learning with changing obstacles | Planned | — |
| [N7.8](navigation/phases/n07-runtime-obstacles.md#n78--define-operator-controls-and-verify-integration) | Define operator controls and verify integration | Planned | — |

### N8 — NAV generation, editing, and validation

| ID | Milestone | Status | Evidence or blocker |
| --- | --- | --- | --- |
| [N8.1](navigation/phases/n08-nav-generation-editing.md#n81--establish-the-baseline-and-report-format) | Establish the baseline and report format | Planned | — |
| [N8.2](navigation/phases/n08-nav-generation-editing.md#n82--unify-seeds-and-floor-sampling) | Unify seeds and floor sampling | Planned | — |
| [N8.3](navigation/phases/n08-nav-generation-editing.md#n83--fit-areas-and-rebuild-connectivity) | Fit areas and rebuild connectivity | Planned | — |
| [N8.4](navigation/phases/n08-nav-generation-editing.md#n84--resolve-special-traversal-and-tactical-data) | Resolve special traversal and tactical data | Planned | — |
| [N8.5](navigation/phases/n08-nav-generation-editing.md#n85--make-local-repairs-and-edits-reversible) | Make local repairs and edits reversible | Planned | — |
| [N8.6](navigation/phases/n08-nav-generation-editing.md#n86--gate-publication-on-mesh-quality) | Gate publication on mesh quality | Planned | — |
| [N8.7](navigation/phases/n08-nav-generation-editing.md#n87--review-discoveries-from-live-servers) | Review discoveries from live servers | Planned | — |
| [N8.8](navigation/phases/n08-nav-generation-editing.md#n88--verify-export-cancellation-and-batch-operation) | Verify export, cancellation and batch operation | Planned | — |

### N9 — Visibility, audibility, lighting, and surface data

| ID | Milestone | Status | Evidence or blocker |
| --- | --- | --- | --- |
| [N9.1](navigation/phases/n09-visibility-surface-data.md#n91--freeze-reference-behavior-and-fixtures) | Freeze reference behavior and fixtures | Planned | — |
| [N9.2](navigation/phases/n09-visibility-surface-data.md#n92--specify-one-bounded-pvs-decoder) | Specify one bounded PVS decoder | Planned | — |
| [N9.3](navigation/phases/n09-visibility-surface-data.md#n93--validate-derived-pas-and-sound-estimates) | Validate derived PAS and sound estimates | Planned | — |
| [N9.4](navigation/phases/n09-visibility-surface-data.md#n94--cache-rows-and-batch-candidate-filtering) | Cache rows and batch candidate filtering | Planned | — |
| [N9.5](navigation/phases/n09-visibility-surface-data.md#n95--resolve-faces-coordinates-and-materials) | Resolve faces, coordinates and materials | Planned | — |
| [N9.6](navigation/phases/n09-visibility-surface-data.md#n96--verify-lightmaps-and-ambient-data) | Verify lightmaps and ambient data | Planned | — |
| [N9.7](navigation/phases/n09-visibility-surface-data.md#n97--connect-live-sight-checks-and-tactical-analysis) | Connect live sight checks and tactical analysis | Planned | — |
| [N9.8](navigation/phases/n09-visibility-surface-data.md#n98--replay-learning-and-verify-integration) | Replay learning and verify integration | Planned | — |

### N10 — Tactical queries and shared routes

| ID | Milestone | Status | Evidence or blocker |
| --- | --- | --- | --- |
| [N10.1](navigation/phases/n10-tactical-queries-shared-routes.md#n101--establish-tactical-and-routing-baselines) | Establish tactical and routing baselines | Planned | — |
| [N10.2](navigation/phases/n10-tactical-queries-shared-routes.md#n102--build-reachable-area-and-tactical-position-queries) | Build reachable-area and tactical position queries | Planned | — |
| [N10.3](navigation/phases/n10-tactical-queries-shared-routes.md#n103--solve-shared-destination-fields) | Solve shared destination fields | Planned | — |
| [N10.4](navigation/phases/n10-tactical-queries-shared-routes.md#n104--manage-moving-goals-and-changing-costs) | Manage moving goals and changing costs | Planned | — |
| [N10.5](navigation/phases/n10-tactical-queries-shared-routes.md#n105--add-danger-density-and-traffic-guidance) | Add danger, density and traffic guidance | Planned | — |
| [N10.6](navigation/phases/n10-tactical-queries-shared-routes.md#n106--evaluate-interception-and-surrounding-positions) | Evaluate interception and surrounding positions | Planned | — |
| [N10.7](navigation/phases/n10-tactical-queries-shared-routes.md#n107--select-plausible-reinforcement-locations) | Select plausible reinforcement locations | Planned | — |
| [N10.8](navigation/phases/n10-tactical-queries-shared-routes.md#n108--replay-learning-and-choose-algorithms-by-workload) | Replay learning and choose algorithms by workload | Planned | — |

### N11 — Pawn API, operator controls and diagnostics

| ID | Milestone | Status | Evidence or blocker |
| --- | --- | --- | --- |
| [N11.1](navigation/phases/n11-pawn-api-diagnostics.md#n111--audit-the-interface-and-freeze-compatibility-examples) | Audit the interface and freeze compatibility examples | Planned | — |
| [N11.2](navigation/phases/n11-pawn-api-diagnostics.md#n112--standardize-query-results-and-bounded-data-transfer) | Standardize query results and bounded data transfer | Planned | — |
| [N11.3](navigation/phases/n11-pawn-api-diagnostics.md#n113--define-the-extended-query-families) | Define the extended query families | Planned | — |
| [N11.4](navigation/phases/n11-pawn-api-diagnostics.md#n114--verify-handle-ownership-and-forward-delivery) | Verify handle ownership and forward delivery | Planned | — |
| [N11.5](navigation/phases/n11-pawn-api-diagnostics.md#n115--design-operator-diagnostics-and-overlays) | Design operator diagnostics and overlays | Planned | — |
| [N11.6](navigation/phases/n11-pawn-api-diagnostics.md#n116--stage-learning-controls-and-review-tools) | Stage learning controls and review tools | Planned | — |
| [N11.7](navigation/phases/n11-pawn-api-diagnostics.md#n117--specify-the-standalone-navigation-laboratory) | Specify the standalone navigation laboratory | Planned | — |
| [N11.8](navigation/phases/n11-pawn-api-diagnostics.md#n118--deliver-migration-and-consumer-examples) | Deliver migration and consumer examples | Planned | — |

### N12 — Compatibility, performance and release verification

| ID | Milestone | Status | Evidence or blocker |
| --- | --- | --- | --- |
| [N12.1](navigation/phases/n12-release-verification.md#n121--define-the-build-and-evidence-matrix) | Define the build and evidence matrix | Planned | — |
| [N12.2](navigation/phases/n12-release-verification.md#n122--assemble-the-deterministic-regression-corpus) | Assemble the deterministic regression corpus | Planned | — |
| [N12.3](navigation/phases/n12-release-verification.md#n123--validate-engine-and-pawn-integration) | Validate engine and Pawn integration | Planned | — |
| [N12.4](navigation/phases/n12-release-verification.md#n124--stress-concurrency-lifecycle-and-recovery) | Stress concurrency, lifecycle and recovery | Planned | — |
| [N12.5](navigation/phases/n12-release-verification.md#n125--establish-server-budgets-and-horde-benchmarks) | Establish server budgets and horde benchmarks | Planned | — |
| [N12.6](navigation/phases/n12-release-verification.md#n126--decide-which-optional-algorithms-to-enable) | Decide which optional algorithms to enable | Planned | — |
| [N12.7](navigation/phases/n12-release-verification.md#n127--evaluate-learning-and-rollback) | Evaluate learning and rollback | Planned | — |
| [N12.8](navigation/phases/n12-release-verification.md#n128--verify-the-archive-and-hand-off-to-npc-development) | Verify the archive and hand off to NPC development | Planned | — |

## NPC

### Phase 0 — Combined module and slot-free NPC feasibility

| ID | Milestone | Status | Evidence or blocker |
| --- | --- | --- | --- |
| [0.1](npc/phases/00-feasibility.md#01-prove-combined-loading-and-frame-ownership) | Prove combined loading and frame ownership | In progress | [Trial report](testing/stage-0-results.md#host-and-owner-lifecycle) · Live startup and rotation. Linux and detach pending. |
| [0.2](npc/phases/00-feasibility.md#02-prove-slot-free-creation-and-removal) | Prove slot-free creation and removal | In progress | [Trial report](testing/stage-0-results.md#bodies-and-motion) · Live removal and simulated full roster. Human roster pending. |
| [0.3](npc/phases/00-feasibility.md#03-verify-model-loading-and-rendering) | Verify model loading and rendering | In progress | [Trial report](testing/stage-0-results.md#bodies-and-motion) · Precache and assignment passed. Visual trial pending. |
| [0.4](npc/phases/00-feasibility.md#04-choose-collision-and-interaction-settings) | Choose collision and interaction settings | In progress | [Trial report](testing/stage-0-results.md#bodies-and-motion) · Collision settings sampled. Player and brush matrix pending. |
| [0.5](npc/phases/00-feasibility.md#05-select-the-movement-integration-strategy) | Select the movement integration strategy | In progress | [Trial report](testing/stage-0-results.md#bodies-and-motion) · Velocity and sweeps sampled. Reference course pending. |
| [0.6](npc/phases/00-feasibility.md#06-establish-trace-and-hit-group-fidelity) | Establish trace and hit-group fidelity | In progress | [Trial report](testing/stage-0-results.md#combat-and-presentation) · Hit groups sampled. Precision withheld. |
| [0.7](npc/phases/00-feasibility.md#07-trace-damage-death-and-removal-ownership) | Trace damage, death and removal ownership | In progress | [Trial report](testing/stage-0-results.md#combat-and-presentation) · Controlled contact only. Native damage pending. |
| [0.8](npc/phases/00-feasibility.md#08-verify-animation-attachments-and-sound) | Verify animation, attachments and sound | In progress | [Trial report](testing/stage-0-results.md#combat-and-presentation) · Attack restart, sound and attachment sampled. Playback pending. |
| [0.9](npc/phases/00-feasibility.md#09-verify-transmission-and-late-visibility) | Verify transmission and late visibility | In progress | [Trial report](testing/stage-0-results.md#delivery-and-load) · Packing hook installed. Visibility and late join pending. |
| [0.10](npc/phases/00-feasibility.md#010-establish-an-initial-load-baseline-and-handoff) | Establish an initial load baseline and handoff | In progress | [Trial report](testing/stage-0-results.md#delivery-and-load) · Measured queue, worker and dispatch delays. Population runs pending. |
| [0.11](npc/phases/00-feasibility.md#011-audit-hook-results-with-neighboring-plugins) | Audit hook results with neighboring plugins | Tested | [Trial report](testing/stage-0-results.md#host-and-owner-lifecycle) · Win32 neighbor in both orders, 151 frames each. Duplicate rejected. |
| [0.12](npc/phases/00-feasibility.md#012-compare-command-timing-against-player-movement) | Compare command timing against player movement | In progress | [Trial report](testing/stage-0-results.md#bodies-and-motion) · Command grouping passed. Player comparison pending. |
| [0.13](npc/phases/00-feasibility.md#013-establish-native-round-authority) | Establish native round authority | In progress | [Trial report](testing/stage-0-results.md#round-and-placement-authority) · Forced restart and two empty-server waves passed. Competitive round cases pending. |
| [0.14](npc/phases/00-feasibility.md#014-probe-concentrated-replication-and-prediction) | Probe concentrated replication and prediction | In progress | [Trial report](testing/stage-0-results.md#delivery-and-load) · Cluster and dispersed trials. Prediction pending. |
| [0.15](npc/phases/00-feasibility.md#015-prove-owner-retirement-and-reentrant-delivery) | Prove owner retirement and reentrant delivery | In progress | [Trial report](testing/stage-0-results.md#host-and-owner-lifecycle) · Float, reentry and live listener pause/resume passed. Scoped unload pending. |
| [0.16](npc/phases/00-feasibility.md#016-establish-the-authored-map-approval-path) | Establish the authored-map approval path | In progress | [Trial report](testing/stage-0-results.md#round-and-placement-authority) · Strict fixture and live denial passed. N2/N3 and operator approval pending. |

### Phase 1 — Shared navigation and route correctness

| ID | Milestone | Status | Evidence or blocker |
| --- | --- | --- | --- |
| [1.1](npc/phases/01-navigation.md#11-establish-the-baseline-and-verify-combined-startup) | Establish the baseline and verify combined startup | Planned | — |
| [1.2](npc/phases/01-navigation.md#12-resolve-endpoints-and-classify-results) | Resolve endpoints and classify results | Planned | — |
| [1.3](npc/phases/01-navigation.md#13-isolate-a-state-and-validate-graph-transitions) | Isolate A* state and validate graph transitions | Planned | — |
| [1.4](npc/phases/01-navigation.md#14-validate-static-clearance-and-smoothing) | Validate static clearance and smoothing | Planned | — |
| [1.5](npc/phases/01-navigation.md#15-make-map-changes-and-async-delivery-safe) | Make map changes and async delivery safe | Planned | — |
| [1.6](npc/phases/01-navigation.md#16-publish-the-shared-interface-and-compatibility-checks) | Publish the shared interface and compatibility checks | Planned | — |

### Phase 2 — Entity lifecycle, profiles, collision, and Pawn control

| ID | Milestone | Status | Evidence or blocker |
| --- | --- | --- | --- |
| [2.1](npc/phases/02-entity-lifecycle.md#21-prove-engine-access-and-startup-order) | Prove engine access and startup order | Planned | — |
| [2.2](npc/phases/02-entity-lifecycle.md#22-build-the-manager-and-prove-stale-handle-rejection) | Build the manager and prove stale-handle rejection | Planned | — |
| [2.3](npc/phases/02-entity-lifecycle.md#23-define-minimal-profiles-and-asset-lifetime) | Define minimal profiles and asset lifetime | Planned | — |
| [2.4](npc/phases/02-entity-lifecycle.md#24-validate-placement-create-the-entity-and-roll-back-failures) | Validate placement, create the entity, and roll back failures | Planned | — |
| [2.5](npc/phases/02-entity-lifecycle.md#25-verify-collision-and-cleanup-under-engine-events) | Verify collision and cleanup under engine events | Planned | — |
| [2.6](npc/phases/02-entity-lifecycle.md#26-expose-the-minimal-pawn-api-and-run-the-full-slot-test) | Expose the minimal Pawn API and run the full-slot test | Planned | — |

### Phase 3 — Player-like movement and traversal

| ID | Milestone | Status | Evidence or blocker |
| --- | --- | --- | --- |
| [3.1](npc/phases/03-movement-traversal.md#31-establish-the-player-reference-and-physics-owner) | Establish the player reference and physics owner | Planned | — |
| [3.2](npc/phases/03-movement-traversal.md#32-generate-commands-and-reproduce-ground-movement) | Generate commands and reproduce ground movement | Planned | — |
| [3.3](npc/phases/03-movement-traversal.md#33-follow-paths-through-portals-and-stop-correctly) | Follow paths through portals and stop correctly | Planned | — |
| [3.4](npc/phases/03-movement-traversal.md#34-execute-crouching-jumping-and-directed-drops) | Execute crouching, jumping and directed drops | Planned | — |
| [3.5](npc/phases/03-movement-traversal.md#35-handle-ladders-and-moving-passages) | Handle ladders and moving passages | Planned | — |
| [3.6](npc/phases/03-movement-traversal.md#36-handle-local-avoidance-stuck-recovery-and-replanning) | Handle local avoidance, stuck recovery and replanning | Planned | — |
| [3.7](npc/phases/03-movement-traversal.md#37-verify-player-demonstrations-and-capability-approval) | Verify player demonstrations and capability approval | Planned | — |
| [3.8](npc/phases/03-movement-traversal.md#38-expose-movement-orders-and-run-full-slot-acceptance) | Expose movement orders and run full-slot acceptance | Planned | — |

### Phase 4 — Perception, intelligence and pursuit

| ID | Milestone | Status | Evidence or blocker |
| --- | --- | --- | --- |
| [4.1](npc/phases/04-perception-intelligence-pursuit.md#41-establish-repeatable-perception-scenarios) | Establish repeatable perception scenarios | Planned | — |
| [4.2](npc/phases/04-perception-intelligence-pursuit.md#42-acquire-and-lose-visual-contact) | Acquire and lose visual contact | Planned | — |
| [4.3](npc/phases/04-perception-intelligence-pursuit.md#43-hear-and-investigate-sound-events) | Hear and investigate sound events | Planned | — |
| [4.4](npc/phases/04-perception-intelligence-pursuit.md#44-build-memory-recognition-and-target-selection) | Build memory, recognition and target selection | Planned | — |
| [4.5](npc/phases/04-perception-intelligence-pursuit.md#45-reproduce-player-like-aim-while-moving) | Reproduce player-like aim while moving | Planned | — |
| [4.6](npc/phases/04-perception-intelligence-pursuit.md#46-pursue-intercept-and-search-after-losing-sight) | Pursue, intercept and search after losing sight | Planned | — |
| [4.7](npc/phases/04-perception-intelligence-pursuit.md#47-coordinate-small-groups-and-allocate-approach-positions) | Coordinate small groups and allocate approach positions | Planned | — |
| [4.8](npc/phases/04-perception-intelligence-pursuit.md#48-verify-learning-diagnostics-and-full-server-operation) | Verify learning, diagnostics and full-server operation | Planned | — |

### Phase 5 — Player-like combat, damage and animation

| ID | Milestone | Status | Evidence or blocker |
| --- | --- | --- | --- |
| [5.1](npc/phases/05-combat-damage-animation.md#51-establish-player-references-and-prove-damage-integration) | Establish player references and prove damage integration | Planned | — |
| [5.2](npc/phases/05-combat-damage-animation.md#52-validate-model-poses-hitboxes-and-hit-groups) | Validate model poses, hitboxes and hit groups | Planned | — |
| [5.3](npc/phases/05-combat-damage-animation.md#53-execute-player-style-knife-attacks-and-zombie-claws) | Execute player-style knife attacks and zombie claws | Planned | — |
| [5.4](npc/phases/05-combat-damage-animation.md#54-build-the-optional-reference-rifle-and-weapon-transitions) | Build the optional reference rifle and weapon transitions | Planned | — |
| [5.5](npc/phases/05-combat-damage-animation.md#55-resolve-damage-armor-knockback-and-game-rules) | Resolve damage, armor, knockback and game rules | Planned | — |
| [5.6](npc/phases/05-combat-damage-animation.md#56-synchronize-animation-attachments-audio-and-feedback) | Synchronize animation, attachments, audio and feedback | Planned | — |
| [5.7](npc/phases/05-combat-damage-animation.md#57-complete-death-corpse-and-wave-lifecycle) | Complete death, corpse and wave lifecycle | Planned | — |
| [5.8](npc/phases/05-combat-damage-animation.md#58-verify-learning-pawn-integration-and-full-server-operation) | Verify learning, Pawn integration and full-server operation | Planned | — |

### Phase 6 — Horde performance and diagnostics

| ID | Milestone | Status | Evidence or blocker |
| --- | --- | --- | --- |
| [6.1](npc/phases/06-horde-performance.md#61-capture-the-baseline-and-define-workloads) | Capture the baseline and define workloads | Planned | — |
| [6.2](npc/phases/06-horde-performance.md#62-instrument-the-complete-frame) | Instrument the complete frame | Planned | — |
| [6.3](npc/phases/06-horde-performance.md#63-schedule-work-fairly-across-npcs) | Schedule work fairly across NPCs | Planned | — |
| [6.4](npc/phases/06-horde-performance.md#64-share-routes-and-reduce-repeated-queries) | Share routes and reduce repeated queries | Planned | — |
| [6.5](npc/phases/06-horde-performance.md#65-measure-crowd-flow-and-recovery) | Measure crowd flow and recovery | Planned | — |
| [6.6](npc/phases/06-horde-performance.md#66-bound-entity-memory-and-network-costs) | Bound entity, memory and network costs | Planned | — |
| [6.7](npc/phases/06-horde-performance.md#67-exercise-overload-diagnostics-and-learning) | Exercise overload, diagnostics and learning | Planned | — |
| [6.8](npc/phases/06-horde-performance.md#68-establish-supported-limits-and-hand-off) | Establish supported limits and hand off | Planned | — |

### Phase 7 — Expanded weapons and ranged combat

| ID | Milestone | Status | Evidence or blocker |
| --- | --- | --- | --- |
| [7.1](npc/phases/07-weapons-ranged-combat.md#71-establish-the-supported-weapon-matrix) | Establish the supported weapon matrix | Planned | — |
| [7.2](npc/phases/07-weapons-ranged-combat.md#72-define-inventory-and-equipment-transitions) | Define inventory and equipment transitions | Planned | — |
| [7.3](npc/phases/07-weapons-ranged-combat.md#73-extend-trigger-reload-and-secondary-action-timing) | Extend trigger, reload and secondary-action timing | Planned | — |
| [7.4](npc/phases/07-weapons-ranged-combat.md#74-match-aiming-recovery-and-shot-distribution) | Match aiming, recovery and shot distribution | Planned | — |
| [7.5](npc/phases/07-weapons-ranged-combat.md#75-resolve-pellets-surface-interactions-and-penetration) | Resolve pellets, surface interactions and penetration | Planned | — |
| [7.6](npc/phases/07-weapons-ranged-combat.md#76-select-weapons-and-decide-when-to-fire) | Select weapons and decide when to fire | Planned | — |
| [7.7](npc/phases/07-weapons-ranged-combat.md#77-verify-presentation-sound-and-operator-control) | Verify presentation, sound and operator control | Planned | — |
| [7.8](npc/phases/07-weapons-ranged-combat.md#78-replay-policy-choices-and-measure-mixed-waves) | Replay policy choices and measure mixed waves | Planned | — |

### Phase 8 — Human tactics, squads and personalities

| ID | Milestone | Status | Evidence or blocker |
| --- | --- | --- | --- |
| [8.1](npc/phases/08-human-tactics-personalities.md#81-establish-roles-and-isolated-decision-fixtures) | Establish roles and isolated decision fixtures | Planned | — |
| [8.2](npc/phases/08-human-tactics-personalities.md#82-separate-skill-personality-and-orders) | Separate skill, personality and orders | Planned | — |
| [8.3](npc/phases/08-human-tactics-personalities.md#83-find-cover-hold-angles-and-peek) | Find cover, hold angles and peek | Planned | — |
| [8.4](npc/phases/08-human-tactics-personalities.md#84-add-squad-membership-and-evidence-limited-communication) | Add squad membership and evidence-limited communication | Planned | — |
| [8.5](npc/phases/08-human-tactics-personalities.md#85-assign-flanks-support-and-coordinated-movement) | Assign flanks, support and coordinated movement | Planned | — |
| [8.6](npc/phases/08-human-tactics-personalities.md#86-handle-escorts-retreat-and-independent-survival) | Handle escorts, retreat and independent survival | Planned | — |
| [8.7](npc/phases/08-human-tactics-personalities.md#87-evaluate-player-informed-tactics-and-fairness) | Evaluate player-informed tactics and fairness | Planned | — |
| [8.8](npc/phases/08-human-tactics-personalities.md#88-expose-squad-controls-and-test-mixed-populations) | Expose squad controls and test mixed populations | Planned | — |

### Phase 9 — Grenades, objectives and game mode integration

| ID | Milestone | Status | Evidence or blocker |
| --- | --- | --- | --- |
| [9.1](npc/phases/09-grenades-objectives-game-modes.md#91-discover-map-capabilities-and-declare-authority) | Discover map capabilities and declare authority | Planned | — |
| [9.2](npc/phases/09-grenades-objectives-game-modes.md#92-define-an-interruptible-objective-lifecycle) | Define an interruptible objective lifecycle | Planned | — |
| [9.3](npc/phases/09-grenades-objectives-game-modes.md#93-verify-optional-throwable-physics-and-effects) | Verify optional throwable physics and effects | Planned | — |
| [9.4](npc/phases/09-grenades-objectives-game-modes.md#94-support-plant-defuse-and-area-defense-tasks) | Support plant, defuse and area-defense tasks | Planned | — |
| [9.5](npc/phases/09-grenades-objectives-game-modes.md#95-add-hostage-escort-and-extraction-scenarios) | Add hostage, escort and extraction scenarios | Planned | — |
| [9.6](npc/phases/09-grenades-objectives-game-modes.md#96-coordinate-waves-infection-and-faction-changes) | Coordinate waves, infection and faction changes | Planned | — |
| [9.7](npc/phases/09-grenades-objectives-game-modes.md#97-expose-scripted-objectives-and-operator-tools) | Expose scripted objectives and operator tools | Planned | — |
| [9.8](npc/phases/09-grenades-objectives-game-modes.md#98-replay-mixed-rounds-and-hand-off-to-release-testing) | Replay mixed rounds and hand off to release testing | Planned | — |

### Phase 10 — NPC compatibility and release validation

| ID | Milestone | Status | Evidence or blocker |
| --- | --- | --- | --- |
| [10.1](npc/phases/10-compatibility-release.md#101-freeze-the-candidate-and-trace-requirements) | Freeze the candidate and trace requirements | Planned | — |
| [10.2](npc/phases/10-compatibility-release.md#102-verify-builds-discovery-and-public-apis) | Verify builds, discovery and public APIs | Planned | — |
| [10.3](npc/phases/10-compatibility-release.md#103-prove-slot-free-lifecycle-and-recovery) | Prove slot-free lifecycle and recovery | Planned | — |
| [10.4](npc/phases/10-compatibility-release.md#104-verify-player-parity-and-sensory-fairness) | Verify player parity and sensory fairness | Planned | — |
| [10.5](npc/phases/10-compatibility-release.md#105-exercise-optional-gameplay-combinations) | Exercise optional gameplay combinations | Planned | — |
| [10.6](npc/phases/10-compatibility-release.md#106-establish-the-final-performance-envelope) | Establish the final performance envelope | Planned | — |
| [10.7](npc/phases/10-compatibility-release.md#107-decide-learning-defaults-and-migration-behavior) | Decide learning defaults and migration behavior | Planned | — |
| [10.8](npc/phases/10-compatibility-release.md#108-verify-the-package-and-rehearse-rollback) | Verify the package and rehearse rollback | Planned | — |

# Deterministic replay and release evidence

[N12 navigation verification](../navigation/phases/n12-release-verification.md) · [NPC 10 integration](../npc/phases/10-compatibility-release.md)

## Independent references and fault injection

Freeze hypotheses, tolerances, measured host identity, workload and failure thresholds before optimization. Use analytic solids and live traces for [geometry](../navigation/geometry-conventions.md), exhaustive small graphs and time-expanded schedules for routing, and matched player commands for movement. Generate bounded rooms and mutate clearance, order, layers and timing. Preserve the smallest failing controlled input.

Inject owner loss, resource denial, interrupted publication, policy withdrawal and world change at every relevant [transaction boundary](../runtime/runtime-transactions.md). Compare intent separately from physical outcome in [paired trials](../runtime/information-boundaries.md#paired-acceptance-trials). Match server logs with controlled client captures during the [room test](../runtime/resource-admission.md#concentrated-room-trial). Include diagnostics-off runs, worst individual delay, memory after map rotation and the first failing workload. Keep controlled fixtures separate from live human aggregates.

## Scenario format

Each fixture identifies its schema, expected invariants, map and asset fingerprints, builds, effective configuration, profile and capability revisions, initial poses, inputs, random streams, server clock, obstacle timeline and permitted evidence. Use stable scenario-local IDs. Record order IDs, tick and within-frame sequence for external events. Capture barriers around worker submission, completion and delivery to reproduce a chosen interleaving.

Keep evaluator ground truth outside the decision snapshot. Restrict command recordings to controlled local tests. Reference operator-provided maps by fingerprint and distribute synthetic geometry. Keep production learning summaries separate from replay fixtures.

## Three complementary trials

1. **Portable reference.** Compare decoded rows, geometry and route costs against hand-calculated cases, scalar queries and independent directed search. Randomize valid synthetic layouts, truncated inputs, duplicate IDs, negative coordinates, seam contacts and overlapping floors. Reduce failures to the smallest reproducing input.
2. **Recorded execution.** Feed identical commands into a controlled player and an NPC from matched conditions. Compare physical results before evaluating decisions. Replay the bot from a goal alone to measure autonomous execution.
3. **Live integration.** Verify game DLL side effects, collision filters, observer rendering, latency, plugin ownership, networking and lifecycle. Repeat on each supported host combination. A portable pass leaves host-dependent assertions pending.

## Acceptance rules

| Result | Comparison |
| --- | --- |
| Lifecycle and damage | Exact identity, event order where specified, ammo balance, death count and terminal status. |
| Geometry and routes | Exact allowed actions and direction. Compare computed costs within declared numeric tolerances. Accept equivalent optimal routes unless ties are explicitly deterministic. |
| Motion | Align by elapsed time. Compare position, velocity, stance, takeoff, landing, support and first divergent contact. |
| Perception and learning | Hold seeds and observable evidence constant while varying hidden world state. Require identical pre-reveal decisions including shared routes and claims. |
| Random combat | Compare controlled seeds where possible and repeated outcome distributions otherwise. Separate mechanical accuracy from AI tracking. |

Before evaluating the candidate, repeat baseline runs, record normal variability and freeze units, tolerance, sample count, permitted differences and regression limits. Treat illegal physical transitions and stale identity access as failures regardless of average error. Retain the first divergence and the original failure alongside any rerun.

## Population and network matrix

| Population | Purpose |
| --- | --- |
| 0, 1 | Host overhead and individual behavior. |
| 8 | Small-group coordination and admission. |
| 16, 32, 64 | Common comparison workloads across navigation, horde and release plans. |
| 96, 128, 256 | Optional stress points only where measured reserve and server limits permit. Record rejected admissions and stop before exhaustion. |

Label synthetic consumers, actual NPCs and connected players separately. Record requested, admitted, active and completed counts. Pair cold and warm runs. Capture server frame p95, p99 and maximum, queue age, worst wait including unfinished actors, resource peaks, observer packet traffic, visible entity count and client frame times. Isolate CPU, network, entity reserve and rendering limits. Repeat with instrumentation disabled.

Use the [combat latency matrix](../npc/combat-integration.md#historical-contact-experiment). Add map rotations, repeated owner unload, long idle periods, low memory, callback reentry, delayed storage, interrupted multi-file publication and server restart. Record fixture, environment, expected outcome, actual outcome, evidence path and disposition per failure.

## End-to-end regression

A follower waits at a claimed ladder. A new door state invalidates the exit, the target moves behind a wall and the owner unloads during a route callback. Replay both worker completion orders. The follower must release its claim, discard the stale route and emit no attack or callback to the retired owner. Check the first divergence across obstacle revision, perception, route delivery and lifetime. Repeat after map replacement with reused indices.

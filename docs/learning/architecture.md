# Shared learning architecture

[Player navigation workflow](player-navigation-learning.md) · [Configuration](../architecture/configuration.md) · [Evaluation](../testing/testing-replay.md)

## Evaluation responsibilities

[Learning evaluation](evaluation.md) defines the evidence ladder and revocation rules. Segment by policy exposure and reserve evaluation cohorts before aggregation. Keep popularity, physical reliability, free travel and objective outcome separate. The data owner publishes a revocation generation independently of routine estimate revisions. Every consuming subsystem checks it before new decisions. Preserve only committed physical outcomes during withdrawal.

## Data flow and ownership

The engine adapter captures permitted evidence. Learning Core segments and classifies it, validates context, aggregates compatible counts and durations, and publishes approved immutable policy snapshots. Each game subsystem remains responsible for its own legality checks. Pawn exposes controls and mode-specific rules.

| Dataset | Purpose | Retention boundary |
| --- | --- | --- |
| Human observations | Estimate movement, route, combat and objective tendencies. | Use temporary connection generations. Persist anonymous contributions only. |
| NPC outcomes | Evaluate controller reliability and gameplay. | Tag controller and policy versions. Keep separate from human demonstrations. |
| Synthetic and controlled replay | Reproduce defects and measure parity. | Keep explicit test provenance and isolated fixtures. |
| Imported aggregates | Optional community estimates. | Retain origin batch IDs and source-specific contributions for removal. |

## Admission and quality

- Exclude spectators, free cameras, fake clients, replay actors and administrative movement from ordinary human evidence. Segment respawns, disconnects, teleports, boosts, plugin impulses and gravity changes. Keep unsupported causes in diagnostic counts.
- Track opportunities, attempts, completions, interruptions, failures, missing observations and dropped samples. A missing outcome cannot count as failure. Compare coverage in congested and quiet regions.
- Key samples by map and geometry identity, direction, floor, movement rules, profile, available alternatives, round stage and observation schema. Add weapon, objective, faction or adapter revisions where relevant. Use coarse floor-aware coverage alone for BSP-only movement.
- Cap repeated contributions within a temporary session and by source. Require support across independent rounds. Suppress sparse export groups. Persist no player identifiers, raw commands, communication or full movement histories.
- Detect unusual changes in travel times, success rates and coverage. Quarantine incompatible or suspicious batches for review. A detected change should trigger inspection before policy promotion.

## Estimation and use

Start from deterministic behavior. For exit choices, smooth observed counts toward a documented baseline distribution using a configurable prior weight. Condition on legal available choices. For travel times use compatible histogram quantiles and distinguish queues from motion. Shrink estimates toward the baseline when support is weak. Bound any effect and decay stale evidence by time bucket.

Record support, uncertainty and source mix alongside every estimate. Estimate variability across independent rounds or servers to avoid treating one repeated route as independent trials. Validate new estimators against the fixed baseline on held-out inputs. Defer contextual bandits and automated optimization until offline comparisons demonstrate clear benefits and bounded behavior.

| Consumer | Allowed guidance | Fixed constraint |
| --- | --- | --- |
| Navigation | Directional timing and congestion preferences | Physical feasibility, admissible search bounds and approved topology. |
| Search and squads | Rank possible exits and fallback positions | Authorized observations, expiry and communication rules. |
| Combat | Rank engagement distance, timing and equipment choices | Hit rules, recoil, spread, reaction limits and damage. |
| Game modes | Rank eligible approaches or suggest wave pacing | Mode authority, resources, objectives and scoring. |

## Reversible persistence

Keep local and imported contributions in versioned time buckets keyed by source, original batch ID, schema and context. Retain additive counts and bins. Derive averages and quantiles when publishing. Preserve source provenance through compaction. Prevent duplicate import after restart or re-export using an origin ledger. Disallow re-export of imported data by default.

Stage imports and validate dimensions, bin edges, counters, weights, compatibility and storage bounds. Publish an immutable aggregate generation only after validation. To remove a source, exclude its buckets, rebuild affected estimates and invalidate dependent policy caches. Preserve independent local data. When retention expires, evict matching evidence and refresh derived policy. On interrupted persistence restore the last verified generation.

## Promotion and rollback

Use [the configured modes](../architecture/configuration.md#learning-defaults). Freeze the evidence cutoff before evaluation. Hold out later rounds, independent servers for community claims and unseen maps for transfer claims. Compare benefits by workload and profile. Reject a policy that produces hidden-state leakage, forbidden traversal or excessive frame cost. Require independent review for topology changes.

Test duplicate imports, overlapping source batches, exclusion after compaction, a time-zone or clock change, storage exhaustion, a profile edit and disabling guidance mid-action. Rollback restores deterministic future decisions under the same live conditions. Keep committed gameplay outcomes intact.

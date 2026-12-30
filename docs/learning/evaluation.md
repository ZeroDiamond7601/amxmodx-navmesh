# Learning evaluation, promotion and withdrawal

[Shared learning architecture](architecture.md) · [Server workflow](player-navigation-learning.md) · [Modes](../architecture/configuration.md#learning-defaults) · [Information boundaries](../runtime/information-boundaries.md)

**Design contract.** Observation can operate on a consenting server without NPCs. Collection, evaluation, production use and sharing are independent decisions. A fresh installation has learning and sharing off. Establish the deterministic baseline before collecting evidence.

## Define the question

For each candidate record the eligible population, map and profile, available alternatives, hypothesis, baseline, primary metric, minimum useful improvement, uncertainty rule, cost ceiling, safety limits and rollback trigger before evaluation. Report unsupported groups and missing observations. Keep the comparison reproducible with a frozen cutoff and policy version.

| Evidence | Measure separately | Common confounder |
| --- | --- | --- |
| Route choice | Opportunities, choices and legal alternative sets | Spawn location, rewards, one-way exits or group following |
| Motion | Free travel, preparation, queue, action time and completion | Door timing, congestion or plugin impulses |
| Traversal | Attempts, successes, interruptions, recoveries and unknown outcomes | Gravity, equipment, skill and assistance |
| Tactical outcomes | Survival, objective completion, exposure and contact | Team imbalance, resources and mode rules |
| NPC execution | Controller reliability, behavior quality and server cost | Policy version, population and map changes |

Player success nominates an action for [independent certification](../navigation/certification.md). Popularity alone cannot lower a safety margin or establish tactical benefit.

## Split before aggregation

Assign whole rounds to disjoint collection and evaluation groups before combining counts. Use time buckets for later-round tests, independent source groups for community claims and unseen maps for transfer claims. Keep compatible schema, rule, map revision, controller, population band, NPC policy exposure and opportunity context with each anonymous aggregate. Suppress sparse groups. Do not persist player identifiers, command streams or full trajectories.

Keep outcome distributions and denominators needed for the declared question. Preserve bounded per-source contributions for withdrawal. If an aggregate lacks a required distinction, mark that comparison unavailable and collect a prospective group. Repeated tuning on a holdout requires a fresh final group.

## Evidence ladder

1. **Offline prediction.** Compare with a fixed prior or baseline travel estimate on held-out groups. Report coverage, duration error, choice calibration and uncertainty across independent rounds or servers. Test sensitivity to removing one source.
2. **Controlled replay.** Use isolated fixtures to execute baseline and candidate with matched public inputs, independent random streams and equivalent workload. Compare legality, completion, congestion, fairness, frame time and worst wait. Replays of aggregate-only observations cannot reconstruct unobserved alternatives.
3. **Shadow.** Record bounded choice disagreement, confidence and added cost without changing gameplay, consuming reservations or spending ammo. A different suggested route provides no observed outcome for that alternative.
4. **Approved live comparison.** On explicitly enabled deployments assign comparable whole rounds or server periods to baseline and candidate. Avoid interference from mixed policies in one horde. Balance map, mode and population, log departures from assignment and stop on safety or performance regression. Limit claims to tested conditions.

Compare behavior on servers with and without NPC exposure. A policy that herds players toward one exit can generate its own apparent popularity. Keep exposed evidence separable, limit repeated contributions and investigate drift before promotion. Insufficient evidence keeps the deterministic baseline.

## Revision and revocation

| Event | Required behavior |
| --- | --- |
| Routine estimate refresh | Existing work may finish on a labeled, authorized frozen revision. New requests use the selected snapshot. |
| Planned replacement | Stage and evaluate a new immutable policy. Switch at a declared boundary. Record whether previous work remains authorized. |
| Withdrawal or emergency shutdown | Advance the affected revocation generation before accepting further decisions. Stop serving the withdrawn policy immediately. |
| Evidence deletion or source exclusion | Revoke affected derivatives, invalidate cached imports and rebuild from retained permitted contributions. Prevent accidental reimport of excluded batches. |
| Collection disabled | Stop capture and discard incomplete observations. Report separately whether guidance, sharing, stored data or derived products remain enabled. Global off also withdraws guidance. |

Check authorization at submission, delivery, cache lookup, decision selection and action commitment. Fence queued jobs, fields, active route preferences, target rankings and squad orders. Protect an already committed landing or discharge. At the next safe choice recompute from current lawful observations and the baseline. Never rewind applied damage. Persist withdrawal state before allowing guidance after restart. When recovery is uncertain boot with guidance off.

## Acceptance trials

Withdraw while a worker is solving, during a legacy callback, after field publication, mid-jump and between shots. Remove a source after compaction and replay a duplicate import after restart. Verify no revoked recommendation influences the next eligible choice. Compare against a baseline starting from the same current physical state. Report discarded work, pending cleanup, remaining evidence and first decision under the restored policy.

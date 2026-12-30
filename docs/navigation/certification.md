# Navigation certification and early map approval

[N1 pairing](phases/n01-loading-validation.md) · [Geometry conventions](geometry-conventions.md) · [N5 actions](phases/n05-movement-traversal.md) · [N8 publication](phases/n08-nav-generation-editing.md) · [NPC readiness](../npc/phases/01-navigation.md)

**Design contract.** An operator can approve an existing authored map before a generator exists. Map identity, static geometry, host behavior and controller execution are separate findings. A reviewed fingerprint proves the approved input identity only.

## Bootstrap an authored map

1. Choose one controlled room with a walkable floor, a disconnected floor, a door and an independently known reference route. Record the game, source roots, actual loaded world, byte counts and exact BSP and NAV fingerprints.
2. Parse independently under N1 limits. Reject structural corruption, conflicting names, unapproved source relationships and known byte-count mismatches. Compatibility requires a matching nonzero NAV-recorded BSP size.
3. Keep missing or zero metadata unverified. Allow documented isolated inspection only. To pursue strict use, establish provenance, independently validate the geometry, produce a corrected or regenerated candidate separately, then restart the complete audit. Never fill the size from the current BSP as proof of origin.
4. Review the compatible pair against the actual world. N2 compares contents, support, hull clearance and brush poses. N3 checks layer selection, directed connectivity, blocked regions and unreachable controls. Include known failure cases. Record unresolved regions explicitly.
5. Compare selected clear, blocked and boundary cases with live traces under the same filter. An isolated Phase 0 probe may use the controlled setup before approval. It cannot authorize normal NPC spawning.
6. An identified operator reviews the evidence and approves the exact pair and scope. Record independent reviewer approval for topology edits. N1 validates the manifest on load. Require a matching live world and freshly verified placement for each spawn.

A manually reviewed fixture report is sufficient for this early workflow. N8 later supplies repeatable generation and export. An unverified pair cannot enter strict NPC use by disabling an unrelated check.

## Evidence record

Include schema, source relationship, fingerprints, format versions, world binding, geometry policy, topology and sidecar revisions, validated regions, build, filter, host capabilities, movement profile, weapon restrictions, physics settings, controller revision, action direction, tolerances, replay reference, failures, reviewer and decision. Persist portable evidence separately from current runtime handles and leases.

| Gate | Evidence | Permitted exposure |
| --- | --- | --- |
| Structural | Bounded independent parses | Component inspection |
| Compatible | N1 source and size checks | Documented compatibility queries |
| Verified pair | Reviewed manifest or verified generation record | Strict combined queries within validated scope |
| Live placement | Matching world, ground, occupancy and resource checks | Controlled stationary body |
| Action approved | Directed static, host and controller trials for the affected profile | Production search and execution of that action subject to current restrictions |
| Tactical enrichment | Verified visibility or encounter section | Corresponding optional queries only |

## Isolated action trial

Use a controlled test world, allowlisted test actor, one nominated corridor, bounded attempt count, explicit start and end states, abort condition and safe teardown. Keep candidate actions outside production graphs, shared fields, normal Pawn requests and human learning. Script the intended command sequence and compare the resulting contacts with an independent reference.

| Action | Vary | Reject on |
| --- | --- | --- |
| Walk or step | Hull, slope, step limit and approach angle | Lost support, clipping or incorrect layer |
| Jump or crouch jump | Takeoff speed and offset, gravity, weapon, headroom and landing margin | Success only at a single fragile sample or missed landing |
| Ladder | Direction, exit occupancy, reversal and interruption | Unsupported dismount or overlapping entry |
| Platform | Arrival phase, support speed, missed boarding and stop | Unsafe wait, unsupported ride or stale window |
| Break or use | Permission, target replacement, approach and failed activation | Unverified interaction or crossing before clearance |

Promote the smallest passing envelope. Require measured margins, independent approval and repeatability on supported configurations. An isolated success cannot enable a whole class of jumps. On failure preserve a minimized fixture with input geometry, profile, command history from the controlled trial and first divergence.

## Revision and recovery

Revoke affected evidence when input bytes, dependencies or movement assumptions change. Temporary occupancy changes current feasibility independently. Validate the complete staged revision, switch one reference and retain the last verified revision through a clean restart. Interrupt each write and both sides of activation. At restart choose a complete verified revision matching the current world or report unavailable. Never assemble a pair from different revisions.

**Acceptance.** Spawn a stationary test actor on an approved authored map before N8. Enable walking after its isolated replay. Demonstrate that a failed ladder, missing tactical section and unsupported weapon each withhold only dependent features. Repeat after a same-size BSP replacement and a controller change.

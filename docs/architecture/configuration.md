# Configuration, feature availability and migration

[Module architecture](layered-architecture.md) · [Learning](../learning/architecture.md) · [Pawn compatibility](../navigation/phases/n11-pawn-api-diagnostics.md)

These are proposed configuration locations and semantics. The files become installation requirements only when implemented and documented for a specific release.

## Operational limits and withdrawal

Expose effective values, source, revision, scope, permission and activation boundary. Operators can reduce [measured admission limits](../runtime/resource-admission.md). A profile edit cannot expand certified geometry or [host support](host-capabilities.md). Reject conflicting ownership and report the controlling rule.

Treat [guidance withdrawal](../learning/evaluation.md#revision-and-revocation) as immediate for new decisions. A disabled policy cannot return through a pending reload, cached field or configuration rollback. Keep evidence deletion separate and require explicit reapproval after an uncertain restart.

## Registry

| Proposed location | Contents |
| --- | --- |
| configs/navmesh/settings.ini | Shared frame and memory budgets, queue limits, cache policy, diagnostics and feature flags. |
| configs/navmesh/movement.ini | Supported hulls, movement profiles, units and traversal limits. |
| configs/navmesh/materials.ini | Material mappings, overrides and fallback behavior. |
| configs/navmesh/learning.ini | Collection, retention, storage, contribution limits, policy selection and optional sharing. |
| configs/navmesh/maps/ | Map-specific pairing manifests, movement exceptions and reviewed overlays. |
| configs/npc/settings.ini | Population target, entity reserve, simulation frequencies and corpse policy within global limits. |
| configs/npc/profiles.ini and factions.ini | Archetypes, model references, default roles and relationships. |
| configs/npc/weapons.ini and abilities.ini | Equipment definitions, capabilities, action timing, resources and dependencies. |
| configs/npc/personalities.ini and behaviors.ini | Skill, personality ranges, decision weights and fallback roles. |
| configs/npc/modes/ | Named scenarios, eligibility, gameplay options and permitted overrides. |

For each field document type, units, range, default, owner, supported schema, reload timing and affected revisions. Report effective value, source and fallback reason. Maintain distinct capability states for unavailable build features, missing runtime hooks, operator-disabled options, pending assets and active features.

## Precedence and scope

Apply built-in defaults, server settings, compatible map overrides, active game-mode choices and authorized per-instance overrides in that order. Later layers may customize only declared fields within server and capability limits. A profile can restrict a supported action. It cannot enable a missing hook or enlarge a global budget. Only explicit operator settings may enable evidence sharing or authorize imports.

Validate the complete candidate before applying it. Reject nonfinite values, duplicate IDs, invalid ranges, unknown required versions, cyclic references, incompatible units and contradictory ownership. Disable an isolated invalid optional profile with diagnostics. Reject a global change if dependent live objects would enter an inconsistent state.

## Learning defaults

| Setting | Proposed behavior |
| --- | --- |
| Fresh installation | Learning off and sharing off. Server navigation works independently. |
| First explicit enable | Observe locally unless the operator selects another eligible mode. |
| Shadow | Compute comparisons within spare capacity. Keep gameplay and resource claims independent. |
| Apply | Activate an approved revision for eligible consumers. Topology needs separate local approval. |
| Disable or reset | Disable stops guidance and collection. Reset is a distinct scoped action for persistent evidence. Cache cleanup preserves evidence. |

## Reload and recovery

- **Next frame.** Apply validated diagnostic and soft scoring settings through an immutable revision. Freeze active action timing through commitment.
- **Next safe action or round.** Revalidate movement, equipment, hulls and role changes. Release incompatible claims and invalidate affected fields before activating changes.
- **Next map or restart.** Defer new precache requirements and host hook changes until the legal initialization window. Expose pending status to operators.

Keep the previous verified configuration, record changes by revision and provide a migration preview. Upgrade copies of old schemas, preserve unknown optional data for rollback and restore the previous bundle if verification fails. Test a partial write, missing model, disabled NPC simulation, map override with the wrong fingerprint, incompatible policy revision and downgrade to the prior package.

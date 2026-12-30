# Slot-free NPC movement simulation

[Phase 3](phases/03-movement-traversal.md) · [Engine adapter](../architecture/engine-integration.md#collision-filter-contract) · [N5 actions](../navigation/phases/n05-movement-traversal.md#directed-action-record)

The controller receives the same command representation from autonomous steering and controlled replay. Verify displacement on the intended game build before selecting velocity-driven or swept controller movement. Record the chosen strategy per mode and the exact pre-physics and post-physics observations.

## Ordered command timeline

Stamp each controlled input with world epoch, actor lifetime, frame sequence, command ordinal, duration and transitions. A frame can contain multiple commands. Split a long command into bounded steps without replaying a transition. Advance weapon deadlines on the same simulation clock. Record contact order, support and button changes at boundaries.

Use [host trials](../architecture/host-capabilities.md#command-and-physics-trials) to compare different command distributions against matching player traces. If velocity ownership loses intermediate contacts, trial isolated controller sweeps. Never combine both displacement paths for one interval. Convert feet, hull and eyes under [shared conventions](../navigation/geometry-conventions.md).

## Inputs and state

A command carries sequence, elapsed simulation time, view orientation, forward, side and vertical input, held buttons and explicit transitions. Maintain feet, stance-dependent origin and eye offsets, hull, velocity, support identity, surface, gravity, movement mode, timers, external impulses and previous buttons per NPC lifetime. Keep movement scratch data out of the SDK's [client-indexed arrays](../../sdk/hlsdk/pm_shared/pm_shared.c#L115).

Resolve the effective profile from body, weapon speed limit, game rules, stance, injury and active abilities. Changes affecting legal crossings advance the capability revision. A lower movement speed can make a planned run-up impossible. Recheck the affected action before commitment.

## Command execution

1. Validate world, actor and order. Sample the support transform and velocity. Classify ground, air, ladder or water. Use the same ground normal and epsilon policy as N2. Keep posture and immobilization as independent state.
2. Convert input relative to the view. Clamp combined movement once. Reproduce the reference game's friction, edge behavior, acceleration, reversal and weapon slowdown. Separate desired movement from external velocity.
3. Apply button transitions once. Check headroom before standing. Preserve the appropriate foot or airborne reference during hull changes. Resolve held jump, re-press, crouch timing and stamina according to the active rules.
4. Integrate with the [shared time policy](../runtime/simulation-scheduling.md). For controller-owned sweeps, compare direct sliding and step-up, forward and step-down candidates. Verify the whole hull along both paths. Reject unsupported steps and clips through thin brushes.
5. Clip velocity against blocking planes. Test a two-plane crease and a closed corner. Bound bump iterations and stop at the last verified pose on unresolved contact. Preserve intended external impulses. Record why progress stopped.
6. Recompute ground contact, support changes, actual velocity, landing speed and traversal progress. Publish one committed pose, one set of contact events and one landing outcome. Relink through the engine adapter.

## Modes and transitions

| Mode | Entry and execution | Exit proof |
| --- | --- | --- |
| Ground | Supported floor, slope limits, braking, stair clearance and edge friction. | Jump, loss of support or deliberate transition. Avoid snapping across a gap. |
| Air | Gravity, supported air control, collision sliding and external impulses. | Verify landing region and actual fall velocity. Send one impact to combat. |
| Ladder | Valid face, mount angle, contact and passage lease. | Verify dismount clearance and supported feet before releasing the claim. Recover on contact loss. |
| Water | Confirm depth, supported swim profile and buoyancy rules. | Check surface, lip and clearance for exits or water jumps. |
| Riding | Record local support position, rotation and base velocity. | On detachment apply verified inherited motion once. Invalidate destroyed supports immediately. |
| Special traversal | Require explicit launch, landing and interruption evidence for pads, leaps or custom movement. | Reclassify from actual position after interruption. Retire stale actions and reservations. |

When immobilized, suppress voluntary movement while continuing the physical response required by the mode. Keep friction-driven sliding separate from voluntary strafing. Gate bunny hopping, surfing and custom gravity on measured support. A known unsupported transition blocks strict planning.

## Recovery and acceptance

Measure effort, displacement along the intended corridor and blocker identity. A queue, knockback or committed action suspends ordinary stuck detection. Try bounded steering corrections, a verified retreat, an allowed interaction and finally a detour. Reconcile the route cursor by area, floor and progress after displacement.

Replay diagonal starts, counter-strafes, edge stops, low ceilings, moving platforms, knockback during crouch, two actors converging, takeoff after weapon switch and firing while stepping off a ledge. Repeat with different server frame sequences at equal simulated time. Record first divergent step, position and speed errors, contact ordering, apex, landing and action outcome. Require a matching autonomous trial before advertising the capability.

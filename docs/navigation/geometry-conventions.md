# Geometry conventions and comparison fixtures

[Architecture](../architecture/layered-architecture.md) · [BSP queries](phases/n02-bsp-contents-collision.md) · [NAV regions](phases/n03-nav-geometry-connectivity.md) · [Movement](../npc/movement-simulation.md)

**Design contract.** N2 owns the shared geometric definitions. N1 validates serialized inputs, N3 and N8 use the same predicates, N4 and N5 consume their results, and the engine adapter measures where live behavior differs. Numerical thresholds are pending host measurements.

## Coordinates and reference points

| Value | Meaning and conversion |
| --- | --- |
| World position | GoldSrc world units, positive Z up. Keep map coordinates unchanged. Convert local brush points with the observed pivot, orientation and translation at the sampled time. Transform directions without translation. |
| Time and motion | Seconds internally, units per second for velocity and units per second squared for acceleration. Convert command milliseconds once. Record view angles in degrees and the tested host basis for forward, side and up. |
| Actor origin | Engine reference point for the current hull. Record local minimum and maximum bounds explicitly. Never assume a standing origin for a crouched actor. |
| Feet | Center of the lower hull face. For an axis-aligned hull add the horizontal midpoint of its local bounds and the minimum Z to the origin. Subtract the same offset to place the origin from feet. |
| Support | Trace contact point, normal, surface identity, time and moving support frame. On a slope the contact may lie away from the feet center. |
| Eyes and weapons | Apply the measured stance and pose offsets at the observation or discharge time. Preserve both eye and muzzle locations for obstruction tests. |
| NAV surface | XY footprint with a sampled floor Z. A vertical floor projection and a closest point in space are different queries. Record floor residual and layer. |

Each input declares its reference point. Document legacy Pawn conversions individually. Convert at the adapter boundary and round-trip standing, asymmetric, ducked and transitioning hulls. Test ducking under a ceiling and uncrouching on a moving platform. Never move the actor solely to make an invalid conversion fit.

## Predicate policy

Maintain a versioned table per host and movement profile. Each entry records units, comparison direction, equality rule, reference fixture, measured error and approved range. Changing a predicate invalidates affected derived data and certificates.

| Predicate | Required behavior |
| --- | --- |
| Plane and seam | Normalize the plane and distance together. Reject degenerate normals. Inside the measured ambiguity band, visit both relevant branches or return uncertain. Keep start-solid and all-solid distinct. |
| Ground and slope | Compare normalized support normal against the profile limit. Measure support distance separately from allowed step height. Check headroom, rise, forward sweep and landing independently. |
| Portal | Intersect usable intervals at the crossing. Apply hull inset once. Retain separate openings. A point contact cannot prove positive-width passage. Check exact-fit cases live. |
| Floor tie | Gather all candidates in tolerance before ranking by valid support, residual, continuity and stable identity. Preserve ambiguity for strict callers when layer cannot be established. |
| Time and pose | Match brush transform, support, eye and collision samples to the same world and simulation interval. Expired evidence requires a live check. |

Keep a tolerance for floating-point comparison separate from clearance margin, behavioral arrival radius and measured engine contact offsets. Never increase a tolerance to authorize a failed traversal. Use stable ordering for ties without relying on approximate equality as a sort comparator.

## Precision and storage

Reject non-finite inputs, invalid bounds and out-of-range indices before arithmetic. Check count products and coordinate-to-grid conversion before allocation or integer narrowing. Derive supported coordinate ranges from format, grid and engine trials. Record the tested range. Preserve source bytes for identity. Specify rounding, units, precision and maximum reconstruction error for every quantized sidecar field. Revalidate reconstructed geometry before activation. Quantization cannot join disconnected floors or create clearance.

## Independent checks

1. Build a sloped room with stacked floors, a shared corner, a narrow doorway, a rotating brush and a lift. Sweep just below, at and above each threshold in both directions.
2. Compare offline BSP, independent analytic fixture expectations and live engine traces with identical hull, filter and pose. Compare hit identity, fraction, normal, support, solid flags and final feet. Separate static mismatches from dynamic contact.
3. Translate a fixture and permute area IDs. Stable geometric results should survive after mapping identities back, except declared tie breaks. Increasing hull width alone cannot open a previously too-narrow passage.
4. Repeat on both platforms and after serialization. Record the first divergent predicate and minimize the geometry. Block only affected strict queries until the discrepancy has a verified resolution.

Use these cases for [certification](certification.md) and [replay](../testing/testing-replay.md). A reference that calls the same production predicate cannot independently establish correctness.

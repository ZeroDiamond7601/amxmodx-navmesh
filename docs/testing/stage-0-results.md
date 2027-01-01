# Stage 0 implementation evidence

[Reproduce these runs](stage-0-automation.md) · [Tracker](../implementation-status.md) · [Original fixtures](stage-0-baseline.md)

## Test manifest

- Windows Win32 Release, MSVC 19.51.36248, base e8c4451 with working-tree changes. Bundled SDK glue. Original combined DLL SHA-256 `7fdeeaa50878445d94cac49b4ee85b8dd66355377e7c50d72c749ebb934912df`.
- HLDS protocol 48, build 10210, CS 1.6 mp.dll, Metamod-r 1.3.0.149, AMXX 1.10.0.5479, no ReAPI. AMXX reported a game configuration engine CRC mismatch, expected 2C9EDE6B and observed E739418A. Server CRC 57C8CF95. Withhold offset-dependent integrations on this combination.
- Disposable local copy. An initial launch with the IP flag reported a LAN address and was stopped. Subsequent trials explicitly disabled TCP/IP. No humans or fake clients participated. Four available player slots. Main map de_dust2, rotation to de_dust. No assets or raw server logs are committed.
- The [runner](../../scripts/test_stage0.py) passed five repetitions per case in core-only (5), default module (5), and combined (8) configurations. Both original Pawn sources compiled. Seventeen server runs passed on Windows including game-only, manual polling, no consumer, reversed listeners and rotation. Linux builds are configured in CI and remain unobserved locally.
- The server fixtures run a bounded number of frames. In modes 1–8 only intervals above zero and at most 100 ms enter the trial clock. These samples exclude startup stalls. They cannot establish worst-case server latency or horde limits.

The follow-up Win32 Release build used combined DLL SHA-256 `d01bb7a87c3865f9da020e50d2719d8593202564e506949412025b3292a05a04`. The full command in the [lab guide](stage-0-automation.md#isolated-windows-hlds-lab) plus `--repeat 5` and the local `--assets` directory passed all 90 CTest executions, nine map pairs, two models, three Pawn compilations and 21 HLDS modes. The original performance table below remains tied to the earlier build.

## N1 loaders

- The follow-up listener run enqueued 32 tasks and replaced the world in the same frame before dispatch. No retired ID reached Pawn. The replacement published generation 3. With caching disabled, the ordinary trial produced the same two segments, 1.000 length and generation 2 as the cache-enabled trial. Strict rejection is recorded under 0.16.

N1.1–N1.3 use the [baseline evidence](stage-0-baseline.md). The [file resolver](../../src/core/io/map_source.cpp) worked with the real AMXX game root. The [NAV matrix](../../tests/unit/nav_validation.cpp) tests every proper nonempty prefix of tactical v4 and v5 fixtures, bad extensions, invalid geometry, counts, IDs, missing targets and one-way links. Nine corresponding CS maps in the baseline passed NAV and BSP parsing. The representative NAV files were all v5.

- Raw NAV input is limited to 64 MiB. Decoded reservations use a 96 MiB estimate. A maximum of 65,536 areas, 262,144 grid cells and two million estimated area-cell references applies. Coordinates must be finite within ±131072 units. A place record is at most 1024 bytes.
- Area zero and UINT32_MAX are reserved. Hiding spot zero is valid and must resolve when referenced. Approach endpoints can be absent. Direction 7 is allowed only on an absent predecessor or successor. The nine local files established real examples of zero hiding IDs and missing predecessors. Unknown extra bytes are isolated up to 1 MiB and reported. Local tails occurred on de_aztec (879), de_nuke (29756) and de_train (11). They preclude strict approval.
- [Publication](../../src/amxx/map_runtime.cpp) stages sources and ladder references, then drains workers and clears handles only after validation. The 384 MiB admission estimate covers active BSP and staged BSP bytes, decoded NAV, temporary NAV input and scratch allowance. It is a conservative request guard for those categories. It does not count every allocator or engine object.
- The live de_dust2 pair had 2,057,288 BSP bytes, 718 areas and binding `de_dust2/10656381336473588743/6989941884286236665`. Its status was compatible. An absent explicit NAV left the pair and generation intact. One async task produced two segments, length 1.000 and success 1. The queued reload advanced generation once. The demo and second listener saw four broadcasts including separate BSP/NAV calls. The standalone consumer saw two. Live testing exposed a float/cell calling convention error. The corrected forward passes a promoted double.
- The [cache trial](../../src/core/io/derived_cache.cpp) stores two synthetic NAV-only sections, area IDs and outgoing degrees. Each entry is checked against the graph. A little-endian NMC1 header stores schema, endian marker, fingerprint algorithm, count, size and directory checksum. Fixed section records store kind, producer, NAV fingerprint, word offset and count, rules version and checksum. Both sections are bounded by the area limit. They consume 2,872 bytes each on de_dust2. Cold and warm runs agreed. The [fault test](../../tests/unit/cache_validation.cpp) covers one damaged section, invalid directory, truncation, interrupted sibling, unavailable location and changed dependency. Reuse is optional and off by default. No speedup claim or gameplay dependency follows from these synthetic sections.

## Host and owner lifecycle

**0.1, 0.11 and 0.15.** HLDS loaded one DLL with a consistent runtime identity. Metamod attachment preceded AMXX attachment, plugin loading, worldspawn, activation and frame delivery. Rotation showed deactivation, plugin teardown and two fresh registrations. Process exit did not demonstrate both detach callbacks. The [DLL harness](../../tests/integration/host_probe.cpp) exercised both orders, early calls, duplicate attach, failed AMXX startup, forward ID zero, ignored results, nested polling and stale-result suppression. The manual build and both real Pawn listener orders passed. An [independent Metamod observer](../../tests/integration/metamod_observer.cpp) ran before and after the module. Each run recorded 151 pre calls, 151 post calls, zero suppressed calls and 151 module frames. A paused plugin missed exactly one broadcast. It resumed and read all 32 paths after the earlier listener requested destruction. The legacy broadcast is global. Independent unload, replacement and scoped owner retirement remain unverified. Keep scoped callback capabilities disabled.

### Bundled SDK change

The initial invalid dual registration produced 302 module frames for 151 engine frames. The standard callback fires after the SDK has already replaced the host pointers and copied its hook table. A project-specific four-line guard in the [bundled AMXX SDK entry](../../sdk/amxmodx/public/sdk/amxxmodule.cpp#L2284) calls the opt-in admission check before either change. This is a local change based on e8c4451. The SDK ABI and non-probe builds are unchanged. Preserve the guard when updating the SDK. The negative test expects a rejected second attachment and no active frame pump. Use only AMXX modules.ini for normal registration.

## Bodies and motion

**0.2–0.5 and 0.12.** The [live trial](../../src/integration/engine/live_trial.cpp) used info_target, hull 1, world ground, a reserve of 64, mins (-16,-16,-36) and maxs (16,16,36). The first body occupied index 94 at (448,2464,-91.97). Four bodies occupied 94–97. The engine count returned from 98 to 94 and outstanding charges returned to zero. The [simulated test](../../tests/integration/entity_probe.cpp) separately covers 32 occupied client indices, refused placement, flags, index reuse and deferred frees.

Early live failures exposed signed engine string offsets and borrowed model path storage. The probe now accepts nonzero offsets and retains precache keys through map teardown. The two assets produced distinct model registrations. Model assignment, player-like rendering and player identity are separate concerns.

| Trial | Server observations | Pending |
| --- | --- | --- |
| Stationary, MOVETYPE_STEP and SOLID_SLIDEBOX | Body remained allocated until scheduled removal. Touch callbacks occurred. | Human blocking, clips, doors and trigger matrix |
| Engine velocity and jump | Gravity, world support and vertical displacement observed. | Stairs, moving supports, landing accuracy and reference command envelopes |
| MOVETYPE_NONE with swept hull | Position advanced to approximately (463,2473,-92). Engine velocity remained zero. | Controller gravity and support handling |
| Command grouping | [Fixture](../../tests/unit/phase0_contracts.cpp) preserved four presses, four releases and two supported jumps over eight commands in 176 ms at four grouping sizes. | Real player comparison, recoil and prediction |

No movement adapter is approved yet. No player-indexed movement simulation is used.

## Combat and presentation

**0.6–0.8.** Four ray heights were sampled before and after rotation. On GIGN, offsets +6 and −22 returned groups 3 and 8, while +28 and +48 missed in the initial pose. In the cluster, a nearer body intercepted rays. These observations withhold reliable head or limb damage. A controlled contact from index 94 to 95 changed health from 100 to 90 once. It exercises the trial ledger only. The portable fixture checks cancellation, callback reentry, duplicate suppression and a single lethal notification. Native damage callbacks, armor and player interactions remain open.

GIGN attachment zero yielded a moving sample. Attack sequence 14 restarted on ticks 50 and 54. Death sequence 101 ran on tick 68. One sound emission was recorded. This does not verify client playback or a visible attachment entity.

## Delivery and load

**0.9, 0.10 and 0.14.** Each row below used 134 accepted trial frames, including frames after body removal. The memory samples are whole-process peaks. Timing is the server frame interval, including work outside the module.

| Trial | Median ms | p95 ms | Max accepted ms | Peak working set bytes |
| --- | ---: | ---: | ---: | ---: |
| Game alone | — | — | — | 101859328 |
| Combined without Pawn | — | — | — | 105725952 |
| Stationary | 10.747 | 11.882 | 58.581 | 110542848 |
| Velocity | 10.648 | 11.880 | 49.800 | 109858816 |
| Sweep | 10.859 | 11.852 | 60.364 | 110063616 |
| Four nearby | 10.664 | 11.875 | 65.129 | 110567424 |
| Four dispersed | 10.803 | 11.878 | 61.748 | 110759936 |
| Observation only | 10.745 | 11.901 | 51.679 | 110084096 |

The follow-up listener run delivered 34 jobs including one initial path, one while the second plugin was paused and 32 after resume. Peak sampled request depth was 31. Independent maxima were 0.065 ms in queue, 0.006 ms on the worker, 0.114 ms waiting for dispatch and 0.166 ms end to end. These one-unit paths measure dispatch overhead on an empty server. They exclude canceled work and callback execution. They establish no routing budget.

Command, player observation and delivery counters were zero with no connected players. Network corrections, late visibility, packet loss, nearby plugin contention and full-roster behavior cannot be inferred. Sustained worker utilization and equivalent long idle baselines remain outstanding. Player learning stays off.

## Round and placement authority

**0.13.** A forced one-second restart produced a native restart log and a Pawn round-reset observation. Keep the game DLL authoritative. Two single-body waves used indices 94 and 95 with four reserved client slots. Each restored the count to 94 and released its charge, with no native round end or restart logged. Elimination, objective completion, disconnect and timeout require further trials.

**0.16.** The live strict trial rejected the unapproved de_dust2 pair at generation zero without a broadcast or submitted path. The [host harness](../../tests/integration/host_probe.cpp) derives a synthetic room from the [wire fixtures](../../tests/fixtures/map_fixture.h). Area 7 is on the lower floor. Area 42 is raised by 128 units and disconnected. Zero metadata, wrong sizes, missing approval and equal-size changed geometry fail strict acceptance. Matching exact fixture inputs pass the metadata gate. This is a test-only approval. The [authored-map procedure](../navigation/certification.md#bootstrap-an-authored-map) still requires N2 support and obstruction checks, N3 layer and route comparisons, a live room with a door and operator review. No production placement has been authorized.

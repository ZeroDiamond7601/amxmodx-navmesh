# Host capabilities and certification

[Phase 0](../npc/phases/00-feasibility.md) · [Engine adapter](engine-integration.md) · [Pawn interface](../navigation/phases/n11-pawn-api-diagnostics.md) · [Release](../npc/phases/10-compatibility-release.md)

**Planning contract.** One Metamod-enabled AMXX binary owns one runtime. A declaration in a header establishes a candidate integration point. Live support requires evidence from the exact host combination.

## Capability record

Key a report by operating system, architecture, module build, engine, game DLL, Metamod, AMXX, optional extensions, plugin order and relevant settings. For each operation record actor types, required hooks, observed ordering, thread, inputs, allowed mutations, result convention, fallback, fixture, first divergence and dependent features.

Use unknown, experimental, verified, failed and unsupported states. Only verified operations enter production capability sets. Record why a feature is unavailable. On dependency change invalidate affected evidence and repeat the fixture before advertising support. Distinguish a missing optional attachment from a failed damage or collision path.

## Hook audit

1. Compare [module configuration](../../src/moduleconfig.h#L31), [current callbacks](../../src/amxx/amxx_api.cpp#L188), SDK tables and actual binary exports. Verify pre/post table, signature, calling convention, return value, original result access and required thread.
2. For each Metamod observer verify the explicit ignored result on normal, invalid-input, unavailable-service and teardown paths using the [result contract](../../sdk/metamod/meta_api.h#L92). Require independent authorization and trials for any operation that changes the original outcome.
3. Record a trace with a neighboring plugin on each side of the module. Compare original call count, results before and after, runtime identity and frame sequence. Repeat with no demo, repeated polling, partial startup, alternate detach order and map change inside delivery.
4. Establish the legal forward registration window, valid ID range including zero, failure sentinel and float transport. Exercise a precompiled plugin, an optional-native consumer with a missing capability and a consumer removed while callbacks are pending. Test pause separately from unload.
5. Verify individual owner retirement before supporting persistent scoped callbacks. Collective [AMXX shutdown](../../sdk/amxmodx/public/sdk/amxxmodule.cpp#L2608) alone cannot prove individual lifetime. Where unavailable restrict that feature to a verified pull model with current-owner validation or disable it.

## Command and physics trials

Capture ordered [command boundaries](../../sdk/hlsdk/engine/eiface.h#L486), command duration, frame boundary, pre/post physics pose and action deadlines in controlled trials. [Player movement](../../sdk/hlsdk/pm_shared/pm_shared.c#L2931) uses command duration. Compare one long command, equivalent short commands and press plus release within one frame. Record expected differences from the player reference for each distribution.

Choose one displacement owner for each supported mode. If velocity integration cannot represent required intermediate contacts, trial bounded controller sweeps with host movement disabled for that mode. If neither passes, publish the limitation. Reject fake clients and player-indexed scratch state for NPCs.

## Round authority

| Mode | Authority | Required proof |
| --- | --- | --- |
| Native CS | Game DLL | NPC activity leaves native wins, scores and restarts intact. |
| Extended CS | Game DLL with individually approved interactions | Each accepted NPC interaction produces one native outcome. Unsupported interactions fall back to assistance. |
| Custom wave | Pawn owns wave rules. Native round control needs a verified adapter. | Empty opposition and surviving NPCs do not cause an unintended native restart during the required interval. |

Run empty team, team elimination, last survivor disconnect, timeout, objective completion, forced restart and several waves per round. Record native and scripted outcomes separately. If the host cannot support the requested custom round authority, withhold that mode. Permit only compatible wave scenarios within native rules. Never occupy a player slot to keep a round alive.

## Admission and release

Require the [concentrated room trial](../runtime/resource-admission.md#concentrated-room-trial) and [transaction trials](../runtime/runtime-transactions.md) alongside damage, collision and presentation evidence. Package a matrix of feature, supported actors, prerequisites, allowed workload, fallback, fixture and build. Repeat with optional extensions absent. A failed baseline operation blocks the corresponding baseline claim. Unknown builds begin with unverified host-dependent features disabled.

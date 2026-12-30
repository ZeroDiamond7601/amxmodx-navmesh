# Engine integration and compatibility

[Phase 0 experiments](../npc/phases/00-feasibility.md) · [Module lifecycle](layered-architecture.md#lifecycle-and-frame-ownership) · [Ownership](system-ownership.md)

Target one Metamod-enabled AMXX module. Treat ReHLDS with ReGameDLL as the proposed first development combination. Verify the available server builds before making either extension mandatory. Keep portable BSP and NAV services independent of the server SDK.

## Adapter acceptance

Complete the [hook and capability record](host-capabilities.md) for every enabled adapter. Capture ordered commands, sampling time, pre/post results, original outcome and current owner. Distinguish native rounds from scripted waves. Use [geometry conventions](../navigation/geometry-conventions.md) when returning poses and transformed brush contacts.

Before binding a permanent consumer prove individual retirement. Hold scoped delivery back on unverified hosts. Compare concentrated and dispersed clients before publishing [capacity](../runtime/resource-admission.md).

## Host matrix

For each row record Windows x86 and Linux i386 results separately, with the exact engine, game DLL, Metamod variant, AMXX version, SDK revision, optional APIs and load order.

| Engine and game DLL | Probe |
| --- | --- |
| HLDS and original game DLL | Base hook, collision, damage and game-mode support through available interfaces. |
| ReHLDS and original game DLL | Compare engine features with extension APIs enabled and unavailable. |
| ReHLDS and ReGameDLL | Verify optional engine and game-rule callbacks individually and together. |

For each operation record observed callback, timing, authoritative writer, required adapter, fallback and fixture. A missing optional hook disables its dependent behavior. An absent automatic frame handler blocks live NPC simulation. Distinguish missing SDK headers from unsupported runtime features. The current [module configuration](../../src/moduleconfig.h) and [SDK include chain](../../sdk/hlsdk/dlls/extdll.h#L49) need a compile probe.

## Adapter responsibilities

- Module glue handles attach and detach, forward registration, version negotiation and the actual Metamod hook tables. Both host entry paths share a runtime guard. Close admissions and join workers before unloading executable code.
- World access resolves map identity, live model transforms, entity lifetimes, capacity, precache windows and activation. Use the same lookup for NPCs, obstacle tracking and player observation.
- Motion access reads movement variables and resolves live hull sweeps, support, base velocity, contacts and relinking. Keep one owner per movement mode. Never use a non-client edict as an index into player arrays.
- Combat access maps attack, damage, armor, death and cancellation events into one transaction. Probe supported HamSandwich and ReAPI combinations, including hook order and plugin changes.
- Presentation handles sequence playback, attachments, sound and entity transmission. Test baseline client visibility before experimenting with packing filters. Capture player observations once and keep raw SDK state on the server thread.

## Entity selection experiment

Begin with info_target and ordinary entity control. Compare available collision configurations against the same movement course. If required operations fail, investigate a verified monster-compatible entity or optional game DLL adapter. For each candidate record spawn behavior, private-data ownership, player blocking, standing on actors, triggers, bullet groups, animation, damage callbacks, networking, round cleanup and edict cost. Select the least dependent passing option per supported build. Preserve the full-slot test throughout.

## Collision filter contract

Every query specifies world revision, start and end, origin convention, hull, purpose, categories, exclusions and confidence requirement. Centralize the mapping to supported engine trace flags. Where a single trace cannot express the filter, combine validated queries or return unavailable.

| Purpose | Required distinctions |
| --- | --- |
| Placement | World and brushes, players, NPCs, occupancy, support and headroom. Ignore only the verified body being placed. |
| Movement | Physical solids, player and monster clip rules, moving supports and separate trigger contacts. |
| Vision | Eye and body samples, observer exclusion, intervening actors, transparent surfaces and mode effects. |
| Combat | Actual nearest contact, victim identity, hit group, breakable state and supported historical scope. |
| Learning | Live state observed at sample time, movement cause and missing or ambiguous evidence. |

Report invalid, unavailable, clear, hit, start-solid and all-solid outcomes with trace fraction and provenance. Establish purpose-specific tolerances on known contacts. Test rotated brushes, steep slopes, grazing corners, deep solids, moving doors, water transitions and a trigger overlapping a valid floor.

## Exit evidence

Retain one startup and teardown timeline per host, one supported entity configuration, one frame owner and observed capability flags. Repeat with the demo absent and with two plugins polling. Verify a lost optional dependency leaves independent navigation usable. Report unsupported combinations in [Phase 10](../npc/phases/10-compatibility-release.md).

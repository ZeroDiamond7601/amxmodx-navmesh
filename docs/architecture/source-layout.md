# Source layout and dependency rules

[Documentation](../README.md) · [Layered architecture](layered-architecture.md) · [Delivery sequence](../implementation-sequence.md)

## Current checkout

| Location | Current role |
| --- | --- |
| [src/core/io](../../src/core/io) | Portable source selection, fingerprints and optional derived cache |
| [src/integration/engine](../../src/integration/engine) and [tests](../../tests) | Stage 0 engine trials and isolated regression tests |
| [src/amxx](../../src/amxx) and [moduleconfig.h](../../src/moduleconfig.h) | AMXX lifecycle, native handlers, forwards and module identity |
| [src/bsp](../../src/bsp), [src/nav](../../src/nav) and [src/math](../../src/math) | BSP queries, navigation, async pathfinding and math |
| [scripting](../../scripting) | Pawn include and example plugin |
| [sdk](../../sdk) | Bundled dependencies with their own interfaces and notices |
| [scripts](../../scripts) and [workflows](../../.github/workflows) | Signing and automation |
| [CMake](../../CMakeLists.txt) and [Makefile](../../Makefile) | Build inputs and targets |

## Target structure

These are proposed locations for future work. Create directories when they receive an implementation. Keep existing paths until a scoped migration updates all dependent builds, includes and references.

```text
src/
  moduleconfig.h
  integration/
    metamod/                  hook registration, dispatch and results
    amxx/
      natives/                validated Pawn inputs and output conversion
      forwards/               subscriptions and safe result delivery
    engine/                   entities, traces, game DLL and host capabilities
  runtime/
    lifecycle/                identities, map, round and wave lifetimes
    scheduling/               clocks, budgets, queues and worker admission
    memory/                   snapshot accounting and retained storage
    configuration/            settings, profiles and revision publication
    diagnostics/              metrics and replay events
  core/
    math/  geometry/  containers/  io/
  bsp/
    loading/  collision/  visibility/  entities/  surfaces/
  nav/
    loading/  mesh/  spatial/  pathfinding/  traversal/
    obstacles/  generation/  editing/  tactical/
  npc/
    entities/  profiles/  movement/  perception/  intelligence/
    combat/  weapons/  animation/  abilities/  coordination/
  learning/
    observation/  aggregation/  evaluation/  policies/  persistence/
```

| Proposed supporting paths | Purpose |
| --- | --- |
| `scripting/include/`, `examples/`, `tests/`, `gamemodes/` under scripting | Stable Pawn contracts, examples, test plugins and optional game rules |
| `tests/unit/`, `integration/`, `fixtures/`, `replay/`, `regression/`, `benchmarks/` under tests | Separate portable checks from host trials, controlled inputs and performance evidence |
| `tools/nav/`, `tools/validation/`, `tools/diagnostics/` | Offline authoring, verification and inspection |
| `configs/` | Operator settings and gameplay profiles |

## Dependencies

- **Core** holds reusable primitives. It has no dependency on host, scheduling or game logic. Runtime owns mutable lifetimes and scheduling.
- **BSP and NAV** consume portable inputs and explicit query contexts. NAV can query BSP geometry. Neither requires NPC simulation, Pawn or a live server to test a static fixture.
- **NPC** uses navigation queries and receives observations through defined interfaces. Emit commands and contact requests through the engine adapter. Keep client slots independent of NPC identities.
- **Learning** consumes permitted observations and publishes approved policy snapshots. Consumers own action legality. Collection can run without NPCs.
- **Integration** joins these services in one Metamod-enabled AMXX module. The Metamod side observes the host, engine adapters isolate live operations and AMXX exposes one Pawn interface. Scripts own mode policy.

For example, a Pawn route request enters through AMXX, obtains a world snapshot through the runtime and runs a portable NAV query. A worker may return a candidate. The main thread rechecks the owner and world before delivering it. No worker needs a Pawn or entity pointer.

## Migration checklist

1. Identify the owning milestone and map each current file to its responsibility. Keep unrelated renames separate.
2. Update source lists, include paths, platform builds, script compilation and packaging together. Preserve public library names and Pawn behavior unless the compatibility plan says otherwise.
3. Compare the affected portable and host fixtures before and after. Check old plugin loading for binding changes.
4. Update source links and line references, then record evidence in the [tracker](../implementation-status.md). Keep vendor changes isolated and document their origin.

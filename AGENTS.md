# Working on NavMesh Core

This repository contains a C++17 AMX Mod X navigation module and Pawn bindings for GoldSrc. The reviewed plans extend it to one Metamod-enabled AMXX module with independent navigation, slot-free NPCs and optional player learning. The plans describe future work. Check the source and [tracker](docs/implementation-status.md) for current behavior.

## Before editing

1. Read the [project README](README.md), [documentation index](docs/README.md) and [delivery sequence](docs/implementation-sequence.md).
2. Locate the relevant milestone in the [tracker](docs/implementation-status.md). Read its phase plan, exit check and linked contracts. Stage 0 begins with NPC 0 and N1 together.
3. Inspect the affected code, [ownership](docs/architecture/system-ownership.md) and [source layout](docs/architecture/source-layout.md). Preserve unrelated working-tree changes. Keep documentation-only requests confined to documentation.

## Implementation conventions

- Follow local C++17 formatting, ownership and error-handling conventions. Keep the Windows x86 and Linux i386 module targets compatible. Check integer narrowing, file sizes, indices and allocation limits on 32-bit targets.
- Keep portable BSP, NAV and learning code independent of AMXX and game headers. Use adapters for host operations and a single owner for each lifecycle, clock and gameplay effect. Create proposed folders only when needed.
- Keep engine calls, entity mutation, live traces, Pawn natives and forward delivery on the main thread. Workers consume immutable data. Revalidate generations, cancellation and policy authorization before use. Release locks before invoking external code.
- Preserve every player slot. Validate entity lifetime and serials, including callback reentry and index reuse. Follow [transaction rules](docs/runtime/runtime-transactions.md) for spawn, damage, claims, replacement and teardown.
- Keep Pawn declarations, native registrations, handlers and example consumers in sync. Preserve existing tags, default arguments, buffer contracts and handle semantics. Document breaking changes and migration.
- Bound main-thread work, queue growth, retained snapshots and entity use. Measure worst service delay and client delivery as well as average frame time. Follow [admission rules](docs/runtime/resource-admission.md) for committed effects.
- Keep learning and sharing off by default. Protect [information boundaries](docs/runtime/information-boundaries.md). Never persist player identifiers or raw player histories in learning data. Use synthetic or controlled fixtures and verify [withdrawal](docs/learning/evaluation.md).
- Keep project changes outside the bundled SDK where possible. For a necessary vendor change, isolate the diff and record its origin, compatibility impact and reason.

## Verification and handoff

Reuse the [Stage 0 runner](docs/testing/stage-0-automation.md) for loader and host changes. Start with the affected CTest cases using `py scripts/test_stage0.py --case <regex>` and inspect the saved logs before repeating a run. Use `py scripts/check_docs.py` for documentation and tracker changes. Keep live server trials in a marked disposable lab.

Use the [build instructions](README.md#building-from-source), [contributor workflow](CONTRIBUTING.md) and [test strategy](docs/testing/testing-replay.md). Run checks appropriate to the change. Report platform, commands, outcomes and untested host assumptions. Keep live integration evidence separate from portable test results.

Update affected plans and the tracker together when milestone state changes. Mark a milestone Verified only with its required evidence. Keep the public README accurate for installed functionality and record user-visible changes under [Unreleased](CHANGELOG.md#unreleased). For documentation moves verify file paths, heading anchors, source line ranges and tracker coverage. Follow the [release gates](docs/npc/phases/10-compatibility-release.md) before claiming packaged support.

# Contributing to NavMesh Core

[Build and install](README.md) · [Documentation](docs/README.md) · [Milestones](docs/implementation-status.md) · [Agent instructions](AGENTS.md)

## Choose a change

Use the [issue chooser](https://github.com/ZeroDiamond7601/amxmodx-navmesh/issues/new/choose) for bugs, map-specific failures and feature proposals. For a route problem, include the requested goal and the last returned point. A small synthetic case helps others reproduce the issue without a copy of your server.

Start with a reproducible problem or one milestone from the [delivery sequence](docs/implementation-sequence.md). Describe the expected result, current result, affected platform and smallest useful fixture. For design proposals, identify the owner, fallback and acceptance test. Separate mechanical moves from behavior changes when practical.

## Development

- Match surrounding C++17 and Pawn style. Keep host dependencies at integration boundaries and check sizes on 32-bit builds. Use the [layout guide](docs/architecture/source-layout.md) for new files.
- For a Pawn change, compare the [include](scripting/include/navmesh.inc), [bindings](src/amxx) and [demo](scripting/navmesh_test.sma). Document compatibility and invalid-input behavior.
- Prefer synthetic or independently distributable fixtures. Keep proprietary maps, private server logs, credentials and identifiable player data out of submissions.
- Explain dependency changes separately and preserve license notices. Keep SDK edits small and traceable.

## Evidence to include

| Change | Suggested checks |
| --- | --- |
| Documentation | Check relative links from the containing file, heading fragments and source line ranges. Verify the index, tracker and milestone totals after renames. |
| BSP or NAV | Build the affected target using the [CMake instructions](README.md#building-from-source). Supply a small expected-result case and regression for the old failure. |
| Module or Pawn | Compile the affected module and plugin. Record host versions, loading, map change, callback ordering and teardown on available targets. |
| Performance | Compare identical baseline and candidate workloads, settings and populations. Include frame percentiles, peak memory, worst wait and test limitations. |
| Learning or NPC behavior | Use controlled replay, paired hidden-information trials and a deterministic fallback. Include rollback and cleanup where relevant. |

The [test plan](docs/testing/testing-replay.md) describes the intended suite. List the checks actually run, failures and unavailable environments. A planned fixture alone does not establish support.

## Submit for review

Use the [pull request template](.github/PULL_REQUEST_TEMPLATE.md). For documentation-only changes, include the links and examples you checked. Leave unrelated platform checks out of the report.

1. Summarize scope, behavior, assumptions, risks and rollback. Link the relevant milestone or issue.
2. Review the diff for unrelated changes and generated artifacts. Include commands and evidence for supported platforms.
3. Update affected user instructions, design references, milestone status and [changelog](CHANGELOG.md) where applicable. Explain any upgrade steps.
4. Flag changes to handles, data formats, host authority or performance limits for explicit review. Keep release claims within the [verified matrix](docs/navigation/phases/n12-release-verification.md).

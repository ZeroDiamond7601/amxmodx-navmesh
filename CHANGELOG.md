# Changelog

This log begins with the documentation reorganization. Earlier release artifacts are listed on [GitHub Releases](https://github.com/ZeroDiamond7601/amxmodx-navmesh/releases).

## Unreleased

### Repository

- Added [GitHub issue forms](.github/ISSUE_TEMPLATE) for bugs, map and route failures, and proposals, plus a [pull request checklist](.github/PULL_REQUEST_TEMPLATE.md).
- Updated the [project page](README.md) with build and release badges, a route walkthrough and links to the community forms.
- Expanded Git ignore rules for local builds, Pawn binaries, release staging and private server data.
- Added a [GitHub repository plan](docs/github-repository.md) covering the project page, issues, review and releases.

### Documentation

- Organized architecture, runtime, navigation, NPC, learning and testing plans under a [documentation index](docs/README.md).
- Added a [milestone tracker](docs/implementation-status.md) for 23 phases and 186 planned milestones, including the six additional host feasibility experiments.
- Documented the [proposed source layout](docs/architecture/source-layout.md), [contributor workflow](CONTRIBUTING.md) and [agent guidance](AGENTS.md).
- Updated the [project README](README.md) to distinguish current module behavior from planned NPC and learning features.

### Module and tests

- Stage NAV v4/v5 records, references, spatial indexing and ladders before publication. Added paired loading, generation and status queries, a deferred reload request and an opt-in disposable cache.
- Corrected float transport in path callbacks. Path destruction during a completion waits until all listeners return.
- Added a [repeatable test runner](docs/testing/stage-0-automation.md) for synthetic fixtures, local assets and isolated Windows HLDS trials. Added two-wave cleanup, paused listener, strict rejection and uncached trials. The combined probe reports async timing at map teardown. Empty cache diagnostics now display `off`.

- Validate BSP structure before publishing map data. Rejected BSP replacements preserve existing geometry and path handles. Added malformed file tests and a simulated studio model precache trial.
- Unified map selection and recorded BSP and NAV source fingerprints. Missing files preserve loaded data and path handles. Explicit filenames no longer fall back. Cross-directory pairing now requires opt-in, and files above 128 MiB are rejected.
- Clear stale world data when plugins unload and invalidate handles on BSP replacement. Added a simulated full-server entity lifecycle test.

- Added an opt-in combined Metamod/AMXX [host probe](docs/testing/stage-0-baseline.md) and CTest coverage for synthetic BSP v30 and NAV v4/v5 maps.
- Deliver valid forward ID zero, synchronize worker shutdown and stop dispatching retired path results when a callback reloads navigation. Pawn signatures are unchanged.

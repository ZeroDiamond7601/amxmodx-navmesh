# GitHub repository plan

[Documentation](README.md) · [Source layout](architecture/source-layout.md) · [Delivery order](implementation-sequence.md) · [Contributor guide](../CONTRIBUTING.md)

The [project README](../README.md), [issue chooser configuration](../.github/ISSUE_TEMPLATE/config.yml) and [pull request template](../.github/PULL_REQUEST_TEMPLATE.md) define the repository presentation and contribution paths. The About text, topics, labels, board and publication checks below remain proposals for [ZeroDiamond7601/amxmodx-navmesh](https://github.com/ZeroDiamond7601/amxmodx-navmesh).

## What visitors see

Keep the repository name and use **NavMesh Core** as the display title. Lead with a route a Pawn plugin can request today. Give server operators a direct download path and contributors a separate path into the plans.

| Element | Content and follow-up |
| --- | --- |
| About | GoldSrc BSP queries and NAV pathfinding for Counter-Strike 1.6 and Condition Zero, exposed to Pawn through AMX Mod X. |
| Topics | `goldsrc`, `counter-strike-16`, `condition-zero`, `amxmodx`, `pawn`, `cpp17`, `navmesh`, `pathfinding` |
| README header | Project title, one-sentence purpose, CI status, latest release and GPL-3.0 license. Keep badge claims tied to actual results. |
| First links | [Download](https://github.com/ZeroDiamond7601/amxmodx-navmesh/releases) · [Install](../README.md#installation) · [Pawn API](../scripting/include/navmesh.inc) · [Demo](../scripting/navmesh_test.sma) · [Roadmap](implementation-sequence.md) |
| First visual | The README illustrates a partial route. When a redistributable test map and genuine capture are available, add the start, requested goal, actual endpoint, command and build to the caption. |
| Status | Separate current BSP and NAV support from planned slot-free NPCs, runtime obstacles and optional player learning. Link to the [milestone tracker](implementation-status.md). |

Keep the first screen useful without artwork. Add a horde demonstration only after the corresponding live-server trial passes. Include the tested population, map, server build and client count with any performance example.

## Repository layout

| Location | What belongs there |
| --- | --- |
| Root | README, license, changelog, contribution and agent guidance, build entry points and Git configuration |
| [docs/](README.md) | Architecture, phase plans, evidence requirements and tracker |
| [src/](../src) and [sdk/](../sdk) | Project code and separately maintained SDK dependencies |
| [scripting/](../scripting) | Public Pawn include and examples that users can compile |
| [scripts/](../scripts) and [.github/](../.github) | Maintenance scripts, automation, issue forms and pull request guidance |
| Releases | Versioned binaries, compiled demo, headers, installation notes, compatibility report and checksums |

Introduce future tests, tools and configuration directories when they contain useful work. Keep private server trees, local maps, observations, build products and release staging out of Git. Use [the ignore rules](../.gitignore) and review staged content before publishing. Ignore rules cannot remove tracked files or filter a release archive.

## Issues and pull requests

The [issue chooser](../.github/ISSUE_TEMPLATE/config.yml) offers three forms, links to installation help and documentation, and permits blank reports. The forms work without custom labels or assignees. After merging to the default branch, preview each form and the pull request body without submitting a test issue.

| Form | Ask for |
| --- | --- |
| [Bug report](../.github/ISSUE_TEMPLATE/01-bug-report.yml) | Module, AMXX and host versions, platform, smallest reproducible steps, expected and observed results, sanitized output |
| [Map or route failure](../.github/ISSUE_TEMPLATE/02-map-route.yml) | Map revision, start and goal, hull, direction, actual endpoint, static or live conditions and a redistributable fixture where available |
| [Feature proposal](../.github/ISSUE_TEMPLATE/03-feature-proposal.yml) | User problem, affected phase, acceptance case, compatibility impact and fallback |
| [Pull request](../.github/PULL_REQUEST_TEMPLATE.md) | Linked issue and milestone ID, scope, test commands, platform results, limitations and rollback notes |

Use a small label set. Start with `area:bsp`, `area:nav`, `area:npc`, `area:runtime`, `area:pawn`, `area:learning`, `area:docs` and `area:build`. Add a type such as `bug`, `enhancement` or `experiment` and a blocker only when useful. Keep private data, credentials and proprietary assets out of reports.

Use the [tracker](implementation-status.md) for all 186 acceptance milestones. Open issues for active work, defects or decisions. A project board can show **Ready → In progress → Review → Done** with blocked work flagged separately. Closing a PR does not by itself verify a milestone.

## First work queue

| Issue title | Evidence to attach |
| --- | --- |
| [0.1] Record combined module startup and frame ownership | One runtime identity, ordered hook trace and teardown results on each tested host |
| [N1.1] Capture BSP and NAV loading baselines | Reproducible map inputs, fingerprints and expected success and failure cases |
| [N12.1 / 10.1] Define the candidate evidence record | Platform, dependency versions, test scope, artifact identity and unresolved checks |

Start the [Phase 0](npc/phases/00-feasibility.md) and [N1](navigation/phases/n01-loading-validation.md) cases together. Use the first playable melee wave as an integration goal. Keep the public release scope limited to verified capabilities.

## Branches and releases

1. Keep `main` as the integration branch. Use short-lived branches such as `nav/n01-loading-fixtures` and `npc/00-hook-audit`. Review changes through focused pull requests.
2. Propose required Linux i386, Windows x86 and Pawn build checks after confirming the [workflow](../.github/workflows/build.yml) passes on the baseline. Add a documentation check for links and tracker coverage separately.
3. Prepare [Unreleased](../CHANGELOG.md#unreleased) notes, verify version consistency and test the exact archive on clean installs. Follow [N12](navigation/phases/n12-release-verification.md) and the applicable [NPC release checks](npc/phases/10-compatibility-release.md).
4. The current workflow can publish on matching tags. Before adopting a candidate-tag process, separate candidate builds from publication and ensure the released archive matches the tested one. Until then, reserve matching tags for intentional releases.
5. Include the license and standalone installation notes in the package. The current workflow copies the root README without the complete documentation tree. Link packaged instructions to the matching tagged documentation. Publish checksums, migration steps, known limitations and rollback instructions.

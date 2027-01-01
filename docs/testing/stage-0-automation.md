# Stage 0 automated checks

[Tracker](../implementation-status.md) · [Early baseline](stage-0-baseline.md) · [Runner](../../scripts/test_stage0.py) · [Host results](stage-0-results.md)

## Pick the smallest relevant run

From the checkout, use Python 3.10 or newer, CMake 3.20 or newer and a C++17 toolchain. Windows uses Visual Studio Win32 and can use its bundled CMake. On Linux use python3 and install the i386 multilib dependencies for the module. Core tests can run without multilib.

| Change | Command |
| --- | --- |
| Documentation or tracker | `py scripts/check_docs.py` |
| One parser | `py scripts/test_stage0.py --suite core --case n1.nav_validation` |
| Either loader, pairing or cache | `py scripts/test_stage0.py --case "n1\.|phase0.host_probe"` |
| Entry points, lifecycle or delivery | `py scripts/test_stage0.py --case phase0.host_probe --repeat 20` |
| Model or entity trials | `py scripts/test_stage0.py --case phase0` |
| Normal development | `py scripts/test_stage0.py` |
| Before handoff or after a build change | `py scripts/test_stage0.py --suite all --repeat 5` |

The runner checks documentation, incrementally builds the requested suite and runs CTest. A filter matching no tests fails. The core and default builds run five cases each. The host build adds three SDK tests. The DLL harness loads the actual build in its own process. The host callbacks in that harness are simulated. No game files, network downloads, server or account are required for these checks.

Read the failing log under `build-stage0-logs/` first. The runner keeps build, CTest, asset, compiler and server logs separate. Successful server runs also write per-mode JSON and a summary for the most recent invocation. Keep these local. They may contain absolute paths. Report command, platform, commit or local changes, and first discrepancy. Avoid rerunning unrelated game trials after a documentation edit.

## Optional local assets

```powershell
py scripts/test_stage0.py --assets "C:\Program Files (x86)\Steam\steamapps\common\Half-Life\cstrike"
```

Supply a read-only game directory. The default map list is cs_assault, cs_italy, cs_office, de_aztec, de_dust, de_dust2, de_inferno, de_nuke and de_train. Override with `--maps de_dust2,cs_assault`. Both extensions must exist. Host tests also inspect hostage.mdl and player/gign/gign.mdl. Assets stay outside Git.

## Isolated Windows HLDS lab

Use a **disposable copy** outside Steam and the checkout. The runner overwrites the lab module, test plugins, includes, server.cfg, valve.rc, modules.ini, plugins.ini and rotation test configs. It requires a marker and refuses Steam installations. Use independent regular files. Avoid links and shared game directories.

1. Use a dedicated HLDS root containing hlds.exe, Windows engine dependencies, valve resources, cstrike game DLL and resources, de_dust2 and de_dust BSP/NAV files, standard models and sounds. Keep other plugins and private configuration out of the lab.
2. In the lab only, configure cstrike/liblist.gam to load addons/metamod/metamod.dll. Configure Metamod plugins.ini to load `win32 addons/amxmodx/dlls/amxmodx_mm.dll`. Install the AMXX base and Counter-Strike packages including the Windows Pawn compiler. The lab needs a valid Steam runtime. The optional Steam path extends the child process DLL search path.
3. In that disposable root create the file `.navmesh-lab` containing exactly `NavMesh Core isolated test copy v1`. Never mark an installed game or public server. The existing local test copy uses the path below.
4. Run one mode first. Use the full set after changing hook ownership or loader publication.

```powershell
$lab = Join-Path $env:TEMP "navmesh-stage0-e8c4451"
$steam = "C:\Program Files (x86)\Steam"
py scripts/test_stage0.py --lab $lab --steam $steam --modes 2
py scripts/test_stage0.py --suite all --lab $lab --steam $steam --modes "game,manual,bare,0,reverse,1,2,3,4,5,6,7,8,listener,strict,uncached,round,rotate,duplicate,before,after"
```

HLDS runs hidden with TCP/IP disabled, master listing disabled and four empty slots. The runner checks the startup log, sets a timeout, and exits on a failed assertion. It compiles the unchanged demo, the [test-only consumer](../../tests/integration/stage0.sma) and a [second listener](../../tests/integration/stage0_listener.sma). The consumer exposes server console commands `nav_stage0_status`, `nav_stage0_run` and `nav_stage0_poll`. Keep both test plugins out of the demo package.

| Mode | What it checks |
| --- | --- |
| game | Direct game DLL with AMXX absent, process memory baseline |
| manual | Default AMXX module and explicit polling |
| bare | Combined module loaded without Pawn plugins |
| 0, reverse | Demo and test listener in opposite orders, pinned path, deferred reload |
| 1 | Stationary non-client body |
| 2, 3 | Engine step motion and controller-owned swept motion |
| 4, 5 | Four nearby or dispersed bodies and one controlled contact |
| 6 | Player model, attachment sample, attack restart and death sequence |
| 7 | Observation hooks enabled without bodies |
| 8 | Two waves, distinct entity identities and baseline restored after each |
| listener | Retire 32 pending tasks, pause a plugin during delivery, resume for 32 tasks and check path lifetime |
| strict | Deny an unapproved pair before publication |
| uncached | Disable cache reuse and check path and generation |
| round | Native restart request and round log |
| rotate | Two map lifetimes in one server process |
| before, after | Independent Metamod observer runs on either side of the combined module |
| duplicate | Intentionally invalid double registration must disable the dependent frame pump |

**Register NavMesh once through AMXX modules.ini.** Metamod loads AMXX. AMXX then registers the combined module with Metamod. Listing the same DLL in both configuration files causes the second attach to fail. The neighboring-plugin tests temporarily replace the lab Metamod plugins.ini and restore its single AMXX entry. The observer DLL is a test artifact only.

For focused replay use `--modes listener,strict,uncached,8`. Read the first listener count immediately after unpausing in the same command frame. A paused plugin cannot run its reporting command. Expect 1 then 33. The combined probe logs independent maxima in milliseconds for delivered jobs. Queue time ends at dequeue, worker time includes waiting to publish, delivery time ends just before dispatch and total time starts at submission. These maxima may come from different jobs. Depth samples the request queue at submission. Canceled work is excluded.

The live body probes require the experimental build and a nonzero `navmesh_trial` local info setting. Mode 7 counts commands and post-movement calls only. No learning store is enabled. The runner sets these values in the test child process. Never enable scripted movement on a public server. For observer work use a separate controlled session, following the [Phase 0 matrix](../npc/phases/00-feasibility.md#evidence-and-test-matrix).

## Load policy and diagnostics

- `bsp_load_map` and `nav_load` remain separate transactions. `nav_load_pair(name)` stages both and emits one success forward. A standalone change to another map drops the previous partner. Missing or malformed replacements and conflicting same-map sizes preserve the old generation, paths and callbacks. Engine deactivation retires the old world unconditionally.
- The [selection rules](stage-0-baseline.md#n12-map-selection-and-identity) control directory choice. A matching nonzero size permits provisional combination. Zero metadata allows isolated component use. A known mismatch rejects the pair. Use `nav_pair_status()` for 0 standalone, 1 unverified, 2 compatible or 3 operator-approved. No status alone authorizes NPC placement.
- `nav_map_status(text, charsmax(text))` reports last attempt, active files, format versions, sizes, pairing, generation, trailing bytes and cache results. Use `nav_map_generation()` for invalidation. An attempt error may coexist with a healthy active pair.
- For an operator-reviewed local pair, `navmesh_approved_pair` takes the exact `name/BSP-fingerprint/NAV-fingerprint` binding. Require evidence from the [certification procedure](../navigation/certification.md#bootstrap-an-authored-map) before setting it. `navmesh_strict 1` rejects unapproved combinations. The review token is an operator assertion and supplies no cryptographic authentication. The synthetic acceptance case grants no production authority.
- `navmesh_cache 1` enables disposable NAV sections under the game root at `addons/amxmodx/data/navmesh-cache`. Default off. Corruption triggers reconstruction from primary data. Cache availability never elevates pair status.
- During a forward, synchronous load, unload and clear return failure. A listener can call `nav_request_reload()` once during successful path delivery. It runs after all listeners return. Destruction of that path is deferred through the broadcast. Legacy forwards are shared. Scoped ownership still requires retirement tests.

## Evidence discipline

Keep automated checks, actual engine logs and human observations separate. Update the [tracker](../implementation-status.md) and its totals only for the covered scope. Passing CTest cannot verify human visibility, a full roster, network delivery or Linux HLDS. Keep missing trials open even if every local check passes.

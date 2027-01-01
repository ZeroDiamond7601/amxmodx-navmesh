"""Incremental Stage 0 checks. No game files needed for the default suite."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import time

ROOT = Path(__file__).resolve().parents[1]
WINDOWS = os.name == "nt"
LAB_MARKER = "NavMesh Core isolated test copy v1"


def run(label, args, cwd=ROOT, timeout=180, env=None):
    path = logs / (label + ".log")
    started = time.monotonic()
    with path.open("wb") as stream:
        with subprocess.Popen(args, cwd=cwd, stdout=stream, stderr=subprocess.STDOUT, env=env,
                              creationflags=subprocess.CREATE_NO_WINDOW if WINDOWS else 0) as proc:
            try:
                proc.wait(timeout=timeout)
            except BaseException:
                proc.kill()
                proc.wait()
                raise
            if WINDOWS and label.startswith("hlds-"):
                import ctypes as c
                counters = (c.c_size_t * 12)()
                if c.windll.psapi.GetProcessMemoryInfo(c.c_void_p(int(proc._handle)),
                                                       c.byref(counters), c.sizeof(counters)):
                    peak = counters[1 if c.sizeof(c.c_void_p) == 8 else 2]
                    stream.write(f"\n[runner] peak_working_set={peak}\n".encode())
    text = path.read_text(encoding="utf8", errors="replace")
    if proc.returncode:
        raise RuntimeError(f"{label} failed, see {path}\n" + "\n".join(text.splitlines()[-15:]))
    if not label.startswith("hlds-"):
        print(f"PASS {label} ({time.monotonic()-started:.1f}s)", flush=True)
    return text


def build(suite):
    directory = ROOT / ("build-" + suite)
    config = ["cmake", "-S", ROOT, "-B", directory, "-DBUILD_TESTING=ON",
              "-DBUILD_AMXX_MODULE=" + ("OFF" if suite == "core" else "ON"),
              "-DNAVMESH_HOST_PROBE=" + ("ON" if suite == "host" else "OFF")]
    config += ["-A", "Win32"] if WINDOWS else ["-DCMAKE_BUILD_TYPE=Release"]
    run(suite+"-configure", config)
    run(suite+"-build", ["cmake", "--build", directory, "--config", "Release", "--parallel", "4"])
    test = ["ctest", "--test-dir", directory, "-C", "Release", "--output-on-failure",
            "--no-tests=error", "--repeat", "until-fail:" + str(options.repeat)]
    if options.case:
        test += ["-R", options.case]
    result = run(suite+"-ctest", test)
    print(next(line for line in result.splitlines() if "tests passed" in line))
    return directory / "Release" if WINDOWS else directory


def check_assets(binary):
    game = options.assets.resolve()
    suffix = ".exe" if WINDOWS else ""
    for ext in ("bsp", "nav"):
        inputs = [game / "maps" / (name + "." + ext) for name in options.maps.split(",")]
        run("local-"+ext, [binary / (ext+"_validation"+suffix), *inputs])
    if options.suite in ("host", "all"):
        run("local-models", [binary / ("model_probe"+suffix), game / "models/hostage.mdl",
                             game / "models/player/gign/gign.mdl"])


def server(binary):
    lab = options.lab.resolve()
    cs = lab / "cstrike"
    am = cs / "addons/amxmodx"
    if not WINDOWS or (lab / ".navmesh-lab").read_text().strip() != LAB_MARKER:
        raise RuntimeError("Use an isolated Windows test copy with the lab marker")
    # Never operate on a Steam installation or a linked game directory.
    if any(part.lower() == "steamapps" for part in lab.parts):
        raise RuntimeError("Refusing to write to a Steam installation")
    for folder in [cs, lab/"valve", am, *(am / sub for sub in ("scripting", "scripting/include",
                                                              "modules", "plugins", "configs"))]:
        if not folder.resolve().is_relative_to(lab):
            raise RuntimeError(f"Linked directory outside lab: {folder}")
    scripts = am / "scripting"
    def stage(target, source=None, text=None):
        if target.is_symlink() or not target.resolve().is_relative_to(lab) or (
                target.exists() and target.stat().st_nlink != 1):
            raise RuntimeError(f"Expected private test file: {target}")
        if source:
            shutil.copyfile(source, target)
        else:
            target.write_text(text, encoding="ascii")
    stage(scripts / "include/navmesh.inc", ROOT / "scripting/include/navmesh.inc")
    for source in (ROOT / "scripting/navmesh_test.sma", ROOT / "tests/integration/stage0.sma",
                   ROOT / "tests/integration/stage0_listener.sma"):
        stage(scripts / source.name, source)
        result = run("compile-"+source.stem, [scripts / "amxxpc.exe", source.name], scripts)
        if "Done." not in result:
            raise RuntimeError("Pawn compilation did not finish")
        name = source.stem + ".amxx"
        stage(am / "plugins" / name, scripts / name)
    dll = binary / "navmesh_amxx.dll"
    stage(am / "modules" / dll.name, dll)
    stage(am / "configs/modules.ini", text="navmesh\n")
    stage(lab / "valve/valve.rc", text="stuffcmds\n")
    env = os.environ.copy()
    if options.steam:
        env["PATH"] += os.pathsep + str(options.steam.resolve())
    summary = {"dll_sha256": hashlib.sha256(dll.read_bytes()).hexdigest(), "runs": []}
    for mode in options.modes.split(","):
        if mode not in ("0", "1", "2", "3", "4", "5", "6", "7", "8", "strict", "uncached", "listener", "reverse", "rotate", "bare", "round", "game", "manual", "before", "after", "duplicate"):
            raise RuntimeError("Unknown server trial")
        plugins = "stage0.amxx\n"
        if mode == "0":
            plugins = "navmesh_test.amxx\n" + plugins
        if mode == "listener":
            plugins += "stage0_listener.amxx\n"
        if mode == "reverse":
            plugins += "navmesh_test.amxx\n"
        if mode in ("bare", "game"):
            plugins = ""
        stage(am / "configs/plugins.ini", text=plugins)
        waits = ("wait;"*15 + "\n") * 9
        command = "nav_stage0_run\n" if plugins else ""
        report = "nav_stage0_status\n" if plugins else ""
        stage(cs / "server.cfg", text="sv_lan 1\namxx plugins\n"+command+waits+report+"quit\n")
        if mode == "listener":
            stage(cs / "server.cfg", text="sv_lan 1\n"+command+waits+"nav_stage0_retire\n"+waits+
                  "nav_stage0_resume\nnav_stage0_count\n"+waits+"nav_stage0_count\n"+report+"quit\n")
        if mode == "8":
            stage(cs / "server.cfg", text="sv_lan 1\nlog on\n"+command+waits*2+report+"quit\n")
        number = mode if mode.isdigit() else "0"
        args = [lab/"hlds.exe", "-console", "-game", "cstrike", "-noip", "-nomaster", "-insecure",
                "+ip", "127.0.0.1", "+sv_lan", "1", "+maxplayers", "4", "+localinfo", "navmesh_trial",
                number, "+localinfo", "navmesh_cache", "1", "+map", "de_dust2"]
        if mode == "strict":
            args[args.index("+map"):args.index("+map")] = ["+localinfo", "navmesh_strict", "1"]
        if mode == "uncached":
            args[args.index("navmesh_cache") + 1] = "0"
        if mode in ("before", "after", "duplicate"):
            meta = cs / "addons/metamod"
            stage(meta / "stage0_observer.dll", binary / "stage0_observer.dll")
            probe = "win32 addons/amxmodx/modules/navmesh_amxx.dll\n"
            neighbor = "win32 addons/metamod/stage0_observer.dll\n"
            registration = {"before": neighbor, "after": "", "duplicate": neighbor+probe}
            stage(meta / "plugins.ini", text=registration[mode]+"win32 addons/amxmodx/dlls/amxmodx_mm.dll\n")
            if mode == "after":
                stage(am/"modules/stage0_observer_amxx.dll", binary/"stage0_observer.dll")
                stage(am/"configs/modules.ini", text="navmesh\nstage0_observer\n")
            if mode == "duplicate":
                stage(am / "configs/plugins.ini", text="")
                stage(cs / "server.cfg", text=waits+"quit\n")
        if mode == "game":
            args += ["-dll", "dlls/mp.dll"]
            stage(cs / "server.cfg", text="sv_lan 1\necho STAGE0_GAME\n"+waits+"quit\n")
        if mode == "manual":
            manual = ROOT / "build-default/Release/navmesh_amxx.dll"
            stage(am / "modules" / dll.name, manual)
            stage(cs / "server.cfg", text="sv_lan 1\nnav_stage0_run\n"+("wait;nav_stage0_poll;\n"*120)+report+"quit\n")
        if mode == "round":
            args[args.index("navmesh_trial") + 1] = "1"
            stage(cs / "server.cfg", text="sv_lan 1\nlog on\nnav_stage0_run\nsv_restartround 1\n"+waits*2+report+"quit\n")
        if mode == "rotate":
            # The lab only. The first server.cfg chains a second map via its load config.
            stage(cs / "server.cfg", text="sv_lan 1\n")
            stage(cs / "maps/de_dust2_load.cfg", text=waits + "changelevel de_dust\n")
            stage(cs / "maps/de_dust_load.cfg", text=waits + "quit\n")
        try:
            data = run("hlds-"+mode, args, lab, 25, env)
        finally:
            if mode == "after":
                stage(am/"configs/modules.ini", text="navmesh\n")
            if mode in ("before", "after", "duplicate"):
                stage(meta / "plugins.ini", text="win32 addons/amxmodx/dlls/amxmodx_mm.dll\n")
            if mode == "manual":
                stage(am / "modules" / dll.name, dll)
            if mode == "rotate":
                for name in ("de_dust", "de_dust2"):
                    stage(cs / ("maps/"+name+"_load.cfg"), text="")
        required = ["TCP/IP Disabled", "first-frame", "server-deactivate"]
        if mode == "duplicate":
            required = ["TCP/IP Disabled", "duplicate-meta-attach-rejected", "server-deactivate"]
            if data.count("] server-deactivate ") != 1 or "] first-frame " in data:
                raise RuntimeError("Duplicate configuration advanced the runtime")
        if mode == "round":
            required += ["Restart_Round_", "[stage0] native round reset"]
        if mode in ("game", "manual"):
            required = ["TCP/IP Disabled"]
            if "navmesh-probe" in data:
                raise RuntimeError(f"Combined hooks unexpectedly present in {mode}")
        if mode == "game":
            required += ["STAGE0_GAME"]
            if "AMX Mod X version" in data:
                raise RuntimeError("Game baseline loaded AMXX")
        if mode == "rotate":
            required += ["Mapchange to de_dust2", "Mapchange to de_dust "]
        elif mode == "strict":
            required += ["last=rejected strict pair requires approved inputs generation=0",
                         "events=0 completions=0 pair=0", "async delivered=0 "]
            if "[stage0] queued=" in data or "[stage0] broadcast=" in data:
                raise RuntimeError("Unapproved pair became active")
        elif plugins and mode != "duplicate":
            required += ["result=1 success=1 length=1.000 segments=2",
                         "completions=1 pair=2", "last=rejected NAV"]
            expected = {"0": 4, "reverse": 4, "listener": 3}.get(mode, 2)
            required += [f"last=ok generation={expected}"]
        if mode == "listener":
            required += ["[stage0] burst delivered=33"]
            if re.findall(r"\[listener\] count=(\d+)", data) != ["1", "33"]:
                raise RuntimeError("Unexpected paused or resumed delivery")
            timing = re.search(r"async delivered=34 depth=([1-9]\d*) max_ms queue=([\d.]+) worker=([\d.]+) delivery=([\d.]+) total=([\d.]+)", data)
            if not timing or int(timing[1]) > 32 or float(timing[5]) < max(map(float, timing.group(2, 3, 4))):
                raise RuntimeError("Missing or inconsistent async timing")
        if number in "1234568":
            required += ["charged=0", "placed=4 requested=4" if number in "45" else "placed=1 requested=1"]
        if mode == "6":
            required += ["attachment=0 xyz=", "presentation tick=68", "sounds=1"]
        if mode in ("4", "5"):
            required += ["contacts=1", "health=100.0->90.0"]
        missing = [item for item in required if item not in data]
        if mode == "8":
            counts = re.findall(r"placed=1 requested=1 baseline=(\d+)", data)
            restored = re.findall(r"after removal count=(\d+) charged=0", data)
            identities = re.findall(r"spawn index=(\d+) serial=(\d+)", data)
            if (len(counts) != 2 or counts != restored or len(set(counts)) != 1 or
                    len(set(identities)) != 2 or "Restart_Round_" in data or "[stage0] native round end" in data):
                missing.append("two independent waves without a round transition")
        if number in "1234568":
            baseline = re.search(r"baseline=(\d+)", data)
            final = re.search(r"after removal count=(\d+)", data)
            bodies = re.findall(r"spawn index=(\d+) serial=\d+ clients=(\d+)", data)
            if not baseline or not final or baseline[1] != final[1] or not bodies or any(
                    int(index) <= int(clients) for index, clients in bodies):
                missing.append("non-client indices and restored baseline")
        if mode == "uncached" and ("ids=hit" in data or "degrees=hit" in data or "cache=off" not in data):
            missing.append("disabled cache")
        if plugins and mode not in ("rotate", "duplicate", "strict"):
            if data.count("[stage0] result=") != 1 or data.count("[stage0] broadcast=") != expected:
                missing.append("exactly one completion and one broadcast per commit")
        if mode in ("before", "after"):
            neighbor = re.search(r"\[neighbor\] pre=(\d+) post=(\d+) suppressed=0", data)
            frames = re.search(r"server-deactivate .*?frames=(\d+)", data)
            if not neighbor or not frames or neighbor[1] != neighbor[2] or neighbor[2] != frames[1]:
                missing.append("equal frame counts without supercession")
            if (data.find("[neighbor] post") < data.find("] first-frame")) != (mode == "before"):
                missing.append("expected post-hook order")
        if mode == "rotate" and data.count("] server-deactivate ") != 2:
            missing.append("two map lifetimes")
        if missing or re.search(r"FATAL ERROR|Run time error|bad load|Host_Error|setting itself as failed", data, re.I):
            raise RuntimeError(f"HLDS {mode} acceptance failed {missing}, see {logs}/hlds-{mode}.log")
        markers = [line for line in data.splitlines() if line.startswith(("[runner]", "[trial] mode=", "[trial] after",
                    "[stage0] result=", "[trial] controlled contact", "[trial] async", "[listener]", "[stage0] burst"))]
        summary["runs"].append({"mode": mode, "observations": markers, "crc_warning": "CRC mismatch" in data})
        print("PASS hlds-" + mode + " " + " | ".join(markers), flush=True)
        (logs/("live-"+mode+".json")).write_text(json.dumps(summary["runs"][-1], indent=2))
        (logs/"live.json").write_text(json.dumps(summary, indent=2))


def main():
    if WINDOWS and not shutil.which("cmake"):
        tools = sorted(Path(os.environ["ProgramFiles"]).glob(
            "Microsoft Visual Studio/*/*/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe"))
        if tools:
            os.environ["PATH"] = str(tools[-1].parent) + os.pathsep + os.environ["PATH"]
    if options.lab and options.suite not in ("host", "all"):
        raise RuntimeError("--lab requires the host suite")
    run("docs", [sys.executable, ROOT/"scripts/check_docs.py"])
    for suite in (("core", "default", "host") if options.suite == "all" else [options.suite]):
        binary = build(suite)
    if options.assets:
        check_assets(binary)
    if options.lab:
        if "manual" in options.modes.split(",") and options.suite != "all":
            build("default")
        server(binary)
    print(f"Logs: {logs}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--suite", choices=("core", "default", "host", "all"), default="host")
    parser.add_argument("--repeat", type=int, default=1)
    parser.add_argument("--case", help="CTest regular expression")
    parser.add_argument("--assets", type=Path, help="read-only cstrike directory")
    parser.add_argument("--maps", default="cs_assault,cs_italy,cs_office,de_aztec,de_dust,de_dust2,de_inferno,de_nuke,de_train")
    parser.add_argument("--lab", type=Path, help="isolated Windows HLDS root")
    parser.add_argument("--steam", type=Path, help="Steam directory for runtime DLL discovery")
    parser.add_argument("--modes", default="0,2,4")
    options = parser.parse_args()
    if options.repeat < 1:
        parser.error("--repeat must be positive")
    logs = ROOT / "build-stage0-logs"
    logs.mkdir(exist_ok=True)
    try:
        main()
    except (OSError, RuntimeError, subprocess.TimeoutExpired) as exc:
        print(exc, file=sys.stderr)
        sys.exit(1)

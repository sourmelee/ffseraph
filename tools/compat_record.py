#!/usr/bin/env python3
"""Record what Final Fantasy Dimensions does in this build, and compare two records.

The gate for work that must not change the game (docs/MODULES.md): take a
record before, take one after, compare.

  python tools/compat_record.py record --build BUILD --data GAME_DATA --out before.json
  python tools/compat_record.py compare before.json after.json

A record holds, for one build on one machine:
  tests      every CTest test by name: passed, failed or not run
  render     tools/render_workload.cpp: pixel fingerprints and the best time of each workload
  opening    the opening smoke run of the SDL player: a hash of every file it writes, and its time
  saves      --check-native-save-data for every .ffsave given with --saves
  programs   size of each program, and its code, data and zeroed memory where `size` is installed

Nothing of the game's data goes into a record: names of tests, hashes, sizes and times only.
Compare fails when a test changed, a fingerprint or an opening file differs, a save
answers differently, or a time grew by more than the spread measured in the records
(at least --slower percent). Sizes are listed, and fail only above --larger percent.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import platform
import shutil
import statistics
import subprocess
import sys
import tempfile
import time
import xml.etree.ElementTree as ET
from pathlib import Path

PROGRAMS = ("ffseraph", "ffseraph_desktop", "ffseraph_narration", "ffseraph_preview", "ffseraph_walk", "libffseraph_desktop.so")
QUIET = {"SDL_VIDEODRIVER": "dummy", "SDL_AUDIODRIVER": "dummy"}


def run(command, timeout=None, env=None):
    return subprocess.run([str(c) for c in command], capture_output=True, text=True, timeout=timeout, env={**os.environ, **(env or {})})


def sha(path: Path) -> str:
    digest = hashlib.sha256()
    with open(path, "rb") as file:
        for block in iter(lambda: file.read(1 << 20), b""):
            digest.update(block)
    return digest.hexdigest()


def tests(build: Path, jobs: int, log) -> dict:
    with tempfile.TemporaryDirectory() as folder:
        report = Path(folder) / "tests.xml"
        started = time.monotonic()
        run(["ctest", "--test-dir", build, "-j", jobs, "--output-junit", report, "--timeout", 1800])
        log(f"tests: {time.monotonic() - started:.0f} s")
        if not report.is_file():
            raise SystemExit("ctest wrote no report: is this a configured build folder?")
        found = {}
        for case in ET.parse(report).getroot().iter("testcase"):
            status = case.get("status", "")
            found[case.get("name")] = "passed" if status == "run" else "failed" if status == "fail" else "not run"
    return dict(sorted(found.items()))


def render(build: Path, runs: int, log) -> dict:
    program = build / "seraph_render_workload"
    if run(["cmake", "--build", build, "--target", "seraph_render_workload"]).returncode or not program.is_file():
        log("render: the workload did not build")
        return {}
    times, prints = {}, {}
    for _ in range(runs):
        for line in run([program], timeout=600).stdout.splitlines()[1:]:
            name, _frames, each, fingerprint = line.split(",")
            times.setdefault(name, []).append(float(each))
            prints.setdefault(name, set()).add(fingerprint)
    return {name: {"fingerprint": sorted(prints[name]), "ms": min(values), "spread": round((statistics.median(values) - min(values)) / min(values), 4)}
            for name, values in sorted(times.items())}


def opening(build: Path, data: Path, runs: int, log) -> dict:
    program = build / "ffseraph_desktop"
    if not program.is_file() or not (data / "boot_data.dat").is_file():
        log("opening: no SDL player or no game data, left out")
        return {}
    times, files = [], None
    for _ in range(runs):
        with tempfile.TemporaryDirectory() as folder:
            out = Path(folder) / "smoke"
            started = time.monotonic()
            done = run([program, data, "--smoke", out, "--save-dir", Path(folder) / "saves"], timeout=900, env=QUIET)
            times.append(time.monotonic() - started)
            if done.returncode:
                log(f"opening: the smoke run ended with {done.returncode}")
                return {"failed": done.returncode}
            now = {str(p.relative_to(out)): sha(p) for p in sorted(out.rglob("*")) if p.is_file()} if out.is_dir() else {out.name: sha(out)} if out.is_file() else {}
            same = files is None or files == now
            files = now if files is None else {name: value for name, value in files.items() if now.get(name) == value}
            if not same:
                log("opening: two runs of the same build wrote different files; only the equal ones are compared")
    return {"files": files, "s": round(min(times), 3), "spread": round((statistics.median(times) - min(times)) / min(times), 4)}


def saves(build: Path, data: Path, folders, log) -> dict:
    program = build / "ffseraph_desktop"
    found = {}
    if not program.is_file():
        return found
    for folder in folders:
        for path in sorted(Path(folder).rglob("*.ffsave")):
            done = run([program, "--check-native-save-data", data, path], timeout=300, env=QUIET)
            found[sha(path)[:16]] = done.stdout.strip() if done.returncode == 0 else f"refused: {(done.stderr or done.stdout).strip().splitlines()[-1:]}"
    log(f"saves: {len(found)}")
    return found


def programs(build: Path) -> dict:
    found = {}
    for name in PROGRAMS:
        path = build / name
        if not path.is_file():
            continue
        entry = {"bytes": path.stat().st_size}
        if shutil.which("size"):
            parts = run(["size", path]).stdout.splitlines()[-1].split()
            if len(parts) >= 3 and parts[0].isdigit():
                entry.update(code=int(parts[0]), data=int(parts[1]), zeroed=int(parts[2]))
        found[name] = entry
    return found


def record(args) -> int:
    build, data = Path(args.build).resolve(), Path(args.data).resolve()
    source = Path(__file__).resolve().parent.parent
    log = lambda text: print(text, file=sys.stderr, flush=True)
    git = lambda *a: run(["git", "-C", source, *a]).stdout.strip()
    cache = (build / "CMakeCache.txt").read_text(errors="replace") if (build / "CMakeCache.txt").is_file() else ""
    result = {
        "format": "ffseraph.compat-record/1",
        "commit": git("rev-parse", "HEAD"), "changed_files": len(git("status", "--porcelain").splitlines()),
        "machine": f"{platform.system()} {platform.machine()}, {os.cpu_count()} cores",
        "compiler": next((line.split("=", 1)[1] for line in cache.splitlines() if line.startswith("CMAKE_CXX_COMPILER:")), ""),
        "build_type": next((line.split("=", 1)[1] for line in cache.splitlines() if line.startswith("CMAKE_BUILD_TYPE:")), ""),
        "game_data": sha(data / "boot_data.dat")[:16] if (data / "boot_data.dat").is_file() else None,
        "programs": programs(build),
        "render": render(build, args.runs, log),
        "opening": opening(build, data, min(args.runs, 3), log),
        "saves": saves(build, data, args.saves, log),
        "tests": {} if args.no_tests else tests(build, args.jobs, log),
    }
    Path(args.out).write_text(json.dumps(result, indent=1) + "\n", encoding="utf-8")
    count = lambda state: sum(1 for v in result["tests"].values() if v == state)
    print(f"{args.out}: {count('passed')} tests passed, {count('failed')} failed, {count('not run')} not run; "
          f"{len(result['render'])} render workloads; opening {'recorded' if result['opening'].get('files') else 'left out'}; {len(result['saves'])} saves")
    return 0


def compare(args) -> int:
    before, after = (json.loads(Path(p).read_text(encoding="utf-8")) for p in (args.before, args.after))
    wrong, notes = [], []
    for key in ("machine", "compiler", "build_type", "game_data"):
        if before.get(key) != after.get(key):
            wrong.append(f"{key} differs ({before.get(key)} / {after.get(key)}): records of different set-ups cannot be compared")
    for name in sorted(set(before["tests"]) | set(after["tests"])):
        a, b = before["tests"].get(name), after["tests"].get(name)
        if a is None:
            notes.append(f"new test {name}: {b}")
            if b == "failed":
                wrong.append(f"new test {name} fails")
        elif a != b:
            wrong.append(f"test {name}: {a} before, {b or 'gone'} after")
    slower = args.slower / 100
    for name, a in before["render"].items():
        b = after["render"].get(name)
        if b is None:
            wrong.append(f"render workload {name} is gone")
            continue
        if a["fingerprint"] != b["fingerprint"]:
            wrong.append(f"render workload {name}: other pixels")
        limit = max(slower, 2 * a["spread"], 2 * b["spread"])
        change = b["ms"] / a["ms"] - 1
        (wrong if change > limit else notes).append(f"render {name}: {a['ms']:.3f} ms before, {b['ms']:.3f} after ({change:+.1%}, limit {limit:.1%})")
    a, b = before["opening"], after["opening"]
    if a.get("files") and not b.get("files"):
        wrong.append("the opening was recorded before and not after")
    elif a.get("files"):
        other = sorted(name for name, value in a["files"].items() if b["files"].get(name) != value)
        if other:
            wrong.append(f"the opening writes {len(other)} other files: {', '.join(other[:5])}")
        limit = max(slower, 2 * a["spread"], 2 * b["spread"])
        change = b["s"] / a["s"] - 1
        (wrong if change > limit else notes).append(f"opening: {a['s']:.2f} s before, {b['s']:.2f} after ({change:+.1%}, limit {limit:.1%})")
    for name, value in before["saves"].items():
        if after["saves"].get(name) != value:
            wrong.append(f"save {name} answers differently")
    for name, a in before["programs"].items():
        b = after["programs"].get(name)
        if b is None:
            wrong.append(f"program {name} is gone")
            continue
        for part in ("bytes", "code", "data", "zeroed"):
            if part in a and part in b and a[part]:
                change = b[part] / a[part] - 1
                if change:
                    (wrong if change > args.larger / 100 else notes).append(f"{name} {part}: {a[part]:,} before, {b[part]:,} after ({change:+.2%})")
    for line in notes:
        print(" ", line)
    for line in wrong:
        print("DIFFERENT:", line)
    print("The same." if not wrong else f"{len(wrong)} differences.")
    return 1 if wrong else 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest="command", required=True)
    r = sub.add_parser("record", help="take a record of a build")
    r.add_argument("--build", required=True, help="configured and built CMake folder")
    r.add_argument("--data", required=True, help="extracted game data, as the tests use it")
    r.add_argument("--out", required=True)
    r.add_argument("--saves", action="append", default=[], help="folder with .ffsave files; can be given several times")
    r.add_argument("--runs", type=int, default=5, help="how often each timing is taken (default 5)")
    r.add_argument("--jobs", type=int, default=os.cpu_count() or 2)
    r.add_argument("--no-tests", action="store_true", help="leave the tests out (for a quick look at times and sizes)")
    r.set_defaults(run=record)
    c = sub.add_parser("compare", help="compare two records")
    c.add_argument("before")
    c.add_argument("after")
    c.add_argument("--slower", type=float, default=5, help="a time may grow by this many percent, or by twice the measured spread (default 5)")
    c.add_argument("--larger", type=float, default=1, help="a program may grow by this many percent (default 1)")
    c.set_defaults(run=compare)
    args = parser.parse_args()
    return args.run(args)


if __name__ == "__main__":
    sys.exit(main())

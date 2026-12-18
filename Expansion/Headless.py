"""Run the offline expansion tests once or after each local source change."""
import argparse
from datetime import datetime
import hashlib
import msvcrt
import os
import shutil
from pathlib import Path
import subprocess
import sys
import time
from xml.etree import ElementTree

ROOT = Path(__file__).resolve().parent
REPORT = ROOT / "build/unified/headless"
SUITES = {"GenesisRules", "WorldModeTransitions", "SeedMatrix", "WorldIsolation",
          "CampaignRouting", "SeedRefresh", "NativeSeedRefresh", "MenuCatalog", "CombatMeasurements", "RewardReachability"}


def fingerprint(root):
    paths = list((root / "src").rglob("*"))
    paths.extend(root.iterdir())
    digest = hashlib.sha256()
    for path in sorted(paths):
        if path.suffix.lower() not in {".h", ".hpp", ".cpp", ".inl", ".inc", ".json",
                                       ".ps1", ".py", ".cmake", ".cmd", ".txt"}:
            continue
        if path.is_file():
            digest.update(path.relative_to(root).as_posix().encode())
            digest.update(hashlib.sha256(path.read_bytes()).digest())
    return digest.digest()


def wait_for_change(root, previous, delay=1):
    while True:
        time.sleep(delay)
        try:
            current = fingerprint(root)
            if current != previous:
                time.sleep(delay)
                if fingerprint(root) == current:
                    return current
        except (FileNotFoundError, PermissionError):
            continue  # An editor is replacing a file.


def status(message):
    line = f"{datetime.now().isoformat(timespec='seconds')}  {message}"
    (REPORT / "status.txt").write_text(line + "\n", encoding="utf-8")
    print(line, flush=True)


def check_report(path):
    report = ElementTree.parse(path).getroot()
    cases = report.findall("testcase")
    names = {case.get("name") for case in cases}
    if not SUITES.issubset(names) or any(
        case.get("status") != "run" or any(case.find(tag) is not None for tag in
                                            ("failure", "error", "skipped"))
        for case in cases
    ):
        raise ValueError("Missing, skipped or failed tests")
    return [f"{case.get('name')}  {float(case.get('time')):.2f}s" for case in cases]


def run(seed=None):
    status("RUNNING  Building the local client and running offline checks")
    start = time.monotonic()
    report = REPORT / "results.xml"
    log = REPORT / "build.log"
    try:
        # Never pass a run on the strength of a previous report.
        previous = report.stat().st_mtime_ns if report.exists() else None
        env = os.environ.copy()
        env.pop("GENESIS_SOAK_SEED", None)
        if seed is not None:
            env["GENESIS_SOAK_SEED"] = str(seed)
        with log.open("wb") as stream:
            result = subprocess.run(["cmd.exe", "/d", "/c", "build-world.cmd", "headless"],
                                    cwd=ROOT, env=env, stdout=stream, stderr=subprocess.STDOUT)
        if result.returncode:
            print("\n".join(log.read_text(errors="replace").splitlines()[-24:]))
            raise ValueError(f"Build or tests exited with {result.returncode}")
        if report.stat().st_mtime_ns == previous:
            raise ValueError("No fresh CTest report")
        cases = check_report(report)
    except (OSError, ValueError, ElementTree.ParseError) as error:
        status(f"FAILED  {error}\nSee {log}")
        return 1
    status(f"PASSED  {len(cases)} suites in {time.monotonic()-start:.1f}s including build\n"
           + "\n".join(cases) + f"\nReports in {REPORT}")
    return 0


def soak(minutes, interval):
    start = time.time()
    end = start + minutes * 60
    folder = REPORT / datetime.now().strftime("soak-%Y%m%d-%H%M%S")
    folder.mkdir()
    stop = folder / "stop.flag"
    passed = failed = 0
    def update(state):
        line = (f"{state}  {passed} passed  {failed} failed  PID {os.getpid()}\n"
                f"Start {datetime.fromtimestamp(start):%Y-%m-%d %H:%M:%S}  "
                f"End {datetime.fromtimestamp(end):%Y-%m-%d %H:%M:%S}\n{folder}\n")
        (REPORT / "soak-status.txt").write_text(line, encoding="utf-8")
        (folder / "status.txt").write_text(line, encoding="utf-8")
        print(line, flush=True)
    while time.time() < end and not stop.exists():
        number = passed + failed + 1
        seed = (int(start) + 7919 * number) % 1000000000
        began = time.time()
        update(f"RUNNING {number} seed {seed}")
        code = run(seed)
        passed += int(code == 0)
        failed += int(code != 0)
        tag = f"{number:04d}-{seed}"
        with (folder / "history.tsv").open("a", encoding="utf-8") as history:
            history.write(f"{datetime.now().isoformat(timespec='seconds')}\t{tag}\t"
                          f"{'FAIL' if code else 'PASS'}\t{time.time()-began:.1f}s\n")
        for name in ("results.xml", "results.log", "build.log"):
            source = REPORT / name
            if source.exists() and source.stat().st_mtime >= began:
                shutil.copyfile(source, folder / f"{tag}-{name}")
        if code:
            for case in range(20, 28):
                source = REPORT / f"seed-check-{case}"
                if source.is_dir() and (source / "arguments.json").exists() and (source / "arguments.json").stat().st_mtime >= began:
                    shutil.copytree(source, folder / f"{tag}-case-{case}")
        update(f"WAITING after {number} seed {seed}")
        due = min(end, max(began + interval, time.time() + 1))
        while time.time() < due and not stop.exists():
            time.sleep(min(2, max(0, due-time.time())))
    update("STOPPED" if stop.exists() else "FINISHED")
    return int(bool(failed))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--watch", action="store_true", help="rerun on edits until Ctrl+C")
    mode.add_argument("--minutes", type=int, help="run repeated checks for this many minutes")
    parser.add_argument("--interval", type=int, default=120, help="seconds between timed run starts")
    args = parser.parse_args()
    if args.minutes is not None and (args.minutes <= 0 or args.interval < 1):
        parser.error("Use positive minutes and interval")
    REPORT.mkdir(parents=True, exist_ok=True)
    with (REPORT / "runner.lock").open("a+b") as lock:
        try:
            msvcrt.locking(lock.fileno(), msvcrt.LK_NBLCK, 1)
        except OSError:
            print("A regression runner is already active.", file=sys.stderr)
            return 2
        if args.minutes is not None:
            return soak(args.minutes, args.interval)
        before = fingerprint(ROOT)
        while True:
            result = run()
            if not args.watch:
                return result
            print("Watching Expansion source and configuration. Ctrl+C stops.", flush=True)
            before = wait_for_change(ROOT, before)


if __name__ == "__main__":
    try:
        sys.exit(main())
    except KeyboardInterrupt:
        print("Stopped headless runner.")
        sys.exit(130)

"""Validate direct-hit measurements from a disposable bow target recording."""
import csv
import math
from pathlib import Path
import sys


def check(rows):
    observed = set()
    for line, row in enumerate(rows, 2):
        def require(condition, reason):
            if not condition:
                raise ValueError(f"combat.csv line {line}: {reason}")
        require(None not in row and None not in row.values(), "incomplete measurement")
        data = {key: float(value) for key, value in row.items()}
        require(all(math.isfinite(x) for x in data.values()), "nonfinite measurement")
        expected = math.prod(data[k] for k in ("base", "effects", "skull_factor", "talents", "launch"))
        require(math.isclose(expected, data["modified"], rel_tol=1e-5, abs_tol=1e-5), "modifier mismatch")
        if data["practice"] != 1:
            continue
        require(data["force_sent"] == 0, "stationary target received knockback")
        if data["weapon"] != 4 or data["received"] <= 0:
            continue
        require(data["sent"] > 0 and math.isclose(data["modified"], data["sent"], rel_tol=1e-5),
                "bow damage was capped or lost before resolution")
        require(data["charged"] in (0, 1), "unknown arrow charge")
        require(data["take"] == data["variant"] + 10, "variant does not match take")
        observed.add((data["variant"], data["charged"]))
    missing = {(slot, charge) for slot in range(1, 5) for charge in range(2)} - observed
    if missing:
        raise ValueError(f"Missing accepted bow hits (variant, charged): {sorted(missing)}")


def self_test():
    rows = [dict(take=i+10, weapon=4, variant=i, charged=c, practice=1, base=4,
                 skull_factor=1.5, effects=1.25, talents=1.2, launch=1.5,
                 modified=13.5, sent=13.5, received=11, force_requested=1, force_sent=0,
                 stun_sent=.2, life_gained=.5, energy_gained=.1)
            for i in range(1, 5) for c in range(2)]
    check(rows)
    for change in (dict(charged=1), dict(received=0), dict(force_sent=2), dict(variant=3),
                   dict(sent=10), dict(talents=1), dict(stun_sent="nan"), dict(practice=0)):
        try:
            check([dict(rows[0], **change), *rows[1:]])
        except ValueError:
            continue
        raise AssertionError(f"Accepted invalid telemetry: {change}")
    print("Combat report checks passed on synthetic hits and eight invalid cases.")


if __name__ == "__main__":
    if sys.argv[1:] == ["--self-test"]:
        self_test()
    else:
        with Path(sys.argv[1]).open(newline="", encoding="utf-8-sig") as stream:
            check(csv.DictReader(stream))
        print("Verified direct damage and accepted quick and charged hits for four bow variants.")

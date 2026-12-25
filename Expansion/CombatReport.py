"""Validate direct-hit measurements from disposable bow and Sentry recordings."""
import csv
import math
from pathlib import Path
import sys


def limited_stun(row, bonus):
    if "stun_limit" not in row:
        return bonus  # Older recordings
    native, requested, limit = (float(row[k]) for k in ("stun_native", "stun_requested", "stun_limit"))
    if not 0 <= limit <= 2 or not math.isclose(requested, native + bonus, abs_tol=1e-5):
        raise ValueError("Unexpected stun request or recovery limit")
    return max(native, min(requested, limit))


def check_spikes(rows, timeline=None):
    seen = set()
    direct = []
    for row in rows:
        if int(row["practice"]) != 1 or int(row["weapon"]) != 1 or float(row["received"]) <= 0:
            continue
        take, slot, charged = (int(row[k]) for k in ("take", "variant", "charged"))
        if take != slot + 15 or (slot, charged) in seen:
            raise ValueError(f"Wrong or repeated Spike hit at take {take}")
        distance = math.hypot(float(row["ori_x"]) - float(row["enemy_x"]),
                              float(row["ori_y"]) - float(row["enemy_y"]))
        if abs(distance - (8 if slot in (2, 4) else 3.5)) > .5 or not math.isfinite(distance):
            raise ValueError(f"Unexpected Spike distance {distance}")
        # Safe Distance and Focus are additive with Impale. Pinning Point
        # triggers beyond 4m. Brace applies to all charged hits.
        power = .90 + .25 * charged
        stun = .40 + (.25 if distance > 4 else 0) + (.35 if charged else 0)
        effects = .95 if slot == 3 else 1
        expected = dict(effects=effects, talents=power, stun_sent=limited_stun(row, stun), force_sent=0,
                        sent=float(row["base"]) * power * effects, received=float(row["native"]))
        for key, value in expected.items():
            if not math.isclose(float(row[key]), value, abs_tol=1e-5, rel_tol=1e-5):
                raise ValueError(f"Spike {slot} charged={charged} expected {key} {value}, got {row[key]}")
        seen.add((slot, charged))
        direct.append((take, charged, float(row["received"])))
    if seen != {(slot, charged) for slot in range(5) for charged in range(2)}:
        raise ValueError(f"Incomplete Spike coverage {sorted(seen)}")
    if timeline is not None:
        labels, losses, throws = [], [], []
        extra = 0
        for event in timeline:
            if len(event) < 3 or event[0] == "seconds":
                continue
            take = int(event[1])
            if event[2] == "expect":
                throws.append((take, int(event[3] == "held")))
            elif event[2].startswith("damage display "):
                labels.append((take, float(event[2].split()[-1])))
            elif event[2] == "field-damage":
                extra += float(event[3])
            elif event[2] == "target health loss":
                if (take == 17) != (extra > 0):
                    raise ValueError("Unexpected or missing Glacier crystal damage")
                losses.append((take, float(event[3]) - extra))
                extra = 0
        expected = [(i, damage) for i, _, damage in direct]
        if throws != [(i, c) for i, c, _ in direct] or labels != expected or losses != expected:
            raise ValueError(f"Spike input, health or display mismatch: {throws}, {losses}, {labels}")


def check_melee(rows, timeline):
    attacks = [(0,v) for v in (0,1,3,4,5,2)] + [(3,v) for v in range(5)] + [(0,0),(3,0)]
    shots = [r for r in rows if int(r["practice"]) and float(r["received"]) > 0]
    for take in range(13, 23):
        weapon = 6 if take < 18 else 7
        variant = (take - 13) % 5
        contacts = [r for r in shots if int(r["take"]) == take]
        if len(contacts) < (2 if weapon == 6 else 1):
            raise ValueError(f"Missing direct hit at take {take}")
        for n, r in enumerate(contacts):
            if (int(r["weapon"]), int(r["variant"])) != (weapon, variant):
                raise ValueError(f"Incorrect affinity at take {take}")
            distance = math.hypot(float(r["ori_x"]) - float(r["enemy_x"]), float(r["ori_y"]) - float(r["enemy_y"]))
            bonus = (n > 0) if weapon == 6 else distance <= 3
            power = 1.05 + .20 * bonus
            effects = 1 if not n else {1:1.25, 4:.75}.get(variant, 1)
            if weapon == 6 and variant == 3:
                effects = .95 * (1 + .075 * min(n, 4))
            if not math.isclose(float(r["talents"]), power, abs_tol=1e-5):
                raise ValueError(f"Incorrect talent damage at take {take}")
            if not math.isclose(float(r["energy_gained"]), .03, abs_tol=1e-5):
                raise ValueError(f"Incorrect hit recovery at take {take}")
            if not math.isclose(float(r["sent"]), float(r["base"]) * power * effects, rel_tol=1e-5):
                raise ValueError(f"Incorrect outgoing damage at take {take}")
    shots = [r for r in shots if int(r["take"]) < 13]
    if len(shots) != len(attacks):
        raise ValueError(f"Expected 13 melee hits, got {len(shots)}")
    losses, labels, fields = {}, {}, {}
    for event in timeline:
        if len(event) < 3 or event[0] == "seconds":
            continue
        take = int(event[1])
        if event[2] == "target health loss":
            losses[take] = float(event[3])
        elif event[2].startswith("damage display "):
            labels[take] = float(event[2].split()[-1])
        elif event[2] == "field-damage":
            fields[take] = fields.get(take, 0) + float(event[3])
    for i, (row, (weapon, variant)) in enumerate(zip(shots, attacks)):
        if (int(row["take"]), int(row["weapon"]), int(row["variant"])) != (i, weapon, variant):
            raise ValueError(f"Incorrect weapon at melee take {i}")
        distance = math.hypot(float(row["ori_x"]) - float(row["enemy_x"]),
                              float(row["ori_y"]) - float(row["enemy_y"]))
        if not 0 <= distance <= 3:
            raise ValueError(f"Melee take {i} out of range at {distance}")
        # Focus, Duelist, Wild Spark, Open Guard or Aftershock and Full Commitment.
        power = 1.17 + (.08 if variant else 0) + (.05 if weapon else -.15)
        seal = {6:2.5, 11:4}.get(i, 1)
        effects = .95 if (weapon, variant) in ((0, 4), (3, 3)) else 1
        expected = dict(talents=power, effects=effects, seal=seal, charged=0, force_sent=0,
                        life_gained=0 if weapon else .2, sent=float(row["base"]) * power * effects,
                        stun_sent=limited_stun(row, .20), received=float(row["native"]) * seal)
        for key, value in expected.items():
            if not math.isclose(float(row[key]), value, abs_tol=1e-5, rel_tol=1e-5):
                raise ValueError(f"Melee take {i} expected {key} {value}, got {row[key]}")
        damage = float(row["received"])
        if not math.isclose(labels.get(i, -1), damage, abs_tol=.001):
            raise ValueError(f"Melee label mismatch at {i}")
        # Health changes in tenths on this target. At 100000 HP one float step is 1/128.
        if (fields.get(i, 0) > 0) != (i == 8):
            raise ValueError(f"Unexpected or missing melee field damage at {i}")
        if not math.isclose(losses.get(i, -1), round(damage, 1) + fields.get(i, 0), abs_tol=1/128):
            raise ValueError(f"Melee health mismatch at {i}")
        if seal > 1 and not math.isclose(damage, float(shots[12 if weapon else 0]["received"]) * seal, rel_tol=1e-5):
            raise ValueError(f"Melee seal baseline mismatch at {i}")


def check_seals(rows, timeline=None):
    shots = [r for r in rows if int(r["practice"]) and float(r["received"]) > 0]
    expected = [(0,0,1), (3,0,1), (0,2,1), (3,0,2.5), (3,4,1), (0,0,4)]
    if len(shots) != len(expected):
        raise ValueError(f"Expected six accepted direct hits, found {len(shots)}")
    for i, (row, (weapon, variant, factor)) in enumerate(zip(shots, expected)):
        if (int(row["take"]), int(row["weapon"]), int(row["variant"]), float(row["seal"])) != (i, weapon, variant, factor):
            raise ValueError(f"Unexpected seal or attack at take {i}")
        baseline = float(shots[int(weapon == 3)]["received"])
        if not math.isclose(float(row["received"]), float(row["native"]) * factor, rel_tol=1e-5):
            raise ValueError(f"Seal did not scale native damage at take {i}")
        if factor != 1 and not math.isclose(float(row["received"]), baseline * factor, rel_tol=1e-5):
            raise ValueError(f"Wrong cross-weapon damage at take {i}")
    if timeline is not None:
        losses, labels = [], []
        for event in timeline:
            if len(event) >= 4 and event[2] == "target health loss":
                losses.append((int(event[1]), float(event[3])))
            if len(event) >= 3 and event[2].startswith(("seal display ", "damage display ")):
                labels.append((int(event[1]), float(event[2].split()[-1])))
        expected_loss = [(i, float(r["received"])) for i, r in enumerate(shots)]
        if losses != expected_loss or labels != [expected_loss[3], expected_loss[5]]:
            raise ValueError(f"Health or floating text mismatch: {losses}, {labels}")


def check(rows, sentry=False, bow_talents=False):
    observed = set()
    ranges = [0, 0]
    for line, row in enumerate(rows, 2):
        def require(condition, reason):
            if not condition:
                raise ValueError(f"combat.csv line {line}: {reason}")
        require(None not in row and None not in row.values(), "incomplete measurement")
        data = {key: float(value) for key, value in row.items()}
        require(all(math.isfinite(x) for x in data.values()), "nonfinite measurement")
        expected = math.prod(data[k] for k in ("base", "effects", "skull_factor", "talents", "launch"))
        require(math.isclose(expected, data["modified"], rel_tol=1e-5, abs_tol=1e-5), "modifier mismatch")
        if sentry:
            if data["weapon"] != 2 or data["received"] <= 0:
                continue
            require(data["practice"] == 0, "expected a live enemy")
            require(data["sent"] > 0 and math.isclose(data["modified"], data["sent"], rel_tol=1e-5),
                    "Sentry damage capped or lost")
            require(all(k in data for k in ("ori_x", "ori_y", "enemy_x", "enemy_y")), "missing positions")
            distance = math.hypot(data["ori_x"] - data["enemy_x"], data["ori_y"] - data["enemy_y"])
            near = distance <= 5
            require(math.isclose(data["talents"], 1.2 if near else 1, rel_tol=1e-5),
                    f"wrong Crossfire multiplier at {distance:.4f}m")
            require(data["stun_sent"] >= 0, "negative Sentry stun")
            ranges[near] += 1
            observed.add((data["take"], data["variant"]))
            continue
        if data["practice"] != 1:
            continue
        require(data["force_sent"] == 0, "stationary target received knockback")
        if data["weapon"] != 4 or data["received"] <= 0:
            continue
        require(data["sent"] > 0 and math.isclose(data["modified"], data["sent"], rel_tol=1e-5),
                "bow damage was capped or lost before resolution")
        require(data["charged"] in (0, 1), "unknown arrow charge")
        require(data["take"] == data["variant"] + 10, "variant does not match take")
        sealed = data["variant"] == 4 and data["charged"] == 1
        require(math.isclose(data["effects"], .95 if data["variant"] == 1 else 1, abs_tol=1e-5), "wrong bow affinity multiplier")
        require(data["seal"] == (4 if sealed else 1), "wrong seal factor")
        require(math.isclose(data["received"], data["native"] * data["seal"], rel_tol=1e-5),
                "seal did not multiply native damage")
        if bow_talents:
            require(all(k in data for k in ("ori_x", "ori_y", "enemy_x", "enemy_y")), "missing positions")
            distance = math.hypot(data["ori_x"] - data["enemy_x"], data["ori_y"] - data["enemy_y"])
            far = data["variant"] in (1, 3)
            require(abs(distance - (8 if far else 3.5)) < .5, "unexpected bow target range")
            # Quick/charged totals include Focus, Pure Force or Wild Spark, Draw Weight,
            # Heavy Draw, Long Sight and Needle Eye's penalty or long-range bonus.
            pair = (1.05, 1.42) if not data["variant"] else (1.18, 2.20) if far else (1.03, 1.40)
            require(math.isclose(data["talents"], pair[int(data["charged"])], rel_tol=1e-5),
                    f"bow talent damage mismatch at {distance:.3f}m")
            stun = .2 * data["charged"]
            require(math.isclose(data["stun_sent"], limited_stun(data, stun), abs_tol=1e-5), "bow talent stun mismatch")
        observed.add((data["variant"], data["charged"]))
    if sentry:
        missing = set(enumerate((0, 3, 2, 1, 4), 25)) - observed
        if missing or not all(ranges):
            raise ValueError(f"Missing Sentry hits {sorted(missing)}, far/near counts {ranges}")
        return ranges
    missing = {(slot, charge) for slot in range(5) for charge in range(2)} - observed
    if missing:
        raise ValueError(f"Missing accepted bow hits (variant, charged): {sorted(missing)}")


def self_test():
    rows = [dict(take=i+10, weapon=4, variant=i, charged=c, practice=1, base=4,
                 skull_factor=1.5, effects=1, talents=1.2, launch=1.5,
                 modified=10.8, sent=10.8, received=11, force_requested=1, force_sent=0,
                 stun_sent=.2, life_gained=.5, energy_gained=.1)
            for i in range(5) for c in range(2)]
    for row in rows:
        row.update(native=11, seal=1)
        if row["variant"] == 1:
            row.update(effects=.95, modified=10.26, sent=10.26)
    rows[-1].update(seal=4, received=44)
    check(rows)
    for change in (dict(charged=1), dict(received=0), dict(force_sent=2), dict(variant=3),
                   dict(sent=10), dict(talents=1), dict(stun_sent="nan"), dict(practice=0),
                   dict(effects=1.25, modified=13.5, sent=13.5)):
        try:
            check([dict(rows[0], **change), *rows[1:]])
        except ValueError:
            continue
        raise AssertionError(f"Accepted invalid telemetry: {change}")
    shots = [dict(rows[0], weapon=2, practice=0, take=i, variant=v, ori_x=0, ori_y=1,
                  enemy_x=3, enemy_y=5, stun_sent=0) for i, v in enumerate((0, 3, 2, 1, 4), 25)]
    shots[-1].update(enemy_y=5.1, talents=1, modified=9, sent=9)
    assert check(shots, sentry=True) == [1, 4]
    for change in (dict(sent=.25), dict(stun_sent=-.1), dict(enemy_x=3.1), dict(variant=3)):
        try:
            check([dict(shots[0], **change), *shots[1:]], sentry=True)
        except ValueError:
            continue
        raise AssertionError(f"Accepted invalid Sentry measurement: {change}")
    arrows = []
    for row in rows:
        variant, charge = row["variant"], row["charged"]
        distance = 8 if variant % 2 else 3.5
        power = 1.05 + (.08 if variant else .1) + .37 * charge
        power += (.15 if distance > 7 else 0) + (.55 if charge and distance > 6 else -.1)
        amount = row["base"] * row["effects"] * power
        arrows.append(dict(row, ori_x=0, ori_y=1, enemy_x=distance, enemy_y=1, talents=power,
                           launch=1, skull_factor=1, modified=amount, sent=amount,
                           stun_sent=.2 * charge))
    check(arrows, bow_talents=True)
    for change in (dict(stun_sent=.18), dict(enemy_x=8), dict(talents=1, modified=4, sent=4)):
        try:
            check([dict(arrows[0], **change), *arrows[1:]], bow_talents=True)
        except ValueError:
            continue
        raise AssertionError(f"Accepted invalid bow talent measurement: {change}")
    hits = [dict(practice=1,take=i,weapon=w,variant=v,seal=f,native=n,received=n*f)
            for i,(w,v,f,n) in enumerate([(0,0,1,6),(3,0,1,18),(0,2,1,6),(3,0,2.5,18),(3,4,1,18),(0,0,4,6)])]
    check_seals(hits)
    for i, wrong in [(3,72),(5,15),(3,36),(5,18)]:
        try:
            check_seals([*hits[:i],dict(hits[i],received=wrong),*hits[i+1:]])
        except ValueError:
            continue
        raise AssertionError("Accepted incorrect seal payout")
    spikes = [dict(practice=1, take=15+i, weapon=1, variant=i, charged=c, ori_x=0, ori_y=1,
                   enemy_x=8 if i in (2,4) else 3.5, enemy_y=1, effects=.95 if i == 3 else 1, base=20,
                   talents=1.15 if c else .9, stun_sent=(.40,.40,.65,.40,.65)[i]+.35*c,
                   sent=(18+5*c)*(.95 if i == 3 else 1), received=28+5*c, native=28+5*c, force_sent=0)
              for i in range(5) for c in range(2)]
    check_spikes(spikes)
    check_spikes([dict(r, stun_native=0, stun_requested=r["stun_sent"], stun_limit=0, stun_sent=0) for r in spikes])
    for bad in (dict(variant=3), dict(charged=1), dict(enemy_x=9), dict(stun_sent=.71), dict(talents=1)):
        try:
            check_spikes([dict(spikes[0], **bad), *spikes[1:]])
        except ValueError:
            continue
        raise AssertionError(f"Accepted invalid Spike measurement: {bad}")
    print("Bow, Spike, Sentry and cross-weapon checks passed.")


if __name__ == "__main__":
    if sys.argv[1:] == ["--self-test"]:
        self_test()
    elif sys.argv[1] == "--spikes":
        path = Path(sys.argv[2])
        with path.open(newline="", encoding="utf-8-sig") as stream, path.with_name("timeline.csv").open(newline="", encoding="utf-8-sig") as events:
            check_spikes(csv.DictReader(stream), csv.reader(events))
        print("Verified tapped and held throws on all five Spikes.")
    elif sys.argv[1] == "--melee":
        path = Path(sys.argv[2])
        with path.open(newline="", encoding="utf-8-sig") as stream, path.with_name("timeline.csv").open(newline="", encoding="utf-8-sig") as events:
            check_melee(csv.DictReader(stream), csv.reader(events))
        print("Verified 13 melee hits, both cross-weapon seal breaks and all ten Spirit Star and Blaze cases with general and branch talents.")
    elif sys.argv[1] == "--seals":
        path = Path(sys.argv[2])
        with path.open(newline="", encoding="utf-8-sig") as stream, path.with_name("timeline.csv").open(newline="", encoding="utf-8-sig") as events:
            check_seals(csv.DictReader(stream), csv.reader(events))
        print("Verified both seal swaps against native sword and hammer baselines.")
    elif sys.argv[1] == "--bow-talents":
        with Path(sys.argv[2]).open(newline="", encoding="utf-8-sig") as stream:
            check(csv.DictReader(stream), bow_talents=True)
        print("Verified Spirit Arc and general Offense damage and stun at both ranges.")
    elif sys.argv[1] == "--sentry":
        with Path(sys.argv[2]).open(newline="", encoding="utf-8-sig") as stream:
            far, near = check(csv.DictReader(stream), sentry=True)
        print(f"Verified five Sentries, {near} Crossfire hits and {far} hits beyond 5m.")
    else:
        with Path(sys.argv[1]).open(newline="", encoding="utf-8-sig") as stream:
            check(csv.DictReader(stream))
        print("Verified quick and charged hits for the original bow and four variants.")

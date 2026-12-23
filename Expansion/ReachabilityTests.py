"""Cross-check expansion pickup triggers against the generator's reachable locations."""
import csv
import json
import os
import re
from pathlib import Path
import sys


def triggers(path):
    result = {}
    with path.open(encoding="utf-8-sig", newline="") as stream:
        for row in csv.DictReader(stream, skipinitialspace=True):
            state = row["UberStateValue"].strip()
            result[row["NodeIdentifier"]] = (row["UberGroup"] + "|" + row["UberId"]
                                             + (">=" + state if state else ""))
    return result


def verify(folder, locations):
    def read(name):
        return json.loads((folder / name).read_text(encoding="utf-8-sig"))
    generated = read("generator.json")
    groups = generated["spoiler"]["groups"]
    reachable = {loc["identifier"] for group in groups for world in group["reachable"] for loc in world}
    items = read("rewards.json")
    expected = {f"8|9|{row['state']}|" + ("bool|true" if 135 <= row["state"] <= 139 else "int|1"): row for row in items}
    if not reachable or len(expected) != len(items):
        raise ValueError(f"{folder}: missing reachable locations or duplicate reward flags")
    actions = set((folder / "world.wotwr").read_text(encoding="utf-8-sig").splitlines())
    seen = set()
    for group in groups:
        for placement in group["placements"]:
            item = placement["item"]
            if item not in expected:
                continue
            key = placement["location"]["identifier"]
            reward = expected[item]
            if placement["originWorldIndex"] != 0 or placement["targetWorldIndex"] != 0:
                raise ValueError(f"{folder}: unexpected world for {key}")
            if key not in reachable or item in seen:
                raise ValueError(f"{folder}: unreachable or duplicate placement {key} {item}")
            if locations.get(key) != reward["trigger"] or placement["itemName"] != reward["name"]:
                raise ValueError(f"{folder}: {key} maps to {locations.get(key)}, found {reward}")
            if reward["trigger"] + "|" + item not in actions:
                raise ValueError(f"{folder}: no matching game action for {key} {item}")
            seen.add(item)
    if folder.name in {"seed-check-28", "seed-check-29"}:
        # Fixed header offers are omitted from the spoiler. Verify the same
        # anchor and access rule as Wingclip. Key Hints can reserve Triple Jump.
        area = (root / "areas.wotw").read_text(encoding="utf-8-sig")
        shop = area.split("anchor TwillenShop:", 1)[1].split("\nanchor ", 1)[0]
        slots = {name for name in locations if name.startswith("TwillenShop.")}
        matches = re.findall(r"^  pickup (TwillenShop\.\w+):\n    moki: SpiritLight=1200\s*$", shop, re.M)
        if len(slots) != 8 or slots != set(matches) or "TwillenShop.Wingclip" not in reachable:
            raise ValueError(f"{folder}: cannot confirm shared Twillen access")
        stock = (root / "headers/util_twillen.wotwrh").read_text(encoding="utf-8-sig")
        for n, slot in enumerate((22, 40, 26, 1, 5)):
            item = f"8|9|{50+n}|int|1"
            trigger = f"2|{slot}"
            price = next(line.strip() for line in stock.splitlines() if line.startswith(f"3|1|8|2|{100+slot}|int|"))
            if (item in seen or expected[item]["trigger"] != trigger or expected[item]["name"] != "Talent Point"
                    or trigger not in {locations[key] for key in slots} or price not in actions
                    or trigger+"|"+item not in actions or trigger+"|6|Talent Point" not in actions):
                raise ValueError(f"{folder}: incorrect fixed Twillen offer {trigger}")
            seen.add(item)
    if expected.keys() != seen:
        raise ValueError(f"{folder}: missing placements {expected.keys() - seen}")
    return len(seen)


def verify_templates(base, locations):
    for preset in range(4):
        examples = set()
        for trial in range(3):
            folder = base / f"template-{preset}-{trial}"
            verify(folder, locations)
            lines = (folder / "world.wotwr").read_text(encoding="utf-8-sig").splitlines()
            config, = [json.loads(line.removeprefix("// Config: ")) for line in lines if line.startswith("// Config: ")]
            world, = config["worldSettings"]
            if (config["seed"] != str(80001 + trial) or world["hard"] or world["goals"] != ["Wisps"]
                    or world["difficulty"] != ("Gorlek" if preset == 2 else "Moki")
                    or world["spawn"] != ("Random" if preset == 1 else "MarshSpawn.Main")
                    or ("better_random_spawn" in world["headers"]) != (preset == 1)
                    or ("launch_fragments" in world["headers"]) != (preset == 3)):
                raise ValueError(f"{folder}: generated seed settings differ from the starter template")
            groups = json.loads((folder / "generator.json").read_text(encoding="utf-8-sig"))["spoiler"]["groups"]
            reachable = {loc["identifier"] for group in groups for world in group["reachable"] for loc in world}
            examples.add(tuple(sorted((p["location"]["identifier"],p["item"]) for group in groups for p in group["placements"])))
            fragments = [p["location"]["identifier"] for group in groups for p in group["placements"]
                         if p["item"] == "8|26|1|int|+1"]
            count, required = ((7,4) if trial == 2 else (5,3)) if preset == 3 else (0,0)
            if len(fragments) != count or len(set(fragments) & reachable) < required:
                raise ValueError(f"{folder}: expected {required} of {count} fragments, got {fragments}")
            if required:
                if f"3|0|8|26|2|int|{required}" not in lines:
                    raise ValueError(f"{folder}: missing Launch threshold")
        if len(examples)!=3:
            raise ValueError(f"Template {preset} repeated placements across distinct seeds")
    print("Verified 12 template worlds, independent placements and reachable Launch fragments.")


def compare_launch_methods(steam, direct):
    # Seedgen iterates the door mapping in hash order. Compare those assignments
    # by key, retaining multiplicity and the order of every other action.
    mapping = re.compile(r"(?:3\|0\|8\|27\|\d+\|int\|\d+|3\|0\|8\|28\|\d+\|bool\|false|28\|\d+\|8\|28\|\d+\|bool\|true)")

    def actions(folder):
        fixed, doors = [], []
        for line in (folder / "world.wotwr").read_text(encoding="utf-8-sig").splitlines():
            if mapping.fullmatch(line):
                doors.append(line)
                fixed.append("door:" + line.split("|", 1)[0])
            else:
                fixed.append(line)
        return fixed, sorted(doors)

    def worlds(base):
        return {p.name for p in base.iterdir() if p.is_dir() and p.name.startswith(("template-", "seed-check-"))}

    names = worlds(steam)
    if not names or names != worlds(direct):
        raise ValueError("Incomplete Steam or Direct seed matrix")
    for name in sorted(names):
        pair = steam / name, direct / name
        for file in ("settings.json", "arguments.json", "rewards.json", "generator.json"):
            a, b = [json.loads((p / file).read_text(encoding="utf-8-sig")) for p in pair]
            if file == "generator.json":
                a, b = a["spoiler"], b["spoiler"]
            if a != b:
                raise ValueError(f"{name}: Steam and Direct differ in {file}")
        if actions(pair[0]) != actions(pair[1]):
            raise ValueError(f"{name}: Steam and Direct game actions differ")
    print(f"Matched {len(names)} Steam and Direct worlds, including settings, items and actions.")


if __name__ == "__main__":
    if sys.argv[1] == "--compare-launch":
        compare_launch_methods(Path(sys.argv[2]), Path(sys.argv[3]))
        sys.exit(0)
    bundled = os.environ.get("GENESIS_SEED_ROOT")
    root = Path(bundled) if bundled else Path(os.environ["LOCALAPPDATA"]) / "Programs/Ori and the Will of the Wisps Randomizer/randomizer"
    locations = triggers(root / "loc_data.csv")
    verify_templates(Path(sys.argv[1]), locations)
    count = 28 if os.environ.get("GENESIS_SOAK_SEED") else 20
    cases = [*range(count), 28, 29, 30, 31, 32, 33]
    total = sum(verify(Path(sys.argv[1]) / f"seed-check-{i}", locations) for i in cases)
    if not total:
        raise ValueError("No expansion rewards checked")
    print(f"Matched {total-10} reported reachable rewards and 10 fixed shop offers across {len(cases)} worlds.")

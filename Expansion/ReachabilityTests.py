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
    expected = {f"8|9|{row['state']}|int|1": row for row in items}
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


if __name__ == "__main__":
    root = Path(os.environ["LOCALAPPDATA"]) / "Programs/Ori and the Will of the Wisps Randomizer/randomizer"
    locations = triggers(root / "loc_data.csv")
    count = 28 if os.environ.get("GENESIS_SOAK_SEED") else 20
    cases = [*range(count), 28, 29, 30, 31, 32, 33]
    total = sum(verify(Path(sys.argv[1]) / f"seed-check-{i}", locations) for i in cases)
    if not total:
        raise ValueError("No expansion rewards checked")
    print(f"Matched {total-10} reported reachable rewards and 10 fixed shop offers across {len(cases)} worlds.")

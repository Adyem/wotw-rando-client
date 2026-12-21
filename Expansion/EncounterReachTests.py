"""Exercise each actual encounter with the pinned seedgen reach checker.

Attach independent test pickups to the starting well so traversal, health
requirements and other routes cannot mask a combat calculation error.
"""
from pathlib import Path
import math
import os
import re
import subprocess
import sys

ROOT = Path(os.environ.get("GENESIS_SEED_ROOT") or
            Path(os.environ["LOCALAPPDATA"]) / "Programs/Ori and the Will of the Wisps Randomizer/randomizer")
BASE = (ROOT / "areas.wotw").read_text(encoding="utf-8-sig")
HP = dict(BombSlug=1, CorruptSlug=1, Balloon=1, SmallSkeeto=8, WeakSlug=12, Spiderling=12,
          Slug=13, Skeeto=20, Tentacle=40, ShieldSlug=24, Lizard=24, Bee=24, Nest=25,
          Mantis=32, SneezeSlug=32, Bat=32, Crab=32, SpinCrab=32, Hornbug=40, Miner=40,
          ShieldCrystalMiner=50, MaceMiner=60, ShieldMiner=60, CrystalMiner=80)
RANGED = {"Bat", "Balloon", "BombSlug", "CorruptSlug"}
SHIELDED = {"Hornbug", "ShieldSlug", "ShieldMiner", "ShieldCrystalMiner"}


def required(spec, multiplier, famine, mixed=False):
    # Independent backwards calculation in half-orbs. With Launch and Burrow
    # available shields and worms are free. Bow costs half an orb on Moki/Gorlek.
    if spec.isnumeric():
        return 0 if mixed else math.ceil(math.ceil(int(spec)*1.5)/4)
    needed = peak = 0
    for part in reversed(spec.split("+")):
        amount, _, enemy = part.rpartition("x") if re.match(r"\d+x", part) else ("", "", part)
        count = int(amount or 1)
        if enemy == "EnergyRefill":
            needed = max(0, needed - 2*(count//(2 if famine else 1)))
        elif enemy != "Sandworm" and (not mixed or enemy in RANGED):
            needed += count * math.ceil(HP[enemy]*multiplier/4)
            peak = max(peak, needed)
    return peak


def verify(folder, multiplier, famine):
    areas = (folder / "genesis-areas.wotw").read_text(encoding="utf-8")
    pattern = r"\b(?:Combat|Boss)=([A-Za-z0-9+]+)"
    original = re.findall(pattern, re.sub("#.*", "", BASE))
    transformed = re.findall(r"\b(?:GenesisFight\d+|Boss=\d+)", re.sub("#.*|requirement GenesisFight.*", "", areas))
    assert len(original) == len(transformed), (len(original), len(transformed))
    checks = {}
    for spec, token in zip(original, transformed):
        assert checks.setdefault(spec, token) == token
    assert sum(s.isnumeric() for s in original) == 19
    assert sum(not s.isnumeric() for s in checks) == 75
    assert sum("EnergyRefill" in s for s in checks) == 5
    probes = ""
    csv = (ROOT / "loc_data.csv").read_text(encoding="utf-8-sig").rstrip()+"\n"
    for i, token in enumerate(checks.values()):
        probes += f"  pickup MarshSpawn.Check{i}:\n    moki: {token}\n"
        csv += f"MarshSpawn.Check{i}, Inkwater Marsh, SpiritLight, 50, test, 999, test, {i+1}, , -799, -4310, -799, -4310\n"
    # Keep all native conditions together for each of the five shrines too.
    shrines = {"HowlsDen": 40, "MarshPastOpher": 20, "WestGlades": 30,
               "WoodsMain": 50, "LowerDepths": 50}
    for i, name in enumerate(shrines):
        state = "  state "+name+".CombatShrineCompleted:"
        block = areas.split(state, 1)[1].split("\n\n", 1)[0]
        probes += f"  pickup MarshSpawn.Shrine{i}:"+block+"\n"
        csv += f"MarshSpawn.Shrine{i}, Inkwater Marsh, SpiritLight, 50, test, 998, test, {i+1}, , -799, -4310, -799, -4310\n"
    # Isolate all 19 route clauses, including the two separate Mora phases.
    bosses = re.findall(r"\bBoss=[^#\n]+", areas)
    assert len(bosses) == 19
    for i, clause in enumerate(bosses):
        probes += f"  pickup MarshSpawn.Boss{i}:\n    moki: {clause.strip()}\n"
        csv += f"MarshSpawn.Boss{i}, Inkwater Marsh, SpiritLight, 50, test, 997, test, {i+1}, , -799, -4310, -799, -4310\n"
    anchor = "anchor MarshSpawn.Main "
    start = areas.index("\n", areas.index(anchor))+1
    (folder / "probe.wotw").write_text(areas[:start]+probes+areas[start:], encoding="utf-8")
    (folder / "probe.csv").write_text(csv, encoding="utf-8")

    def check(half, skills, expected=None, health=100, boss=False):
        result = subprocess.run([ROOT/"seedgen.exe", "reach-check", "-a", "probe.wotw",
                                 "-l", "probe.csv", "-u", ROOT/"state_data.csv",
                                 "world.wotwr", str(health), str(half/2), "0", "0", "0",
                                 *(f"s:{s}" for s in skills), "w:0"], cwd=folder, timeout=10,
                                capture_output=True, text=True)
        if result.returncode:
            raise RuntimeError(result.stderr[:800])
        if boss:
            return set(map(int, re.findall(r"MarshSpawn.Boss(\d+)", result.stdout)))
        if expected is None:
            return set(map(int, re.findall(r"MarshSpawn.Shrine(\d+)", result.stdout)))
        seen = set(map(int, re.findall(r"MarshSpawn.Check(\d+)", result.stdout)))
        for i, spec in enumerate(checks):
            if (i in seen) != expected(spec):
                raise AssertionError((folder, spec, half, skills, i in seen, required(spec,multiplier,famine)))

    for mixed in (False, True):
        targets = {s: required(s, multiplier, famine, mixed) for s in checks}
        for half in sorted({max(0, n-d) for n in targets.values() for d in (0, 1)}):
            check(half, [97, 8, 0, 101]+([100] if mixed else []), lambda s: targets[s] <= half)
    check(0, [8, 0, 101, 100], lambda s: not any(e in s for e in RANGED))
    check(9999, [97, 5, 0, 101], lambda s: not any(e in s for e in SHIELDED))
    check(9999, [97, 8, 101], lambda s: "Bat" not in s)
    check(9999, [97, 8, 0], lambda s: "Sandworm" not in s)
    full = [97, 8, 0, 101, 100, 5, 77]
    assert not check(9999, full[:-1])
    for health in {h+d for h in shrines.values() for d in (0, 5)}:
        reached = check(9999, full, health=health)
        assert reached == {i for i, h in enumerate(shrines.values()) if health > h}, (health, reached)
    damage = [45, 35, 35, 0, 50, 50, 0, 60, 60, 60, 0, 85, 85, 85, 0, 60, 60, 60, 0]
    boss_skills = [0, 5, 8, 14, 57, 62, 77, 97, 102, 104]
    for hp in {h+d for h in damage if h for d in (0, 5)}:
        reached = check(9999, boss_skills, health=hp, boss=True)
        assert reached == {i for i, h in enumerate(damage) if hp > h}, (hp, reached)
    assert not check(0, boss_skills, boss=True)
    print(folder, len(original), "checks,", len(checks), "distinct encounter budgets passed")


if __name__ == "__main__":
    verify(Path(sys.argv[1])/"encounter-0", 2, False)
    verify(Path(sys.argv[1])/"encounter-1", 5, True)

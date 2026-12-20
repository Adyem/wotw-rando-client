"""Compare the compiled controller menu to the installed single-world seed generator."""
from pathlib import Path
import json
import os
import re
import subprocess
import sys

bundled = os.environ.get("GENESIS_SEED_ROOT")
root = Path(bundled) if bundled else Path(os.environ["LOCALAPPDATA"]) / "Programs/Ori and the Will of the Wisps Randomizer/randomizer"
menu = json.loads(subprocess.check_output([sys.argv[1], "--menu-catalog"], timeout=15))
help_text = subprocess.check_output([root / "seedgen.exe", "seed", "--help"], cwd=root,
                                    text=True, timeout=10)


def compare(key, expected):
    actual = [name.lower() for name in menu[key]]
    missing = set(expected) - set(actual)
    extra = set(actual) - set(expected)
    if not expected or missing or extra or len(actual) != len(set(actual)):
        raise ValueError(f"{key} mismatch, missing {sorted(missing)}, extra {sorted(extra)}")


for key, phrase in (("logic", "Available difficulties are"), ("tricks", "Available tricks are")):
    block = help_text.split(phrase, 1)[1].split("\n    -", 1)[0]
    compare(key, re.findall(r'"([a-z0-9_]+)"', block))
compare("presets", [p.stem for p in (root / "world_presets").glob("*.json")])
headers = list((root / "headers").glob("*.wotwrh"))
compare("headers", [p.stem for p in headers])
expected = {}
for path in headers:
    for line in path.read_text(encoding="utf-8-sig").splitlines():
        if not line.strip().startswith("!!parameter "):
            continue
        _, name, spec = line.split()[:3]
        kind, raw = spec.split(":", 1)
        if kind == "bool" and raw in ("true", "false"):
            initial = int(raw == "true")
            adjusted = "false" if initial else "true"
        elif kind == "float":
            initial = round(float(raw) * 100)
            adjusted = f"{(initial + 1) % 101 / 100:.2f}"
        elif kind == "int":
            initial = int(raw)
            adjusted = str((initial + 1) % 1000)
        else:
            raise ValueError(f"Unknown option in {path.name} {line}")
        key = f"{path.stem}.{name}"
        if key in expected:
            raise ValueError(f"Duplicate parameter {key}")
        expected[key] = {"kind": kind, "default": initial, "adjusted": adjusted}

if expected != menu["parameters"]:
    for key in sorted(expected.keys() | menu["parameters"].keys()):
        if expected.get(key) != menu["parameters"].get(key):
            print(key, "installed", expected.get(key), "menu", menu["parameters"].get(key))
    raise ValueError("Generator parameters differ from the New Game menu")
# Compare the serialized menu to the actual client getters independently of
# the C++ option tables. Exclude developer, security and novelty flags.
client = (Path(__file__).resolve().parents[1] / "projects/Core/settings.cpp").read_text(encoding="utf-8-sig")
defaults = {"Flags": {}, "Values": {}}
for inverse, section, key, initial in re.findall(
        r'return (!?)get_settings\(\)\.get_(?:boolean|float)\("(Flags|Values)", "(\w+)", ([\w.]+)\);', client):
    if key in {"Dev", "DisableDebugControls", "Insecure", "ShriekIsShrek"}:
        continue
    if bool(inverse) != (key in {"DisableAutoaim", "DisableShowSecrets"}):
        raise ValueError(f"Check polarity of {key}")
    defaults[section][key] = initial == "true" if section == "Flags" else float(initial.rstrip("f"))
# Genesis shows wells on In Logic and skips the redundant Warps tab.
for key in ("AlwaysShowWarps", "HideWarpFilter"):
    if key not in defaults["Flags"]:
        raise ValueError(f"Missing client flag {key}")
    defaults["Flags"][key] = True
if defaults != menu["clientDefaults"]:
    raise ValueError(f"Client defaults differ from menu {defaults} vs {menu['clientDefaults']}")
for section, items in defaults.items():
    for key, initial in items.items():
        adjusted = not initial if section == "Flags" else initial + (-0.05 if key=="CameraShakeIntensity" else 0.05)
        expected = {**defaults, section: {**items, key: adjusted}}
        if menu["clientAdjusted"][key] != expected:
            raise ValueError(f"Adjusting {key} did not produce the expected settings")
print(f"Verified {len(menu['clientAdjusted'])} client preferences and individual adjustments.")
print("Installed generator matches the menu. " +
      ", ".join(f"{len(menu[key])} {key}" for key in ("logic","tricks","headers","parameters","presets")))

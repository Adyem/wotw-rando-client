"""Read-only checks of the local Ori build. Never loads or runs the game."""
from pathlib import Path
import hashlib
import re
import shutil
import subprocess
import sys
import unittest

ROOT = Path(__file__).resolve().parent
GAME = ROOT / "play/GameAssembly.dll"
APP = ROOT.parent / "projects/Modloader/app"
OBJDUMP = shutil.which("llvm-objdump")
IMAGE_BASE = 0x180000000  # Windows Steam build pinned in Runtime.ps1


def methods(name):
    header = (APP / "methods" / (name + ".h")).read_text(encoding="utf-8")
    return {method: IMAGE_BASE + int(offset, 16) for offset, method in re.findall(
        r"IL2CPP_REGISTER_METHOD\(\s*(0x\w+),[^,]+,\s*(\w+)", header)}


def instructions(table, name):
    start = table[name]
    end = min(address for address in table.values() if address > start)
    output = subprocess.check_output(
        [OBJDUMP, "-d", "--no-show-raw-insn", "--start-address="+hex(start),
         "--stop-address="+hex(end), GAME], text=True)
    lines = re.findall(r"^\s*[\da-f]+:\s+([^\n]+)", output, re.MULTILINE)
    if not lines:
        raise ValueError(f"No instructions found for {name}")
    return "\n".join(" ".join(line.split()) for line in lines)


class NativeHealth(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        expected = re.search(r"'GameAssembly.dll'='([0-9A-F]+)'",
                             (ROOT / "Runtime.ps1").read_text(encoding="utf-8"))[1]
        with GAME.open("rb") as stream:
            digest = hashlib.sha256()
            for chunk in iter(lambda: stream.read(1024*1024), b""):
                digest.update(chunk)
            actual = digest.hexdigest().upper()
        if actual != expected:
            raise ValueError("The local game copy differs from the supported runtime")
        cls.entity = methods("EntityPlaceholder")
        cls.vitals = methods("Moon/Vitals")
        cls.scale = instructions(cls.entity, "ScaleVitals")
        cls.instantiate = instructions(cls.entity, "InstantiateInstance")

    def test_spawn_uses_scale_vitals(self):
        self.assertIn("callq "+hex(self.entity["ScaleVitals"]), self.instantiate)

    def test_spawn_bypasses_old_helper(self):
        helper = hex(self.entity["ScaleHealthBasedOnGameDifficulty"])
        for path in (self.instantiate, self.scale):
            self.assertNotIn(helper, path)
        # Both routines independently read the game mode and multiply health.
        balance = hex(methods("GameController")["get_CurrentGameModeBalanceSettings"])
        for path in (self.scale, instructions(self.entity, "ScaleHealthBasedOnGameDifficulty")):
            self.assertIn("callq "+balance, path)
            self.assertIn("movss 0x1c(%rax)", path)
            self.assertIn("mulss %xmm7, %xmm6", path)

    def test_spawn_writes_max_then_current(self):
        # Known Vitals virtual slots in this exact build. Check the generated
        # method order alongside the calls, not just the presence of two writes.
        slots = re.findall(r"VirtualInvokeData (\w+);",
                           (APP / "structs/Vitals__VTable.h").read_text(encoding="utf-8"))
        self.assertEqual(slots[21:25], ["get_MaxHealth", "SetHealth",
                                        "SetHealthAndDontNotify", "SetMaxHealth"])
        self.assertLess(self.scale.index("callq *0x2a8(%rax)"),
                        self.scale.index("callq *0x298(%rax)"))

    def test_pool_and_checkpoint_copy_max_to_current(self):
        for name in ("OnPoolSpawned", "OnRestoreCheckpoint"):
            with self.subTest(method=name):
                body = instructions(self.vitals, name)
                self.assertLess(body.index("callq *0x278(%rax)"), body.index("callq *0x288(%rax)"))
                self.assertNotIn("callq *0x2a8(%rax)", body)
                self.assertNotIn(hex(self.vitals["SetMaxHealth"]), body)


if __name__ == "__main__":
    if not GAME.exists() or not OBJDUMP:
        print("Native checks require the local Steam game copy and llvm-objdump")
        sys.exit(77)
    unittest.main(verbosity=2)

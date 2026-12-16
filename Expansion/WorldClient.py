"""Build the Genesis-local client from this checkout without changing upstream files."""
from pathlib import Path
import re
import sys

projects = Path(__file__).resolve().parents[1] / "projects"
dest = Path(sys.argv[1]).resolve()
if not dest.is_relative_to(Path(__file__).resolve().parent / "build"):
    raise ValueError("Expected the expansion build folder")

def emit(relative, source):
    out = dest / relative
    out.parent.mkdir(parents=True, exist_ok=True)
    data = source.encode("utf-8")
    if not out.exists() or out.read_bytes() != data:
        out.write_bytes(data)

def read(relative):
    return (projects / relative).read_text(encoding="utf-8-sig")

for path in (projects / "Core").rglob("*"):
    if not path.is_file():
        continue
    rel = path.relative_to(projects)
    source = read(rel)
    if path.name != "save_meta.cpp":
        emit(rel, source)

# Standard slots must serialize native data, without attaching the last seed.
meta = "Core/save_meta/save_meta.cpp"
body = read(meta)
line = "utils::ByteStream game_save_data(next::Moon::UberStateValueStore::ToByteArray(this_ptr));"
assert body.count(line) == 1
emit(meta, '#include "WorldRules.h"\n' + body.replace(line,
    'if (!genesis::randomizerRules()) return next::Moon::UberStateValueStore::ToByteArray(this_ptr);\n            ' + line))

# Only registrations made by Randomizer are conditional. Core keeps serving
# saves and controller input. Keep the event bus ABI unchanged across modules.
bus = "Common/event_bus_data.h"
body = read(bus)
line = "event_handlers[id] = handler;"
assert body.count(line) == 1
emit(bus, '#include "WorldRules.h"\n' + body.replace(line, '''event_handlers[id] = [handler](auto&&... args) mutable {
                using Result = decltype(handler(std::forward<decltype(args)>(args)...));
                if (!genesis::randomizerRules()) {
                    if constexpr (std::is_void_v<Result>) return;
                    else return Result{};
                }
                return handler(std::forward<decltype(args)>(args)...);
            };'''))

# In the generated randomizer gameplay sources, leave the game's original
# behavior intact in standard worlds. Never modify the installed DLLs.
signature = re.compile(r'(?m)^[ \t]*IL2CPP_INTERCEPT(_WITH_ORDER)?\s*\(([^()]+)\)\s*\{')
def standard_branch(match):
    parts = [s.strip() for s in match[2].split(',')]
    if match[1]:
        parts.pop(0)
    _, owner, method, *params = parts
    names = [re.search(r'[ *&](\w+)$', p)[1] for p in params if p]
    return match[0] + '\n        if (!genesis::randomizerRules()) return next::' + owner + '::' + method + '(' + ', '.join(names) + ');'

count = 0
for path in (projects / "Randomizer").rglob("*"):
    if not path.is_file() or path.suffix not in {".cpp", ".h", ".hpp", ".proto", ".inl", ".inc", ".txt"}:
        continue
    rel = path.relative_to(projects)
    source = read(rel)
    if path.name == "spawning_and_preloading.cpp":
        # The title scene is shared. Keep the standard prologue intact until
        # the randomizer actually commits to its own start sequence.
        lines = source.splitlines(keepends=True)
        prologue = [line for line in lines if '{"titleScreen (new)", "startGameSequence", "' in line]
        assert len(prologue) == 3
        source = "".join(line for line in lines if line not in prologue)
        names = ", ".join(line.split(", ")[-1].split("}")[0] for line in prologue)
        anchor = "is_starting_game = true;"
        assert source.count(anchor) == 1
        source = source.replace(anchor, anchor + '''
                    auto sequence = il2cpp::unity::get_game_object(action);
                    for (const auto* name : {''' + names + '''}) {
                        auto step = il2cpp::unity::find_child(sequence, name);
                        if (il2cpp::unity::is_valid(step)) il2cpp::unity::destroy_object(step);
                    }''')
    if path.name == "main_menu_seed_info.cpp":
        # A standard world has no seed metadata. Suppress the upstream parse
        # error only when the selected save has been identified as standard.
        original = "void update_text() {"
        assert source.count(original) == 1
        source = '#define GENESIS_WORLD_CLIENT 1\n#include "WorldSlot.h"\n' + source.replace(original, original + '''
            if (genesis::unified()) {
                const auto root = std::filesystem::weakly_canonical(modloader::base_path()).parent_path();
                const auto mode = genesis::inspectSlot(root, SaveSlotsManager::get_CurrentSlotIndex());
                if (mode == genesis::WorldKind::Standard || mode == genesis::WorldKind::Empty) {
                    name_property.set(genesis::worldLabel(mode));
                    description_property.set(mode == genesis::WorldKind::Standard
                        ? "Randomizer off" : "Choose your world settings");
                    return;
                }
            }''')
    if path.suffix == ".cpp":
        expected = len(re.findall(r"(?m)^[ \t]*IL2CPP_INTERCEPT", source))
        source, n = signature.subn(standard_branch, source)
        if expected != n:
            raise ValueError(f"Unrecognized game rule in {rel}")
        count += n
        if n:
            source = '#include "WorldRules.h"\n' + source
    emit(rel, source)
if count < 470:
    raise ValueError("Incomplete randomizer gameplay sources")
print(f"Prepared {count} conditional randomizer rules")

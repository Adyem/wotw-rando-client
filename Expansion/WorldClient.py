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
    if rel.as_posix() == "Core/settings.cpp":
        # A normal focus reload must retain wheel choices. A different world
        # must start with its own preferences, preserving process-wide options.
        source += '''
#include "Campaign.h"
#include "ControllerMode.h"
extern "C" __declspec(dllexport) void GenesisReloadWorldSettings() {
    auto& settings = core::settings::get_settings();
    settings.reload();
    auto clear = [&](const auto& options) {
        for (const auto& opt : options)
            for (const auto* section : {"Flags", "Values"})
                settings.overrides().erase(common::settings::key_t{section, opt.key});
    };
    clear(genesis::mapOptions);
    clear(genesis::playOptions);
    genesis::setControllerMode(core::settings::native_controller_support_enabled());
    modloader::cursor_lock(core::settings::cursor_locked());
}
'''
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
    if rel.as_posix() == "Randomizer/features/secrets.cpp":
        assert source.count("core::settings::show_secrets()") == 1
        source = '#include "SeekerRules.h"\n' + source.replace(
            "core::settings::show_secrets()", "genesis::useSecretSetting() && core::settings::show_secrets()")
    if rel.as_posix() == "Randomizer/game/shops/shop.cpp":
        source += """
// Only surface visible stock from the currently loaded world. Keep hidden offers private.
extern "C" __declspec(dllexport) void GenesisReadOffers(void (*emitOffer)(const char*,const char*,int)) {
    using namespace randomizer::game::shops;
    if(!initialized || !emitOffer)return;
    const auto list=[&](const char* vendor,auto& shop){
        for(auto* item:shop.slots()){
            if(item->visibility!=SlotVisibility::Visible || is_owned(*item))continue;
            const auto title=item->normal.name.get();
            if(!title.empty())emitOffer(vendor,title.c_str(),item->cost.get<int>());
        }
    };
    list("Twillen",twillen_shop());
    list("Opher",opher_shop());
    list("Lupo",lupo_shop());
}
"""
    if rel.as_posix() == "Randomizer/seed/seed.cpp":
        original = 'data->info.areas = read_text_file(modloader::base_path() / "areas.wotw");'
        parse = 'if (!m_last_parser(m_seed_content, m_location_data, data))'
        if source.count(original) != 1 or source.count(parse) != 1:
            raise ValueError("Missing world logic load")
        # Report invalid rule metadata via the normal failed-seed UI.
        source = '#include "EncounterLogic.h"\n' + source.replace(original, """
        bool valid_areas = false;
        try {
            data->info.areas = genesis::encounter::for_seed(
                read_text_file(modloader::base_path() / "areas.wotw"), m_seed_content);
            valid_areas = true;
        } catch (const std::exception&) {
            data->info.parser_error = "Failed to read Genesis combat rules for this seed.";
        }""").replace(parse, 'if (!valid_areas || !m_last_parser(m_seed_content, m_location_data, data))')
    if rel.as_posix() == "Randomizer/seed/items/refill.cpp":
        start = source.index("        const auto refill_both =")
        end = source.index("        const auto actual_type", start)
        source = '#include "WorldRules.h"\n' + source[:start] + '''        const bool header = core::api::uber_states::UberState(4, 150).get<bool>();
        const auto refill_both = header && genesis::refillBoth(header,
            core::api::game::player::is_shard_equipped(app::SpiritShardType__Enum::Recycler));
''' + source[end:]
    if rel.as_posix() == "Randomizer/seed/legacy_parser/parser.cpp":
        # Only the normal offer. parse_shop_icon also changes locked artwork.
        original = "slot->normal.description.set(description);"
        for state in ("normal", "locked", "hidden"):
            setter = f"slot->{state}.name.set(title);"
            assert source.count(setter) == 1
            source = source.replace(setter, f"slot->{state}.name.set(genesis::currentShopTitle(title));")
        assert source.count(original) == 1
        source = '#include "Seed.h"\n' + source.replace(original, '''
                const auto display = genesis::currentShopDescription(description);
                slot->normal.description.set(display);
                if (slot->normal.icon) {
                    const auto path = genesis::shopRewardIcon(display, slot->normal.icon->get_path());
                    if (!path.empty()) {
                        auto icon = core::api::graphics::textures::get_texture(path);
                        if (icon && icon->get()) slot->normal.icon = std::move(icon);
                    }
                }''')
    if rel.as_posix() == "Randomizer/input/sdl_input.cpp":
        # Keep SDL lifetime separate from the selected slot. Only the polling
        # thread opens devices, including when the first slot had SDL disabled.
        first = source.index("        enable_native_controller_support = core::settings::")
        last = source.index("        next::J2i::Net::XInputWrapper::XboxController::PollerLoop", first)
        source = source[:first] + '''        genesis::initializeControllerMode(core::settings::native_controller_support_enabled());
''' + source[last:]
        source = '#include "ControllerMode.h"\n#include <atomic>\n' + source
        source = source.replace("bool enable_native_controller_support = false;", "std::atomic_bool sdlReady{false};")
        source = source.replace("if (enable_native_controller_support) {", "if (sdlReady.exchange(false)) {")
        guard = "if (!enable_native_controller_support) {"
        assert source.count(guard) == 2
        source = source.replace(guard, '''if (genesis::useNativeController()) {
            static const bool initialized = [] {
                if (!SDL_Init(SDL_INIT_GAMEPAD)) {
                    modloader::error("sdl_input", std::format("Failed to initialize SDL, error {}", SDL_GetError()));
                    return false;
                }
                detect_controller();
                sdlReady.store(true);
                return true;
            }();
            (void)initialized;
        }
        if (!genesis::useNativeController() || !sdlReady.load()) {''', 1)
        source = source.replace(guard, "if (!genesis::useNativeController() || !sdlReady.load()) {")
        assert "enable_native_controller_support" not in source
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
    if path.name == "randomizer.cpp":
        # Called from the game's menu update. A local file source reads its
        # content synchronously, so verify the selected file before starting.
        source += '''
extern "C" __declspec(dllexport) bool GenesisLoadLocalSeed(const char* expected, size_t length) {
    try {
        if (!expected || !length) return false;
        randomizer::load_new_game_source();
        const auto source = randomizer::get_new_game_seed_source();
        if (!source) return false;
        const auto [status, content] = source->poll();
        return status == randomizer::seed::SourceStatus::Ready && content &&
               *content == std::string_view(expected, length);
    } catch (...) { return false; }
}
'''
        source = '#include "ControllerMode.h"\n#include <nlohmann/json.hpp>\n' + source
        # A restored world has no parsed seed until FinishedLoadingSave.
        check = "if (reach_check_in_progress || !core::api::game::in_game())"
        assert source.count(check) == 1
        source = source.replace(check, "if (reach_check_in_progress || !core::api::game::in_game() || randomizer_seed.info().content.empty())")
        read_seed = "randomizer_seed.read(seed_save_data->seed_content, seed::legacy_parser::parse, show_message);"
        assert source.count(read_seed) == 1
        source = source.replace(read_seed, read_seed + '''
            modloader::info("Genesis", std::format("Restored seed bytes {} parsed {}", seed_save_data->seed_content.size(), randomizer_seed.info().content.size()));
            const auto directory = modloader::base_path();
            if (std::getenv("GENESIS_REVIEW") && std::filesystem::exists(directory / "switch.flag")) {
                std::ofstream(directory / "parsed-seed.txt", std::ios::binary) << randomizer_seed.info().content;
                std::ofstream(directory / "loaded-options.txt") << core::settings::enable_minimap() << ' ' << core::settings::camera_shake_intensity();
                using namespace core::settings;
                nlohmann::json snapshot;
                snapshot["Flags"] = {
                    {"EnableMinimap", enable_minimap()}, {"WorldMapEnabled", world_map_enabled()},
                    {"SelectInLogicFilterByDefault", start_in_logic_filter()}, {"AlwaysShowWarps", always_show_warps()},
                    {"AlwaysShowKeystones", always_show_keystones()}, {"AlwaysShowKeystoneDoors", always_show_keystone_doors()},
                    {"HideQuestFilter", hide_quest_filter()}, {"HideWarpFilter", hide_warp_filter()},
                    {"HideCollectableFilter", hide_collectible_filter()}, {"DisableShowSecrets", !show_secrets()},
                    {"DisableAutoaim", !autoaim()}, {"InvertSwim", invert_swim()},
                    {"GrappleMouseControl", grapple_mouse_control()}, {"BurrowMouseControl", burrow_mouse_control()},
                    {"WaterDashMouseControl", water_dash_mouse_control()}, {"HybridMouseControl", hybrid_mouse_control()},
                    {"CursorLock", cursor_locked()}, {"NativeControllerSupportEnabled", native_controller_support_enabled()},
                    {"BoringMoney", use_default_currency_name()}
                };
                snapshot["Values"] = {{"CameraShakeIntensity", camera_shake_intensity()},
                    {"MapPanSpeed", map_pan_speed()}, {"MapIconTransparency", map_icon_transparency()}};
                snapshot["ControllerMode"] = genesis::useNativeController();
                snapshot["CursorConfined"] = modloader::cursor_lock();
                std::ofstream(directory / "loaded-client.json") << snapshot;
                // Exercise the wheel's override path. The next seed has the opposite value.
                if (std::filesystem::exists(directory / "second-seed.flag"))
                    core::settings::enable_minimap(core::settings::enable_minimap());
            }''')
    if path.name == "main_menu_seed_info.cpp":
        # The transparent settings view needs no gradient. Its old sprite
        # outlived its Unity parent when vanilla skipped title unload events.
        first = source.index("                    sprite = std::make_unique<core::api::graphics::Sprite>(online_group);")
        last = source.index("                    easy_mode_menu_item_handle =", first)
        source = source[:first] + source[last:]
        source = source.replace("        std::unique_ptr<core::api::graphics::Sprite> sprite;", "")
        source = source.replace("                    sprite = nullptr;", "")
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
        # Local worlds already list the actual seed, logic and goals in the
        # fading Continue panel. Keep the slug, network details and errors.
        original = "                const auto meta = seed_metadata.value();"
        assert source.count(original) == 1
        source = source.replace(original, original + '''
                if (genesis::unified() && current_seed_source &&
                    !current_seed_source->get_server_connection().has_value()) {
                    description_property.set(meta.slug.empty() ? std::string{} :
                        std::format("Slug: <hex_9ee2f7ff>{}</>", meta.slug));
                    return;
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

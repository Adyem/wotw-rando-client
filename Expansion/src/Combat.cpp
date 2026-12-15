#include "Genesis.h"
#include <Modloader/app/methods/MeleeWeaponSword.h>
#include <Modloader/app/methods/UnityEngine/Renderer.h>
#include <Modloader/app/methods/UnityEngine/Material.h>
#include <Modloader/app/methods/Moon/DamageReceiver.h>
#include <Modloader/app/methods/Moon/EnemyEntity.h>
#include <Modloader/app/methods/SeinDamageReciever.h>
#include <Modloader/app/methods/GameController.h>
#include <Modloader/app/methods/Game/UI.h>
#include <Modloader/app/methods/UnityEngine/Time.h>
#include <Modloader/modloader.h>
#include <fstream>
#include <cstdlib>

namespace {
    genesis::Effects<const void*> effects;
    genesis::Build active;
    bool enabled = false;
    const void* resolving = nullptr;

    // Tint only the material instance of the game's own sword. Never edit a shared asset.
    namespace Material = app::classes::UnityEngine::Material;
    struct Tint { app::Material* instance; app::Color original; app::Color applied; };
    std::unordered_map<app::MeleeWeaponSword*, Tint> tints;

    void restore(app::MeleeWeaponSword* sword) {
        auto record = tints.extract(sword);
        if (!record) return;
        auto& tint = record.mapped();
        auto* renderer = sword->fields.SwordRenderer;
        if (!renderer || !il2cpp::unity::is_valid(renderer)) return;
        auto* material = app::classes::UnityEngine::Renderer::GetSharedMaterial(renderer);
        if (!material || material != tint.instance || !il2cpp::unity::is_valid(material)) return;
        auto color = Material::get_color(material);
        // Keep any animated fade. Do not overwrite another effect's new RGB.
        if (color.r == tint.applied.r && color.g == tint.applied.g && color.b == tint.applied.b) {
            tint.original.a = color.a;
            Material::set_color(material, tint.original);
        }
    }

    IL2CPP_INTERCEPT(void, MeleeWeaponSword, ShowSword, app::MeleeWeaponSword* self) {
        restore(self);
        next::MeleeWeaponSword::ShowSword(self);
        auto* renderer = self->fields.SwordRenderer;
        if (!enabled || !renderer || !il2cpp::unity::is_valid(renderer)) return;
        auto* shared = app::classes::UnityEngine::Renderer::GetSharedMaterial(renderer);
        if (!shared || !Material::HasProperty_2(shared, il2cpp::string_new("_Color"))) {
            static bool logged = false;
            if (!logged) modloader::info("Genesis", "Sword shader lacks _Color. Keeping original.");
            logged = true;
            return;
        }
        auto* instance = app::classes::UnityEngine::Renderer::GetMaterial(renderer);
        if (!instance) return;
        auto original = Material::get_color(instance);
        const auto color = active.affinity == "ember" ? app::Color{1.f, .28f, .05f, original.a}
                         : active.affinity == "umbral" ? app::Color{.64f, .26f, 1.f, original.a}
                         : app::Color{1.f, .85f, .39f, original.a};
        Material::set_color(instance, color);
        tints[self] = { instance, original, Material::get_color(instance) };
        static bool logged = false;
        if (!logged) modloader::info("Genesis", "Applied native SwordRenderer tint");
        logged = true;
    }
    IL2CPP_INTERCEPT(void, MeleeWeaponSword, HideSword, app::MeleeWeaponSword* self) {
        restore(self);
        next::MeleeWeaponSword::HideSword(self);
    }
    IL2CPP_INTERCEPT(void, MeleeWeaponSword, OnDisable, app::MeleeWeaponSword* self) {
        restore(self);
        next::MeleeWeaponSword::OnDisable(self);
    }
    IL2CPP_INTERCEPT(void, MeleeWeaponSword, OnDestroy, app::MeleeWeaponSword* self) {
        tints.erase(self);
        next::MeleeWeaponSword::OnDestroy(self);
    }

    // Developer builds only. Do not read campaign data or grant game abilities.
    auto configure = modloader::event_bus().register_handler(ModloaderEvent::GameReady, [](auto) {
        const auto* path = std::getenv("GENESIS_PRACTICE");
        if (!path || !*path) return;
        try {
            auto data = genesis::Json::parse(std::ifstream(modloader::base_path() / "practice.json"));
            auto catalog = genesis::Json::parse(std::ifstream(modloader::base_path() / "skills.json"));
            if (data.at("schema") != 1 || data.at("slots").size() != 4) throw std::invalid_argument("format");
            genesis::Build draft{data.at("slots").get<genesis::Slots>(), data.at("affinity").get<std::string>(),
                                 data.at("recovery").get<bool>()};
            genesis::Access sandbox{genesis::Place::well, false, {"radiant","ember","umbral","edge.recovery"}};
            for (auto& [id, skill] : catalog.items())
                if (skill.at("available").get<bool>()) sandbox.unlocked.insert(id);
            auto error = genesis::apply(active, draft, sandbox, catalog);
            if (!error.empty()) throw std::invalid_argument(error);
            enabled = active.equipped("edge");
            modloader::info("Genesis", enabled ? "Practice Edge " + active.affinity : "Practice Edge unequipped");
        } catch (const std::exception& e) {
            modloader::info("Genesis", std::string("Practice disabled: ") + e.what());
        }
    });

    IL2CPP_INTERCEPT(void, GameController, FixedUpdate, app::GameController* self) {
        next::GameController::FixedUpdate(self);
        if (!enabled) return;
        auto* menu = app::classes::Game::UI::get_Menu();
        effects.advance(app::classes::UnityEngine::Time::get_fixedDeltaTime(), menu && menu->fields.m_isPaused);
    }

    IL2CPP_INTERCEPT(app::DamageResult, Moon::DamageReceiver, ResolveDamage,
                     app::DamageReceiver* self, app::Damage* hit) {
        auto* enemy = self->fields.m_enemyEntity;
        if (!enabled || resolving || !enemy || !hit || !(hit->fields.m_amount > 0))
            return next::Moon::DamageReceiver::ResolveDamage(self, hit);
        const auto kind = hit->fields.m_damageType;
        // Limit the initial experiment to direct hits. Leave companion and periodic damage alone.
        using Type = app::DamageType__Enum;
        if (kind != Type::Sword && kind != Type::Bow && kind != Type::Hammer)
            return next::Moon::DamageReceiver::ResolveDamage(self, hit);
        auto amount = hit->fields.m_amount;
        hit->fields.m_amount *= static_cast<float>(effects.multiplier(enemy));
        resolving = enemy;
        auto result = next::Moon::DamageReceiver::ResolveDamage(self, hit);
        hit->fields.m_amount = amount;
        if (resolving && result.AmountReceived > 0) effects.landed(enemy, active, kind == Type::Sword);
        resolving = nullptr;
        return result;
    }

    IL2CPP_INTERCEPT(void, SeinDamageReciever, OnRecieveDamage, app::SeinDamageReciever* self, app::Damage* hit) {
        auto* owner = enabled && hit ? hit->fields.DamageOwner : nullptr;
        if (!owner || !owner->fields.m_Entity) return next::SeinDamageReciever::OnRecieveDamage(self, hit);
        auto amount = hit->fields.m_amount;
        hit->fields.m_amount *= static_cast<float>(effects.multiplier(owner->fields.m_Entity, true));
        next::SeinDamageReciever::OnRecieveDamage(self, hit);
        hit->fields.m_amount = amount;
    }
    IL2CPP_INTERCEPT(void, Moon::EnemyEntity, OnDisable, app::EnemyEntity* self) {
        if (resolving == self) resolving = nullptr;
        effects.forget(self);
        next::Moon::EnemyEntity::OnDisable(self);
    }
    IL2CPP_INTERCEPT(void, Moon::EnemyEntity, OnDied, app::EnemyEntity* self, app::DamageResult result) {
        if (resolving == self) resolving = nullptr;
        effects.forget(self);
        next::Moon::EnemyEntity::OnDied(self, result);
    }
    IL2CPP_INTERCEPT(void, SeinDamageReciever, OnKill, app::SeinDamageReciever* self, app::Damage* hit) {
        resolving = nullptr;
        effects.clear();
        next::SeinDamageReciever::OnKill(self, hit);
    }
}

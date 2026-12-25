#include <Modloader/app/methods/UnityEngine/Screen.h>
#include <Modloader/app/methods/SeinBowAttack.h>
#include <Modloader/app/methods/SeinAbilityRestrictZone.h>
#include <Modloader/app/methods/InstantiateUtility.h>
#include <Modloader/app/methods/InstantLoadScenesController.h>
#include <Modloader/app/types/InstantLoadScenesController.h>
#include <Modloader/app/types/ScenesManager.h>
#include <Modloader/app/methods/ScenesManager.h>
#include <Modloader/app/methods/UnityEngine/ScreenCapture.h>
#include <Modloader/app/methods/UnityEngine/Application.h>
#include "Seed.h"
#include "ReviewPreferences.h"
#include "WorldPreferences.h"
#include "Checkout.h"
#include "ProjectileVariants.h"
#include "Elemental.h"
#include <Modloader/app/types/Damage.h>
#include <Modloader/app/methods/CharacterPlatformMovement.h>
#include <Modloader/app/methods/PlatformMovement.h>
#include <Modloader/app/methods/UnityEngine/Rigidbody.h>
#include <Modloader/app/methods/UnityEngine/Physics.h>
#include <Modloader/app/types/Collider.h>
#include <Modloader/app/structs/SeinController.h>
#include "WindRules.h"
#include "Shield.h"
#include <Modloader/app/methods/SeinSpells.h>
#include <Modloader/app/methods/Moon/Wwise/Wwise.h>
#include <Modloader/app/methods/Moon/Wwise/WwiseEventSystem.h>
#include <Modloader/app/methods/UnityEngine/LayerMask.h>
#include "Generator.h"
#include <Modloader/app/methods/CleverMenuItem.h>
#include <Modloader/app/types/CleverMenuItem.h>
#include <Modloader/app/methods/Moon/UberStateCollection.h>
#include <Modloader/app/methods/Moon/SerializedBooleanUberState.h>
#include <Modloader/app/types/SerializedBooleanUberState.h>
#include <Modloader/app/methods/Moon/SerializedIntUberState.h>
#include <Modloader/app/types/SerializedIntUberState.h>
#include <Modloader/app/types/UberID.h>
#include "Campaign.h"
#include "WorldTemplates.h"
#include "IconTint.h"
#include <Modloader/app/types/SpellUIBindingItem.h>
#include <Modloader/app/types/SpellUIItem.h>
#include <Modloader/app/methods/SpellUIItem.h>
#include <chrono>
#include "Forge.h"
#include "LightGrant.h"
#include "WorldSlot.h"
#ifdef GENESIS_WORLD_CLIENT
#include "WorldRules.h"
#include "SeekerRules.h"
#endif
#include <Modloader/app/methods/SeinInventory.h>
#include <Modloader/app/methods/Moon/uberSerializationWisp/PlayerUberStateInventory.h>
#include <Modloader/app/methods/SpiritShardsShopScreen.h>
#include <Modloader/app/methods/SeinInteraction.h>
#include <Modloader/app/types/ShardTraderEntity.h>
#include <Modloader/app/types/ShardTraderNPC.h>
#include <Modloader/app/types/SpiritShardsShopScreen.h>
#include <Modloader/app/types/SpellUIExperience.h>
#include <Modloader/app/types/UI.h>
#include <Modloader/app/methods/SpellUIExperience.h>
#include <Modloader/app/methods/EquipmentRadialSelection.h>
#include <Modloader/app/methods/EquipmentWheel.h>
#include <Modloader/app/methods/Moon/uberSerializationWisp/PlayerUberStateInventory_InventoryItem.h>
#include <Modloader/app/types/PlayerUberStateInventory_InventoryItem.h>
#include <Modloader/app/methods/SeinChargeJump.h>
#include <Modloader/app/methods/GameWorld.h>
#include <Modloader/app/structs/PlayerUberStateShards_Shard.h>
#include <Modloader/app/types/BreakableWallLogic.h>
#include <Modloader/app/structs/BreakableWallLogic.h>
#include <Modloader/app/methods/Moon/SerializedByteUberState.h>
#include <Modloader/app/types/SerializedByteUberState.h>
#include <Modloader/app/methods/UnityEngine/Collider.h>
#include "Seeker.h"
#include <Modloader/app/methods/SeinLevel.h>
#include <Modloader/app/methods/MenuScreenManager.h>
#include "Progress.h"
#include <Modloader/app/methods/EntityPlaceholder.h>
#include <Modloader/app/methods/HealthBar.h>
#include <Modloader/app/methods/CrabEntity.h>
#include <Modloader/app/methods/LizardEntity.h>
#include <Modloader/app/methods/SavePedestal.h>
#include <Modloader/app/methods/RestoreCheckpointController.h>
#include <Modloader/app/methods/PlayerSpiritShards.h>
#include <Modloader/app/types/ShrineCombat.h>
#include <Modloader/app/methods/ShrineCombat.h>
#include <Modloader/app/methods/BossHealthbar.h>
#include <Modloader/app/methods/BossHealthbar2.h>
#include <Modloader/app/types/UI.h>
#include <Modloader/app/structs/SeinUI.h>
#include "CombatLock.h"
#include "StunLimit.h"
#include <Modloader/app/types/CollectablePlaceholder.h>
#include <Modloader/app/methods/CollectablePlaceholder.h>
#include <Modloader/app/types/ShardSlotUpgradePickup.h>
#include <Modloader/app/structs/ShrineCombat.h>
#include <Modloader/app/structs/PlayerUberStateShards.h>
#include <Modloader/app/methods/SeinSpiritMagnet.h>
#include <Modloader/app/methods/SeinDoubleJump.h>
#include <Modloader/app/methods/SeinBashAttack.h>
#include <Modloader/app/methods/SeinDashNew.h>
#include <Modloader/app/methods/SeinSpiritLeashAbility.h>
#include <Modloader/app/methods/SeinPickupProcessor.h>
#include <Modloader/app/methods/SaveSlotsManager.h>
#include <Modloader/app/methods/Moon/Timeline/MoonTimeline.h>
#include <Modloader/app/types/EnemyEntity.h>
#include "Genesis.h"
#include "ReviewPlan.h"
#include <Modloader/app/methods/UnityEngine/Object.h>
#include <Modloader/app/types/DamageReceiver.h>
#include <Modloader/app/methods/TitleScreenManager.h>
#include <Modloader/app/methods/UISoundSettingsAsset.h>
#include <Modloader/app/types/TitleScreenManager.h>
#include <Modloader/app/methods/LegacyTransparencyAnimator.h>
#include <Modloader/app/methods/MoonTimelineUiFader.h>
#include <Modloader/app/methods/Moon/Timeline/MoonTimeline.h>
#include <Modloader/app/methods/TitleScreenPressStartLogic.h>
#include <Modloader/app/methods/SaveSlotsUI.h>
#include <Modloader/app/methods/SaveSlotUI.h>
#include <Modloader/app/methods/MessageBox.h>
#include <Modloader/app/methods/NPCMessageBox.h>
#include <Modloader/app/types/NPCMessageBox.h>
#include <Modloader/app/methods/InteractiveMessageBox.h>
#include <Modloader/app/types/InteractiveMessageBox.h>
#include <Modloader/app/types/Input_Cmd.h>
#include <filesystem>
#include "Regen.h"
#include "HealthTrace.h"
#include <Modloader/app/methods/UnityEngine/Collider.h>
#include <Modloader/app/methods/InstantiateUtility.h>
#include <Modloader/app/methods/UnityEngine/Light.h>
#include <Modloader/app/types/Light.h>
#include <Modloader/app/methods/SeinMeditateSpell.h>
#include <Modloader/app/methods/Core/Input.h>
#include <Modloader/app/methods/PlayerInput.h>
#include <Modloader/app/methods/MenuTabManager.h>
#include <Modloader/app/types/MenuTabManager.h>
#include <Modloader/app/methods/SmartInput/CompoundButtonInput.h>
#include <Modloader/app/methods/SmartInput/CompoundAxisInput.h>
#include <Modloader/app/methods/UnityEngine/GUIStyle.h>
#include <Modloader/app/methods/UnityEngine/GUISkin.h>
#include <Modloader/app/methods/SeinHealthController.h>
#include <Modloader/app/methods/SeinEnergy.h>
#include <Modloader/app/structs/HammerTrail.h>
#include <Modloader/app/types/Renderer.h>
#include <Modloader/app/types/ParticleSystem.h>
#include <Modloader/app/methods/UnityEngine/ParticleSystem.h>
#include <Modloader/app/methods/UnityEngine/Material.h>
#include <Modloader/app/methods/UnityEngine/Component.h>
#include <Modloader/app/methods/UnityEngine/GameObject.h>
#include <Modloader/app/methods/Damage.h>
#include <Modloader/app/methods/Game/Attacking_DamageDisplayText.h>
#include <Modloader/app/methods/MeleeComboMove.h>
#include <Modloader/app/methods/MeleeComboMoveSword.h>
#include <Modloader/app/methods/SeinCharacter.h>
#include <Modloader/app/methods/UnityEngine/Transform.h>
#include <Modloader/app/types/Texture2D.h>
#include <Modloader/app/types/Byte.h>
#include <Modloader/app/types/Font.h>
#include <Modloader/app/methods/UnityEngine/Resources.h>
#include <Modloader/app/types/MeleeWeaponTorch.h>
#include <Modloader/app/types/FireStick.h>
#include <Modloader/app/methods/MeleeWeaponTorch.h>
#include <Modloader/app/methods/DealDamageOverTime.h>
#include <Modloader/app/methods/SeinHold.h>
#include <Modloader/app/methods/FireStick.h>
#include <Modloader/app/methods/HoldableRigidBody.h>
#include <Modloader/app/methods/MeleeWeapon.h>
#include <Modloader/app/methods/MeleeComboMoveTorch.h>
#include <Modloader/app/types/MeleeComboMoveTorch.h>
#include <Modloader/app/methods/Moon/Timeline/TimelineEntity.h>
#include <Modloader/app/methods/Moon/AnimationPlayer.h>
#include <Modloader/app/methods/Core/Sound.h>
#include <Modloader/app/types/SpellSettings.h>
#include <Modloader/app/structs/SpellIconsCollection_Icons__Boxed.h>
#include <Modloader/app/types/EquipmentWheel.h>
#include <Modloader/app/methods/EquipmentWheelUIDetails.h>
#include <Modloader/app/types/MessageBox.h>
#include <Core/api/system/message_provider.h>
#include <Modloader/app/methods/CleverMenuItemSelectionManager.h>
#include <Modloader/app/types/MoonAnimation.h>
#include <Modloader/app/methods/SeinComboHandler.h>
#include <Modloader/app/methods/Moon/MoonAnimator.h>
#include <Modloader/app/methods/UnityEngine/ImageConversion.h>
#include <Modloader/app/methods/MeleeWeaponHammer.h>
#include <Modloader/app/methods/MeleeComboMoveHammer.h>
#include <Modloader/app/methods/MeleeComboMoveHammerSimple.h>
#include <Modloader/app/methods/MeleeComboMoveHammerChargeable.h>
#include <Modloader/app/methods/SeinSpiritSpearSpell.h>
#include <Modloader/app/methods/EntityTargetting.h>
#include <Modloader/app/types/EntityTargetting.h>
#include <Modloader/app/methods/BowArrow.h>
#include <Modloader/app/methods/SpiritGrenade.h>
#include <Modloader/app/methods/ChakramProjectile.h>
#include <Modloader/app/methods/SeinBlazeSpell.h>
#include <Modloader/app/methods/SpiritTurret.h>
#include <Modloader/app/methods/SpiritFlameProjectile.h>
#include <Modloader/app/methods/SpiritSentry.h>
#include <Modloader/app/methods/MeleeWeaponSword.h>
#include <Modloader/app/methods/UnityEngine/Renderer.h>
#include <Modloader/app/methods/UberShaderAPI.h>
#include <Modloader/app/types/Characters.h>
#include <Modloader/app/types/UI_Cameras.h>
#include <Modloader/app/methods/GameplayCamera.h>
#include <Modloader/app/methods/PlayerAbilities.h>
#include <Modloader/app/methods/SpellInventory.h>
#include <Modloader/app/methods/Grdk/Wrapper.h>
#include <Modloader/app/methods/Moon/DamageReceiver.h>
#include <Modloader/app/methods/Moon/EnemyEntity.h>
#include <Modloader/app/methods/MantisGrayboxEntity.h>
#include <Modloader/app/methods/Moon/Entity.h>
#include <Modloader/app/methods/Moon/Vitals.h>
#include <Modloader/app/methods/DamageDealer.h>
#include <Modloader/app/methods/SeinDamageReciever.h>
#include <Modloader/app/methods/GameController.h>
#include <Modloader/app/types/GameController.h>
#include <Modloader/app/methods/ActionSequence.h>
#include <Modloader/app/types/ActionSequence.h>
#include <Modloader/app/methods/Game/UI.h>
#include <Modloader/app/methods/UnityEngine/Time.h>
#include <Modloader/modloader.h>
#include <fstream>
#include <cstdlib>

namespace {
    genesis::Effects<const void*> effects;
    struct SealBounds {float dx,dy,rx,ry;};
    std::unordered_map<const void*,SealBounds> seals;
    genesis::Build active;
    using Weapon=genesis::Weapon;
    using Affinity=genesis::Affinity;
    genesis::Arsenal arsenal;
    genesis::ProjectileVariants projectiles;
    thread_local bool sentryImpact=false;
    thread_local bool burstImpact=false;
    app::FireStick* permanentStick=nullptr;
    bool using_permanent_torch();
    Weapon attack_source(app::Damage* hit){
        using D=app::DamageType__Enum;
        using A=app::AbilityType__Enum;
        switch(hit->fields.m_damageType){
            case D::Chakram:return Weapon::Star;
            case D::Blaze:return Weapon::Blaze;
            case D::TorchStick:case D::IgnitedTorchStickRed:case D::IgnitedTorchStickBlue:
                if(using_permanent_torch())return Weapon::Torch;
                break;
            case D::Sword:return Weapon::Edge;
            case D::Hammer:return Weapon::Hammer;
            case D::ChargeShot:case D::Bow:return Weapon::Arc;
            case D::LightSpear:case D::SpiritSpear:return Weapon::Spike;
            case D::SpiritSentry:return Weapon::Sentry;
            case D::Grenade:
                if(burstImpact || hit->fields.m_abilityType==A::Grenade)return Weapon::Burst;
                break;
            case D::SpiritFlame:
                if(sentryImpact || hit->fields.m_abilityType==A::TurretSpell)return Weapon::Sentry;
                break;
            case D::Projectile:case D::Explosion:
                if(burstImpact)return Weapon::Burst;
                switch(hit->fields.m_abilityType){
                    case A::Grenade:return Weapon::Burst;
                    case A::SpiritSentrySpell:case A::TurretSpell:return Weapon::Sentry;
                    case A::SpiritSpearSpell:case A::LightSpearSpell:return Weapon::Spike;
                    case A::Bow:case A::BowCharge:return Weapon::Arc;
                    default:break;
                }
            default:break;
        }
        return Weapon::Count;
    }
    bool enabled = false,inWorld=false;
    bool stock = true;
    #include "ReviewStart.inl"
    void impact(app::Vector3 point);
    genesis::WindAttempts windAttempts;
    void start_wind(Weapon w,std::uintptr_t id=0,float duration=-1){
        if(enabled && inWorld && arsenal.get(w).element==Affinity::Wind)
            windAttempts.begin(w,id,app::classes::UnityEngine::Time::get_time(),duration);
    }
    void strike_wind(Weapon w){
        windAttempts.strike(w,app::classes::UnityEngine::Time::get_time(),app::classes::UnityEngine::Time::get_fixedDeltaTime());
    }
    void end_wind(Weapon w,std::uintptr_t id=0){
        if(!windAttempts.pending.empty())windAttempts.finish(w,id,app::classes::UnityEngine::Time::get_time());
    }
    thread_local std::uintptr_t windSource=0;
    void combat_action();
    void hammer_contact(app::Vector3 point);
    void spear_contact(app::Vector3 point);
    void sentry_crystal(app::Vector3 point);
    void arrow_release(app::BowArrow* self,bool charged);
    void hammer_speed(app::MoonTimeline* timeline,bool prepare);
    void restore_hammer();
    thread_local app::BowArrow* collidingArrow=nullptr;
    bool captureSwing = false;
    struct SwingSample {
        bool record=false;
        float start=0, segment=-1, end=-1, length=0, damage=0, radius=0;
        float delivered=0;
        int contacts=0, hits=0;
        bool ground=false, groundBurst=false, hitTinted=false;
        app::GameObject* lastHit=nullptr;
        app::GameObject* lastSurface=nullptr;
        app::MeleeComboMoveSword* move=nullptr;
        std::string mode;
    };
    SwingSample sample;
    IL2CPP_INTERCEPT(void, MeleeComboMoveSword, EnterMove, app::MeleeComboMoveSword* self) {
        if(enabled) {
            sample={};
            combat_action();
            sample.move=self;
            start_wind(Weapon::Edge);
            // Latch the manual request before drawing consumes it.
            sample.record=review::running || captureSwing;
            if(sample.record){
                sample.mode=stock?"stock":active.affinity;
                sample.start=app::classes::UnityEngine::Time::get_time();
            }
            sample.ground=self->fields.IsGroundMove;
            if(review::running){
                if(sample.ground) ++review::ground; else ++review::air;
                review::note(sample.ground?"swing,ground":"swing,air");
            }
        }
        next::MeleeComboMoveSword::EnterMove(self);
        if(sample.record && sample.move==self) sample.damage=app::classes::MeleeComboMoveSword::get_EffectiveDamage(self);
    }
    IL2CPP_INTERCEPT(void, MeleeComboMoveSword, BeginAttackSegment, app::MeleeComboMoveSword* self) {
        if(sample.record && sample.move==self) sample.segment=app::classes::UnityEngine::Time::get_time()-sample.start;
        next::MeleeComboMoveSword::BeginAttackSegment(self);
        if(sample.move==self)strike_wind(Weapon::Edge);
    }
    IL2CPP_INTERCEPT(void, MeleeComboMoveSword, EndAttackSegment, app::MeleeComboMoveSword* self) {
        if(sample.record && sample.move==self) sample.end=app::classes::UnityEngine::Time::get_time()-sample.start;
        next::MeleeComboMoveSword::EndAttackSegment(self);
    }
    IL2CPP_INTERCEPT(void, MeleeComboMoveSword, ExitMove, app::MeleeComboMoveSword* self) {
        next::MeleeComboMoveSword::ExitMove(self);
        if(sample.move!=self) return;
        sample.move=nullptr;
        if(!sample.record)return;

        auto path=modloader::base_path() / "SwingSamples.csv";
        std::ofstream out(path,std::ios::app);
        out.seekp(0,std::ios::end);
        if(out.tellp()==0) out<<"mode,ground,effective_damage,startup_s,segment_end_s,move_s,peak_length_units,radius_units,collision_callbacks,enemy_hits,enemy_damage\n";
        out<<sample.mode<<','<<sample.ground<<','<<sample.damage<<','<<sample.segment<<','<<sample.end<<','
           <<app::classes::UnityEngine::Time::get_time()-sample.start<<','<<sample.length<<','<<sample.radius
           <<','<<sample.contacts<<','<<sample.hits<<','<<sample.delivered<<'\n';
    }

    const void* resolving = nullptr;

    // Use the same per-renderer shader controls as the game.
    namespace Shader = app::classes::UberShaderAPI;
    constexpr auto mainColor = app::UberShaderProperty_Color__Enum::MainColor;
    // Each move can spawn a separate ribbon and a detached shockwave.
    // Work on their live instances only, never on the shared ShockWave prefab.
    struct SlashTint { GCHandleId handle; app::Color original, applied; float until; Weapon weapon; Affinity element; bool projectile; };
    std::unordered_map<app::Renderer*,SlashTint> slashes;
    void update_slashes(float now,bool all) {
        using namespace app::classes::UnityEngine;
        for(auto it=slashes.begin();it!=slashes.end();) {
            auto& rec=it->second;
            auto* r=reinterpret_cast<app::Renderer*>(il2cpp::gchandle_target(rec.handle));
            if(r && il2cpp::unity::is_valid(r)) {
                auto* go=Component::get_gameObject(reinterpret_cast<app::Component_1*>(r));
                auto c=Shader::GetColor_1(r,mainColor);
                bool ours=c.r==rec.applied.r && c.g==rec.applied.g && c.b==rec.applied.b;
                if(!all && (rec.projectile || arsenal.get(rec.weapon).element==rec.element) && now<rec.until && go && GameObject::get_activeInHierarchy(go)) {
                    if(!ours) {
                        rec.original=c;
                        rec.applied.a=c.a;
                        Shader::SetColor_1(r,mainColor,rec.applied);
                    }
                    ++it;
                    continue;
                }
                if(ours) {
                    rec.original.a=c.a;
                    Shader::SetColor_1(r,mainColor,rec.original);
                }
            }
            il2cpp::gchandle_free(rec.handle);
            it=slashes.erase(it);
        }
    }
    bool lingering(Weapon w);
    void aim_practice_spear(app::SeinSpiritSpearSpell* spell);
    #include "WeaponColors.inl"
    void color_slash(app::Component_1* part,const char* kind,bool) {
        color_component(Weapon::Edge,part,kind,.46f);
    }
    IL2CPP_INTERCEPT(void, MeleeComboMoveSword, SpawnEffects, app::MeleeComboMoveSword* self) {
        next::MeleeComboMoveSword::SpawnEffects(self);
        if(!enabled || stock || self!=sample.move) return;
        color_slash(reinterpret_cast<app::Component_1*>(self->fields.m_currentTrail),"trail",sample.ground);
        color_slash(reinterpret_cast<app::Component_1*>(self->fields.m_currentShockwaveTransform),"wave",sample.ground);
    }
    void release_effects(float now, bool all) {
        update_slashes(now,all);
    }
    void tint_contact(app::GameObject* go) {
        if(!go || !il2cpp::unity::is_valid(go) || !app::classes::UnityEngine::GameObject::get_activeInHierarchy(go)) return;
        auto* root=app::classes::UnityEngine::GameObject::get_transform(go);
        color_slash(reinterpret_cast<app::Component_1*>(root),"impact",sample.ground);
    }

    struct Tint { app::Renderer* instance; app::Color original; app::Color applied; };
    std::unordered_map<app::MeleeWeaponSword*, Tint> tints;

    void restore(app::MeleeWeaponSword* sword) {
        auto record = tints.extract(sword);
        if (!record) return;
        auto& tint = record.mapped();
        auto* renderer = sword->fields.SwordRenderer;
        if (!renderer || !il2cpp::unity::is_valid(renderer)) return;
        if (renderer != tint.instance) return;
        auto color = Shader::GetColor_1(renderer, mainColor);
        // Keep any animated fade. Do not overwrite another effect's new RGB.
        if (tint.applied.r < 0) return;
        if (color.r == tint.applied.r && color.g == tint.applied.g && color.b == tint.applied.b) {
            tint.original.a = color.a;
            Shader::SetColor_1(renderer, mainColor, tint.original);
        }
    }

    IL2CPP_INTERCEPT(void, MeleeWeaponSword, ShowSword, app::MeleeWeaponSword* self) {
        restore(self);
        next::MeleeWeaponSword::ShowSword(self);
        auto* renderer = self->fields.SwordRenderer;
        if (!enabled || !renderer || !il2cpp::unity::is_valid(renderer)) return;
        auto original = Shader::GetColor_1(renderer, mainColor);
        if(stock) {
            tints[self]={renderer,original,{-1,0,0,0}};
            return;
        }
        const auto color = active.affinity == "ember" ? app::Color{1.65f, .94f, .51f, original.a}
                         : active.affinity == "frost" ? app::Color{.32f,1.35f,1.8f,original.a}
                         : active.affinity == "wind" ? app::Color{.15f,1.52f,.62f,original.a}
                         : active.affinity == "storm" ? app::Color{.12f,.58f,1.8f,original.a}
                         : active.affinity == "umbral" ? app::Color{.64f, .26f, 1.f, original.a}
                         : weapon_color(Affinity::Radiant,original.a);
        Shader::SetColor_1(renderer, mainColor, color);
        tints[self] = { renderer, original, Shader::GetColor_1(renderer, mainColor) };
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

    // The exported profile selects practice rules. Only F4 grants abilities in the local practice slot.
    auto configure = modloader::event_bus().register_handler(ModloaderEvent::GameReady, [](auto) {
        const auto* path = std::getenv("GENESIS_PRACTICE");
        if (!genesis::steamRelease() && (!path || !*path)) return;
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

    using Regen=genesis::Regen;
    Regen regen;
    app::SeinCharacter* regen_player();
    genesis::Barrier barrier;
    bool testBarrier=false;
    void barrier_contact(app::Damage* hit);
    void tick_barrier(app::GameController*,float);
    void combat_action(){
        if(!enabled)return;
        regen.action();
        if(auto amount=barrier.energy(false);amount>0)
            if(auto* p=regen_player();p && p->fields.Energy)app::classes::SeinEnergy::Gain(p->fields.Energy,amount);
    }
    bool regenHeld=false,wheelHeld=false;
    bool nativePress=false,nativeHold=false;
    constexpr const char* noCast="Last cast    /    None";
    std::string lastCast=noCast;
    using Slot=app::SpellInventory_Binding__Enum;
    Slot regen_binding(app::SeinCharacter* p){
        if(!p || !p->fields.PlayerSpells) return Slot::None;
        auto* spells=p->fields.PlayerSpells;
        constexpr auto item=app::EquipmentType__Enum::Spell_Meditate;
        if(!app::classes::SpellInventory::IsItemBound(spells,item)) return Slot::None;
        return app::classes::SpellInventory::GetItemBinding_1(spells,item);
    }
    std::string regen_binding_hint(app::SeinCharacter* p){
        Slot slot=regen_binding(p);
        if(slot==Slot::None) return "Bind Regenerate on the wheel or press H";
        return std::format("Cast    /    Regenerate on {} or H",slot==Slot::ButtonX?"X":slot==Slot::ButtonY?"Y":"B");
    }
    bool playingRegen=false;
    float regenHealDuration=.4f;
    Regen::RecastInput recast;
    void reset_regen_input(){
        nativePress=nativeHold=regenHeld=wheelHeld=false;
        recast={};
    }
    bool hollow();
    bool regen_grounded(){
        auto* p=regen_player();
        return p && app::classes::SeinCharacter::get_IsOnGround(p);
    }
    void begin_regen(const char* source,bool queued=false){
        if(hollow() || playingRegen || !regen_grounded())return;
        if(regen.native()){
            nativePress=true;
            return;
        }
        if(!regen.start(queued,true))return;
        recast={};
        if(review::running){review::cast=true;review::note("cast");}
        lastCast=std::format("Last cast    /    {}    /    {}",regen.name(),source);
        modloader::info("Genesis",lastCast);
    }
    app::SeinCharacter* regen_player(){
        auto* chars=app::classes::types::Characters::get_class()->static_fields;
        auto* p=chars->HasSein?chars->m_sein:nullptr;
        if(!p || !il2cpp::unity::is_valid(p) || !p->fields.Mortality || !p->fields.Mortality->fields.Health || !p->fields.Energy) return nullptr;
        return p;
    }
    #include "TalentRuntime.inl"
    genesis::StunLimit stunLimit;
    #include "SkullRuntime.inl"
    auto stun_offer(app::EnemyEntity* enemy,float now){
        auto* key=app::classes::Moon::Entity::get_Vitals(reinterpret_cast<app::Entity*>(enemy));
        return stunLimit.offer(key,now,skullEncounter.nativeBosses.contains(key));
    }
    // Only change RGB on live Regenerate instances. Preserve the timeline's
    // animated transparency and restore pooled objects when their effect ends.
    bool track_regen_tint(){
        return regen.kind==Regen::Lightning || regen.kind==Regen::Frost;
    }
    app::Color regen_color(){
        constexpr app::Color hues[]={{1.38f,.21f,.052f,1},{1.68f,.63f,.055f,1},{.46f,.92f,1.32f,1},
                                    {.055f,.38f,1.95f,1},{.18f,1.f,.46f,1},{.13f,.83f,1.f,1}};
        auto hue=hues[regen.kind];
        float intensity=float(regen.intensity());
        hue.r*=intensity;hue.g*=intensity;hue.b*=intensity;
        return hue;
    }
    using SpellState=app::SeinMeditateSpell_State__Enum;
    namespace Native=app::classes::SeinMeditateSpell;
    namespace Unity=app::classes::UnityEngine;
    struct ColorRestore {GCHandleId handle;app::Color saved,tinted;float expires;bool trackGreen;};
    template<class T,auto property=mainColor> struct NativeColors {
        std::unordered_map<T*,ColorRestore> live;
        static app::Color read(T* p){
            if constexpr(std::is_same_v<T,app::Light>) return Unity::Light::get_color(p);
            else return Shader::GetColor_1(p,property);
        }
        static void write(T* p,app::Color color){
            if constexpr(std::is_same_v<T,app::Light>) Unity::Light::set_color(p,color);
            else Shader::SetColor_1(p,property,color);
        }
        int apply(app::GameObject* root,void* klass,float expiry,const app::Color* overrideColor=nullptr){
            auto list=il2cpp::unity::get_components_in_children<T>(root,klass);
            if(list.size()>64) return 0;
            int count=0;
            for(auto* p:list){
                if(!p || !il2cpp::unity::is_valid(p) || live.size()>=128) continue;
                if(auto i=live.find(p);i!=live.end()){
                    auto& record=i->second;
                    record.expires=expiry;
                    if(!overrideColor && regen.kind==Regen::Radiant && regen.phase==Regen::Casting){
                        auto current=read(p);
                        auto hue=regen_color();
                        float strength=std::max({record.saved.r,record.saved.g,record.saved.b,0.f});
                        write(p,{hue.r*strength,hue.g*strength,hue.b*strength,current.a});
                        record.tinted=read(p);
                    }
                    continue;
                }
                auto c=read(p),hue=overrideColor?*overrideColor:regen_color();
                float brightness=std::max({c.r,c.g,c.b,0.f});
                if(brightness<=0) continue;
                hue.r*=brightness;hue.g*=brightness;hue.b*=brightness;hue.a=c.a;
                write(p,hue);
                live.emplace(p,ColorRestore{il2cpp::gchandle_new(p),c,read(p),expiry,!overrideColor && track_regen_tint()});
                ++count;
            }
            return count;
        }
        void sweep(float now,bool reset){
            for(auto it=live.begin();it!=live.end();){
                auto& item=it->second;
                auto* p=reinterpret_cast<T*>(il2cpp::gchandle_target(item.handle));
                if(p && il2cpp::unity::is_valid(p)){
                    auto* go=Unity::Component::get_gameObject(reinterpret_cast<app::Component_1*>(p));
                    if(!reset && now<item.expires && go && Unity::GameObject::get_activeInHierarchy(go)){
                        // Some timeline keys restore green during the burst. Follow their luminance and alpha.
                        if(item.trackGreen && track_regen_tint()){
                            auto c=read(p);
                            if(c.g>c.b && c.g>c.r){
                                item.saved=c;
                                auto blue=regen_color();
                                write(p,{blue.r*c.g,blue.g*c.g,blue.b*c.g,c.a});
                                item.tinted=read(p);
                            }
                        }
                        ++it;continue;
                    }
                    auto c=read(p);
                    if(c.r==item.tinted.r && c.g==item.tinted.g && c.b==item.tinted.b){
                        item.saved.a=c.a;
                        write(p,item.saved);
                    }
                }
                il2cpp::gchandle_free(item.handle);
                it=live.erase(it);
            }
        }
    };
    NativeColors<app::Renderer> regenRenderers;
    NativeColors<app::Light> regenLights;
    using LayerColor=app::UberShaderProperty_Color__Enum;
    NativeColors<app::Renderer,LayerColor::TintColor> regenTint;
    NativeColors<app::Renderer,LayerColor::AdditiveTintColor> regenGlow;
    NativeColors<app::Renderer,LayerColor::TintColor> weaponTint;
    NativeColors<app::Renderer,LayerColor::AdditiveTintColor> weaponGlow;
    NativeColors<app::Renderer,LayerColor::EmissivityColor> weaponEmission;
    NativeColors<app::Renderer,LayerColor::AdditiveLayerColor> weaponAdd;
    NativeColors<app::Light> weaponLights;
    void color_accents(app::GameObject* go,app::Color hue,float duration){
        namespace types=app::classes::types;
        float expiry=U::Time::get_time()+duration;
        weaponTint.apply(go,types::Renderer::get_class(),expiry,&hue);
        weaponGlow.apply(go,types::Renderer::get_class(),expiry,&hue);
        weaponEmission.apply(go,types::Renderer::get_class(),expiry,&hue);
        weaponAdd.apply(go,types::Renderer::get_class(),expiry,&hue);
        weaponLights.apply(go,types::Light::get_class(),expiry,&hue);
    }
    void clean_regen_colors(bool reset){
        float now=Unity::Time::get_time();
        weaponTint.sweep(now,reset);
        weaponGlow.sweep(now,reset);
        weaponEmission.sweep(now,reset);
        weaponAdd.sweep(now,reset);
        weaponLights.sweep(now,reset);
        regenRenderers.sweep(now,reset);
        regenLights.sweep(now,reset);
        regenTint.sweep(now,reset);
        regenGlow.sweep(now,reset);
    }
    void tint_regenerate(app::GameObject* go,float duration,const char* stage){
        namespace types=app::classes::types;
        if(!go || !il2cpp::unity::is_valid(go) || !Unity::GameObject::get_activeInHierarchy(go) || regen.kind==Regen::Base) return;
        float expiry=Unity::Time::get_time()+duration;
        int n=regenRenderers.apply(go,types::Renderer::get_class(),expiry);
        if(track_regen_tint()){
            regenTint.apply(go,types::Renderer::get_class(),expiry);
            regenGlow.apply(go,types::Renderer::get_class(),expiry);
        }
        int lights=regenLights.apply(go,types::Light::get_class(),expiry);
        if(n+lights) modloader::info("Genesis",std::format("Native {} {} tint: {} renderers {} lights",regen.name(),stage,n,lights));
    }
    // Keep the native build-up visible until the heal. Only the live charge
    // timeline changes speed. Pooled effects must get their original speed back.
    namespace ChargeTimeline=app::classes::Moon::Timeline::MoonTimeline;
    app::MoonTimeline* pacedCharge=nullptr;
    float originalRate=1.f;
    void restore_charge(){
        if(pacedCharge && il2cpp::unity::is_valid(pacedCharge))
            ChargeTimeline::SetTimeScale(pacedCharge,originalRate);
        pacedCharge=nullptr;
    }
    void pace_charge(app::GlowChargeEffect* effect,float elapsed){
        auto* timeline=effect->fields.ChargeTimeline;
        if(!timeline || !il2cpp::unity::is_valid(timeline) || pacedCharge==timeline) return;
        bool radiant=regen.kind==Regen::Radiant;
        if(elapsed<(radiant?.30f:.12f)) return;
        restore_charge();
        pacedCharge=timeline;
        originalRate=timeline->fields._.m_timeScale;
        if(originalRate<=0) originalRate=1.f;
        float rate=radiant?.15f:regen.kind==Regen::Wind?.8f/.7f:.80f;
        ChargeTimeline::SetTimeScale(timeline,originalRate*rate);
        if(review::running) review::note(std::format("charge-rate,{:.2f},{:.2f},{:.2f}",rate,
            ChargeTimeline::get_CurrentTime(timeline),ChargeTimeline::get_Duration(timeline)));
    }
    void spell_state(app::SeinMeditateSpell* self,SpellState target){
        if(target!=SpellState::Loop) restore_charge();
        Native::ChangeState(self,target);
        // Vanilla plays the end effect in its healing logic. Our custom recovery
        // bypasses that logic, so play the same visual once without a second heal.
        if(target!=SpellState::Heal) return;
        auto* source=self->fields.HealEndEffect;
        if(!source || !il2cpp::unity::is_valid(source)) return;
        auto* effect=app::classes::InstantiateUtility::InstantiateImmediate_4(
            source,Native::get_EffectPosition(self),{0,0,0,1},reinterpret_cast<app::Object_1*>(self),false);
        if(!effect || !il2cpp::unity::is_valid(effect)) return;
        tint_regenerate(effect,1.25f,"release");
        if(review::running) review::note("release-effect");
    }
    // Forward a keyboard/debug press to the same checks as a bound button.
    IL2CPP_INTERCEPT(bool, SeinMeditateSpell, get_ButtonDown,app::SeinMeditateSpell* self){
        return nativeHold || next::SeinMeditateSpell::get_ButtonDown(self);
    }
    IL2CPP_INTERCEPT(bool, SeinMeditateSpell, get_ButtonPressed,app::SeinMeditateSpell* self){
        return nativeHold || next::SeinMeditateSpell::get_ButtonPressed(self);
    }
    void native_regen(app::SeinMeditateSpell* self);
    // Use Ori's animation states and their existing effects. Recovery amounts
    // and timing still come from Regen, so vanilla healing cannot stack.
    IL2CPP_INTERCEPT(void, SeinMeditateSpell, UpdateCharacterState,app::SeinMeditateSpell* self){
        if(pacedCharge && (!playingRegen || self->fields.CurrentState!=SpellState::Loop || !self->fields.m_currentChargeEffect))
            restore_charge();
        if(review::stockHeal){
            next::SeinMeditateSpell::UpdateCharacterState(self);
            if(self->fields.CurrentState==SpellState::Heal && !review::cast){review::cast=true;review::note("cast");}
            if(self->fields.CurrentState==SpellState::Idle && review::cast && review::stockHeal){
                review::note("heal-complete");
                review::stockHeal=false;
            }
            return;
        }
        if(hollow()){
            if(self->fields.CurrentState!=SpellState::Idle)spell_state(self,SpellState::Idle);
            playingRegen=false;return;
        }
        if(!enabled || !active.equipped("regen")) return next::SeinMeditateSpell::UpdateCharacterState(self);
        if(regen.native())return native_regen(self);
        if(regen.phase==Regen::Casting && regen.paidVariant()){
            // Read native balancing after randomizer efficiency upgrades.
            regen.energyCost=Native::get_EnergyPerHeal(self);
            if(regen.kind==Regen::Frost){
                regen.nativePercent=Native::get_HealthPercentagePerHeal(self);
                regen.nativeFlat=Native::get_FlatHealthPerHeal(self);
            }
            if(!playingRegen && !Native::get_HasEnergyToStartCasting(self)){
                regen.reset();recast={};return;
            }
        }
        auto& f=self->fields;
        auto state=f.CurrentState;
        if(state==SpellState::Idle){
            playingRegen=false;
            if(regen.phase!=Regen::Casting) return;
            clean_regen_colors(true);
            playingRegen=true;
            regenHealDuration=f.HealDuration;
            spell_state(self,SpellState::IdleToLoop);
        } else if(!playingRegen){
            return next::SeinMeditateSpell::UpdateCharacterState(self);
        }
        if(regen.phase==Regen::Idle && f.CurrentState!=SpellState::Heal){
            spell_state(self,SpellState::Idle);
            playingRegen=false;
            return;
        }
        float dt=Unity::Time::get_fixedDeltaTime();
        f.m_currentStateTime+=dt;
        if(f.CurrentState==SpellState::IdleToLoop && f.m_currentStateTime>=f.IdleToChargingDuration)
            spell_state(self,SpellState::Loop);
        if(f.CurrentState==SpellState::Loop){
            auto* charge=f.m_currentChargeEffect;
            if(charge && il2cpp::unity::is_valid(charge)){
                pace_charge(charge,f.m_currentStateTime);
                Native::UpdateEffectPosition(self);
                auto* go=Unity::Component::get_gameObject(reinterpret_cast<app::Component_1*>(charge));
                tint_regenerate(go,.35f,"charge");
            }
            // Match the original charge animation even when the gameplay benefit starts earlier.
            if(regen.phase!=Regen::Casting && f.m_currentStateTime+f.IdleToChargingDuration>=regen.releaseTime()){
                spell_state(self,SpellState::Heal);
                if(review::running) review::note(std::format("heal-release,{:.3f}",f.HealDuration));
            }
        } else if(f.CurrentState==SpellState::Heal && f.m_currentStateTime>=f.HealDuration){
            if(review::running) review::note("heal-complete");
            spell_state(self,SpellState::Idle);
            playingRegen=false;
        }
    }
    void native_regen(app::SeinMeditateSpell* self){
        using namespace app::classes;
        auto& state=self->fields.CurrentState;
        const auto before=state;
        auto* p=regen_player();
        if(!p || (!regen_grounded() && state!=SpellState::Heal)){
            if(state!=SpellState::Idle)Native::ChangeState(self,SpellState::Idle);
            nativePress=playingRegen=false;
            regen.reset();
            return;
        }
        auto* hp=p->fields.Mortality->fields.Health;
        auto* mp=p->fields.Energy;
        float life=SeinHealthController::get_Amount(hp);
        nativeHold=nativePress || (playingRegen && regenHeld);
        nativePress=false;
        next::SeinMeditateSpell::UpdateCharacterState(self);
        nativeHold=false;
        playingRegen=state!=SpellState::Idle;
        regen.phase=!playingRegen?Regen::Idle:state==SpellState::Heal?Regen::Release:Regen::Casting;
        if(state==SpellState::Heal && before!=SpellState::Heal){
            // The game already charged the cast and applied its heal. Adjust
            // only the resulting delta for any learned recovery talents.
            if(talent_bound(5)){
                Regen bonus{Regen::Base};
                bonus.phase=Regen::Release;
                float cap=SeinHealthController::get_MaxHealth(hp);
                float energy=SeinEnergy::get_Current(mp);
                float restored=(std::max)(0.f,SeinHealthController::get_Amount(hp)-life);
                bonus.heal=restored;
                float cost=bonus.applyTalents(talents,Regen::Casting,false,life,cap,energy);
                if(bonus.heal!=restored)SeinHealthController::set_Amount(hp,(std::min)(cap,life+float(bonus.heal)));
                if(cost>0)SeinEnergy::set_Current(mp,energy-cost);
                if(bonus.gain>0)SeinEnergy::Gain(mp,float(bonus.gain));
            }
            if(review::running){review::cast=true;review::note("native base heal");}
            modloader::info("Genesis",std::format("Base Regenerate HP {} to {} energy {}",life,
                SeinHealthController::get_Amount(hp),SeinEnergy::get_Current(mp)));
        }
    }
    void wheel_cast(app::GameController* game){
        using namespace app::classes;
        auto* p=regen_player();
        Slot slot=regen_binding(p);
        auto* menu=Game::UI::get_Menu();
        if(!p || (menu && menu->fields.m_equipmentWhellVisible) ||
           GameController::get_InputLocked(game) || SeinCharacter::get_IsSuspended(p)){
            wheelHeld=false;recast={};
            return;
        }
        if(slot==Slot::None){
            wheelHeld=false;
            if(recast.source==Regen::RecastInput::Wheel)recast={};
            return;
        }
        auto* button=Core::Input::GetCommand(SpellInventory::BindingToButton(slot));
        bool held=button && button->fields.IsPressed;
        if(!SeinCharacter::get_IsOnGround(p)){
            // Consume a held airborne press so landing cannot cast or buffer it.
            wheelHeld=held;recast={};return;
        }
        if(held && !wheelHeld && !button->fields.WasPressed && !button->fields.Used){
            if(playingRegen)recast.press(Regen::RecastInput::Wheel,regen,regenHealDuration);
            else begin_regen("Ability wheel");
        }
        wheelHeld=held;
    }
    void reset_regen_player(){
        regen.reset();
        reset_regen_input();
        playingRegen=false;
        restore_charge();
    }
    void tick_regen(float dt){
        using namespace app::classes;
        if(regen.native() || regen.phase==Regen::Idle) return;
        auto* p=regen_player();
        if(!p){reset_regen_player();return;}
        if(SeinCharacter::get_IsSuspended(p)) return;
        auto* hp=p->fields.Mortality->fields.Health;
        auto* mp=p->fields.Energy;
        float life=SeinHealthController::get_Amount(hp);
        if(life<=0){reset_regen_player();return;}
        float cap=SeinHealthController::get_MaxHealth(hp);
        auto prev=regen.phase;
        const bool fullyCharged=regen.fullRadiant(dt);
        regen.advance(dt,regenHeld || wheelHeld,cap,SeinCharacter::get_IsOnGround(p));
        if(prev==Regen::Casting && regen.phase==Regen::Idle){recast={};return;}
        if(!regen.payOnRelease(prev,[&](float cost){
                if(!SeinEnergy::CanAfford_1(mp,cost))return false;
                SeinEnergy::Spend_2(mp,cost,app::AbilityType__Enum::Regenerate);
                return true;
            })){recast={};return;}
        if(talent_bound(5)){
            const float energy=SeinEnergy::get_Current(mp);
            const float cost=regen.applyTalents(talents,prev,fullyCharged,life,cap,energy);
            if(cost>0)SeinEnergy::set_Current(mp,energy-cost);
        }
        float heal=std::min(float(regen.heal),cap-life);
        float mana=std::min(float(regen.gain),SeinEnergy::get_MaxEnergy(mp)-SeinEnergy::get_Current(mp));
        regen.heal=regen.gain=0;
        if(heal>0) SeinHealthController::set_Amount(hp,life+heal);
        if(mana>0) SeinEnergy::Gain(mp,mana);
        if(prev!=regen.phase) modloader::info("Genesis",std::format("Regen {} phase {} HP {:.2f} energy {:.2f}",regen.name(),int(regen.phase),SeinHealthController::get_Amount(hp),SeinEnergy::get_Current(mp)));
    }
    #include "Fields.inl"
    #include "TrainingEnemy.inl"
#ifdef GENESIS_GLADES_TRIAL
    #include "GladesTrial.inl"
#endif
    // Recorded throws use the practice clone's actual lock-on target. A world
    // position alone can produce an impact visual without a direct strike.
    void aim_practice_spear(app::SeinSpiritSpearSpell* spell){
        using namespace app::classes;
        auto* dummy=trainingEnemy.get();
        if(!dummy)return;
        auto* go=il2cpp::unity::get_game_object(dummy);
        auto* aim=reinterpret_cast<app::EntityTargetting*>(U::GameObject::GetComponentInChildren_1(
            go,il2cpp::get_runtime_type(types::EntityTargetting::get_class()),false));
        if(!aim || aim->fields.Entity!=reinterpret_cast<app::Entity*>(dummy)){
            review::note("no practice lock-on component");return;
        }
        auto& f=aim->fields;
        f.CanBeTargettedBySpear=true;
        f.UsesTargettingProxyForSpear=false;
        EntityTargetting::RefreshAttackable(aim);
        auto at=EntityTargetting::get_Position(aim);
        review::note(std::format("practice lock-on,registered {},eligible {},at {} {}",f.m_isRegistered,
            EntityTargetting::CanBeSpiritSpeared(aim),at.x,at.y));
        if(!EntityTargetting::CanBeSpiritSpeared(aim))return;
        SeinSpiritSpearSpell::set_AttackTargetPosition(spell,at);
        spell->fields.m_closestAttackTarget=reinterpret_cast<app::IAttackable*>(aim);
        spell->fields.m_isClosestAttackTargetAnEntityTargetting=true;
        spell->fields.m_closestAttackTargetAsEntity=f.Entity;
    }
    // Sample the native AI decision on live enemies. No scene scans or retained actor pointers.
    // Shrine waves and pooled enemies can bypass placeholder scaling or
    // restore their prefab health after it. Handle this on the enemy update.
    void update_enemy_health(app::Entity* entity){
        auto* vitals=app::classes::Moon::Entity::get_Vitals(entity);
        if(!vitals)return;
        bool boss=skullEncounter.observe(vitals,app::classes::UnityEngine::Time::get_fixedTime());
        apply_skull_health(vitals,boss,Trace::Stage::Update);
    }
    IL2CPP_INTERCEPT(void, Moon::EnemyEntity, OnUpdate, app::EnemyEntity* self){
        using namespace app::classes;
        if(enabled && inWorld && self!=trainingEnemy.get() &&
           self->fields._.VitalState==app::Entity_EntityVitalState__Enum::Alive){
            auto* entity=reinterpret_cast<app::Entity*>(self);
            update_enemy_health(entity);
            if(Moon::Entity::get_IsAggroed(entity)){
                if(auto* p=regen_player()){
                    auto at=Moon::Entity::get_EntityRootPosition(entity);
                    auto pos=SeinCharacter::get_Position(p);
                    combat.enemy(true,true,at.x-pos.x,at.y-pos.y);
                }
            }
        }
        next::Moon::EnemyEntity::OnUpdate(self);
    }
    void boss_combat(){
        skullEncounter.signal(Unity::Time::get_fixedTime());
        combat.engage();
        if(review::encounterCheck)review::bossVisibleAt=U::Time::get_unscaledTime();
    }
    IL2CPP_INTERCEPT(void, BossHealthbar, FixedUpdate,app::BossHealthbar* self){
        next::BossHealthbar::FixedUpdate(self);
        if(enabled && inWorld && self->fields.m_visible)boss_combat();
    }
    IL2CPP_INTERCEPT(void, BossHealthbar2, FixedUpdate,app::BossHealthbar2* self){
#ifdef GENESIS_GLADES_TRIAL
        if(keeperBar.update(self))return;
#endif
        next::BossHealthbar2::FixedUpdate(self);
        if(enabled && inWorld && (self->fields.m_visible || app::classes::BossHealthbar2::get_ShouldBeShown(self)))
            boss_combat();
    }
    IL2CPP_INTERCEPT(void, GameController, FixedUpdate, app::GameController* self) {
        next::GameController::FixedUpdate(self);
        if (!enabled) return;
        auto* menu = app::classes::Game::UI::get_Menu();
        if(!(menu && menu->fields.m_isPaused) && !app::classes::GameController::get_IsSuspended(self))
        {
            if(inWorld && active.equipped("regen") && !regen.native() && !review::stockHeal){
                wheel_cast(self);
                using Input=Regen::RecastInput;
                bool held=recast.source==Input::Wheel?wheelHeld:regenHeld;
                if(!regen_grounded())recast={};
                auto input=recast.consume(regen,U::Time::get_fixedDeltaTime(),playingRegen,held);
                if(input!=Input::None){
                    if(review::running && input==Input::Wheel)review::note("wheel-buffered");
                    begin_regen(input==Input::Wheel?"Ability wheel (buffered)":"Keyboard (buffered)");
                }
            }else recast={};
            tick_regen(app::classes::UnityEngine::Time::get_fixedDeltaTime());
            if(inWorld)tick_barrier(self,U::Time::get_fixedDeltaTime());
            if(inWorld)tick_fields(U::Time::get_fixedDeltaTime());
            if(inWorld)skull_tick(self,U::Time::get_fixedDeltaTime());
            trainingEnemy.tick();
#ifdef GENESIS_GLADES_TRIAL
            tick_trial(self,U::Time::get_fixedDeltaTime());
#endif
        }else recast={};
        if(!menu || !menu->fields.m_isPaused) arsenal.advance(app::classes::UnityEngine::Time::get_fixedDeltaTime());
        effects.advance(app::classes::UnityEngine::Time::get_fixedDeltaTime(), menu && menu->fields.m_isPaused);
    }

    // Each weapon keeps its own timing window.
    std::array<genesis::StrikeMemory,Forge::weaponCount> lastStrike{};
    std::array<float,Forge::weaponCount> lastContact{-100,-100,-100,-100,-100,-100,-100,-100,-100,-100};
    // Floating text reads the original damage object after ResolveDamage has
    // returned. Keep the resolved value scoped to this receiver's current tick.
    struct ResolvedDisplay {app::Damage* hit=nullptr;float amount=0;};
    thread_local ResolvedDisplay resolvedDisplay;
    thread_local bool processingHit=false;
    IL2CPP_INTERCEPT(bool,Moon::DamageReceiver,ProcessDamage,app::DamageReceiver* self,
                     app::DamageReceiver_DamageEntry* entry,app::HashSet_1_System_Int32_* processed){
        const auto outer=resolvedDisplay;
        const bool nested=processingHit;
        processingHit=true;
        resolvedDisplay={};
        const bool ok=next::Moon::DamageReceiver::ProcessDamage(self,entry,processed);
        processingHit=nested;
        resolvedDisplay=outer;
        return ok;
    }
    IL2CPP_INTERCEPT(app::DamageText*,Game::Attacking_DamageDisplayText,Create,
                     app::Damage* hit,app::Transform* target,bool player){
        if(!hit || resolvedDisplay.hit!=hit || resolvedDisplay.amount<=0)
            return next::Game::Attacking_DamageDisplayText::Create(hit,target,player);
        const float bonus=hit->fields.m_amountBonus;
        hit->fields.m_amountBonus+=resolvedDisplay.amount-app::classes::Damage::get_FinalAmount(hit);
        if(review::running)review::note(std::format("damage display {}",app::classes::Damage::get_FinalAmount(hit)));
        auto* text=next::Game::Attacking_DamageDisplayText::Create(hit,target,player);
        hit->fields.m_amountBonus=bonus;
        return text;
    }
    // Use the game's final amount including native bonuses. Keep the extra damage
    // local to one receiver so a multi-target attack cannot carry it to another foe.
    template<class Resolve> auto resolve_seal_hit(app::Damage* hit,float factor,Resolve resolve){
        if(factor==1.f)return resolve();
        const float bonus=hit->fields.m_amountBonus;
        const float total=app::classes::Damage::get_FinalAmount(hit);
        hit->fields.m_amountBonus+=total*(factor-1.f);
        auto result=resolve();
        hit->fields.m_amountBonus=bonus;
        if(processingHit && result.AmountReceived>0)resolvedDisplay={hit,result.AmountReceived};
        return result;
    }
    IL2CPP_INTERCEPT(app::DamageResult, Moon::DamageReceiver, ResolveDamage,
                     app::DamageReceiver* self, app::Damage* hit) {
        auto* enemy = self->fields.m_enemyEntity;
        if(hit && !enemy && fieldDamage.contains(hit->fields.ID))enemy=receiver_enemy(self);
        if(hit && permanentStick && attack_source(hit)==Weapon::Torch){
            if(!enemy)enemy=reinterpret_cast<app::EnemyEntity*>(U::Component::GetComponentInParent_1(
                reinterpret_cast<app::Component_1*>(self),il2cpp::get_runtime_type(app::classes::types::EnemyEntity::get_class())));
            if(review::running)review::note(std::format("torch resolve {},{}",enemy!=nullptr,hit->fields.m_amount));
        }
        if(review::sentryCheck && review::running && hit)
            review::note(std::format("resolve,{},enemy={},amount={:.2f}",int(hit->fields.m_damageType),enemy!=nullptr,hit->fields.m_amount));
        if(enemy && hit && fieldDamage.contains(hit->fields.ID)){
            const auto field=fieldDamage.at(hit->fields.ID);
            const auto breaker=field.source;
            const auto nativeStun=hit->fields.m_stunDuration;
            const auto offer=field.stun>0?stun_offer(enemy,U::Time::get_time()):genesis::StunLimit::Offer{};
            hit->fields.m_stunDuration=offer.duration(nativeStun,nativeStun+field.stun);
            const float seal=float(effects.sealFactor(enemy,breaker));
            const bool burst=seal>1 && breaker==Weapon::Hammer;
            const auto center=burst?enemy_center(self):app::Vector3{};
            const auto force=hit->fields.m_force;
            if(enemy==trainingEnemy.get())hit->fields.m_force={0,0};
            auto result=resolve_seal_hit(hit,seal,[&]{return next::Moon::DamageReceiver::ResolveDamage(self,hit);});
            if(result.AmountReceived>0 && hit->fields.m_stunDuration>nativeStun)stunLimit.landed(offer);
            hit->fields.m_stunDuration=nativeStun;
            hit->fields.m_force=force;
            if(review::windCheck && review::running && result.AmountReceived>0 && enemy==trainingEnemy.get() && breaker==review::testWeapon)++review::gustHits;
            if(review::running)review::note(std::format("field-damage,{:.2f}",result.AmountReceived));
            combat.damage(result.AmountReceived);
            if(result.AmountReceived>0){
                if(effects.resolveSeal(enemy))seals.erase(enemy);
                if(burst && sealBursts.size()<48)sealBursts.emplace_back(center,enemy);
            }
            return result;
        }
        if (!enabled || resolving || !enemy || !hit || !(hit->fields.m_amount > 0))
            return next::Moon::DamageReceiver::ResolveDamage(self, hit);
        const auto kind = hit->fields.m_damageType;
        using Type = app::DamageType__Enum;
        const auto weapon=attack_source(hit);
        if(review::running && review::arsenalCheck)
            review::note(std::format("damage,{},{},{},{:.2f},{}",int(kind),int(hit->fields.m_abilityType),int(weapon),hit->fields.m_amount,sentryImpact));

        if(weapon==Weapon::Count){
            // Blaze's periodic burn is not a new strike. Leave the seal for the next weapon.
            const bool burn=kind==Type::Heat && hit->fields.m_abilityType==app::AbilityType__Enum::Blaze;
            auto* ori=regen_player();
            const bool owned=ori && hit->fields.DamageOwner &&
                hit->fields.DamageOwner==app::classes::SeinCharacter::get_DamageOwner(ori);
            if(!owned && !burn && kind!=Type::SpiritCresent &&
                kind!=Type::SpiritSlash && kind!=Type::HeavySpiritSlash)
                return next::Moon::DamageReceiver::ResolveDamage(self,hit);
            if(!burn && !effects.sealed(enemy) && !talents.skulls.has(Skull::BloodPact)){
                auto result=next::Moon::DamageReceiver::ResolveDamage(self,hit);
                combat.damage(result.AmountReceived);
                return result;
            }
            const float base=hit->fields.m_amount;
            const float seal=burn?1.f:float(effects.sealFactor(enemy,weapon));
            hit->fields.m_amount*=float(effects.markFactor(enemy))*talents.skulls.outgoing(false);
            resolving=enemy;
            auto result=resolve_seal_hit(hit,seal,[&]{return next::Moon::DamageReceiver::ResolveDamage(self,hit);});
            combat.damage(result.AmountReceived);
            if(processingHit && result.AmountReceived>0 && hit->fields.m_amount!=base)
                resolvedDisplay={hit,result.AmountReceived};
            hit->fields.m_amount=base;
            resolving=nullptr;
            if(result.AmountReceived>0){
                if(!burn && effects.resolveSeal(enemy))seals.erase(enemy);
            }
            return result;
        }
        auto identity=hit->fields.ID;
        if(weapon==Weapon::Spike && spikeRelease.active()){
            if(review::running)review::note(std::format("spike damage id,{},release,{}",identity,spikeRelease.id));
            if(!projectiles.shots[int(weapon)].contains(identity))identity=spikeRelease.id;
        }
        auto flight=projectiles.resolve(arsenal,weapon,identity,weapon==Weapon::Arc || weapon==Weapon::Spike);
        if(!windAttempts.pending.empty()){
            const auto key=weapon==Weapon::Spike || weapon==Weapon::Arc?std::uintptr_t(identity):
                weapon==Weapon::Edge || weapon==Weapon::Hammer || weapon==Weapon::Blaze?0:windSource;
            windAttempts.contact(weapon,key);
        }
        auto amount = hit->fields.m_amount;
        auto element=arsenal.get(weapon).element;
        auto force=hit->fields.m_force;
        auto charged=hit->fields._Charged_k__BackingField || kind==Type::ChargeShot ||
            (weapon==Weapon::Spike && spikeRelease.active() && spikeRelease.charged && identity==spikeRelease.id) ||
            (collidingArrow && collidingArrow->fields._Charged_k__BackingField);
        auto* arrow=weapon==Weapon::Arc?arrow_rule(hit):nullptr;
        // A collision may already have spawned a crystal. Only suppress a
        // duplicate effect after damage, never the hit's equipped affinity.
        auto at=enemy_center(self);
        const float seal=float(effects.sealFactor(enemy,weapon));
        bool hammerSeal=seal>1 && weapon==Weapon::Hammer;
        const bool readyBefore=effects.ready(enemy);
        const float effectFactor=static_cast<float>(effects.markFactor(enemy)*arsenal.damage(weapon));
        hit->fields.m_amount*=effectFactor;
        const int tree=genesis::weaponTree(weapon);
        const int contactIndex=int(weapon);
        bool boundWeapon=tree>=0 && talent_bound(tree);
        auto* player=talents.enabled?regen_player():nullptr;
        auto now=Unity::Time::get_time();
        auto stun=hit->fields.m_stunDuration;
        const float skullFactor=talents.skulls.outgoing(resisted(enemy,element,now));
        hit->fields.m_amount*=skullFactor;
        bool linger=player && boundWeapon && talents.has(tree,8);
        genesis::Response bonus;
        genesis::StrikeMemory currentStrike;
        app::Vector3 measuredOri{},measuredEnemy{};
        if(player){
            using namespace app::classes;
            auto* mp=player->fields.Energy;
            bool full=SeinEnergy::get_Current(mp)>=SeinEnergy::get_MaxEnergy(mp);
            auto pos=SeinCharacter::get_Position(player);
            auto target=Unity::Transform::get_position(Unity::Component::get_transform(reinterpret_cast<app::Component_1*>(enemy)));
            auto gap=now-lastContact[contactIndex];
            if(review::running){measuredOri=pos;measuredEnemy=target;}
            genesis::Contact contact{gap<0?100:gap,std::hypot(target.x-pos.x,target.y-pos.y),
                !SeinCharacter::get_IsOnGround(player),charged,
                effects.marked(enemy),element!=Affinity::Original,!forge.enabled};
            currentStrike={reinterpret_cast<std::uintptr_t>(enemy),contact.air,contact.charged};
            bonus=talents.weaponHit(tree,contact,full,boundWeapon,lastStrike[contactIndex],currentStrike.target);
            if(movement.pending){
                auto extra=talents.motionHit(movement.tree,now-movement.start,contact);
                bonus.power+=extra.power-1;bonus.force*=extra.force;
                bonus.energy+=extra.energy;bonus.life+=extra.life;bonus.stun+=extra.stun;
            }
            hit->fields.m_amount*=bonus.power;
            hit->fields.m_force.x*=bonus.force;hit->fields.m_force.y*=bonus.force;
            hit->fields.m_stunDuration+=bonus.stun+(element==Affinity::Wind?genesis::Arsenal::windStun(linger):0.f);
        }
        auto since=now-lastLaunch;
        bool routing=followUp && since>=0 && since<=2 && talent_bound(6);
        float launchFactor=1;
        if(routing){
            auto launch=talents.launchHit(since,verticalLaunch,element!=Affinity::Original,!forge.enabled);
            launchFactor=launch.power;
            bonus.life+=launch.life;bonus.energy+=launch.energy;
            hit->fields.m_amount*=launch.power;
            hit->fields.m_stunDuration+=launch.stun;
            hit->fields.m_force.x*=launch.force;hit->fields.m_force.y*=launch.force;
            if(!player)player=regen_player();
        }
        const bool measure=review::running && review::combatLog.is_open();
        const auto modified=hit->fields.m_amount;
        const auto requestedForce=hit->fields.m_force;
        const bool practiceHit=enemy==trainingEnemy.get();
        if(practiceHit)hit->fields.m_force={0,0};
        if(review::running && review::index>=31 && kind==Type::Sword)
            hit->fields.m_amount=std::min(hit->fields.m_amount,1.f); // Keep the visual test target alive.
        const float requestedStun=hit->fields.m_stunDuration;
        const auto offer=requestedStun>stun?stun_offer(enemy,now):genesis::StunLimit::Offer{};
        hit->fields.m_stunDuration=offer.duration(stun,requestedStun);
        const auto sent=hit->fields.m_amount,sentStun=hit->fields.m_stunDuration;
        const auto sentForce=hit->fields.m_force;
        float lifeGained=0,energyGained=0;
        resolving = enemy;
        auto* observedVitals=review::running && review::windCheck && practiceHit && element==Affinity::Storm?
            app::classes::Moon::Entity::get_Vitals(reinterpret_cast<app::Entity*>(enemy)):nullptr;
        float oldHp=observedVitals?app::classes::Moon::Vitals::get_Health(observedVitals):0;
        const float native=measure?app::classes::Damage::get_FinalAmount(hit):0;
        auto result=resolve_seal_hit(hit,seal,[&]{return next::Moon::DamageReceiver::ResolveDamage(self,hit);});
        combat.damage(result.AmountReceived);
        if(result.AmountReceived>0 && sentStun>stun)stunLimit.landed(offer);
        if(observedVitals){
            review::pendingHealth=oldHp;
            review::note(std::format("lightning,base {},sent {},native {},received {}",amount,sent,native,result.AmountReceived));
        }
        if(processingHit && result.AmountReceived>0 && sent!=amount)
            resolvedDisplay={hit,result.AmountReceived};
        hit->fields.m_amount = amount;
        hit->fields.m_force=force;
        hit->fields.m_stunDuration=stun;
        if(result.AmountReceived>0){
            if(talents.skulls.has(Skull::Resistance) && resolving==enemy && element!=Affinity::Original)
                lastElement[enemy]={element,now};
            if(routing)followUp=false;
            movement.pending=false;
            regen.hit(talents.has(5,10) && talent_bound(5));
            if(float gain=barrier.energy(true);gain>0)
                if(auto* p=regen_player();p && p->fields.Energy)app::classes::SeinEnergy::Gain(p->fields.Energy,gain);
            if(player && player==regen_player()){
                using namespace app::classes;
                auto* hp=player->fields.Mortality->fields.Health;
                auto* mp=player->fields.Energy;
                float life=SeinHealthController::get_Amount(hp);
                lastContact[contactIndex]=now;lastStrike[contactIndex]=currentStrike;
                float reward=bonus.life;
                const float energyBefore=measure?SeinEnergy::get_Current(mp):0;
                if(life>0 && reward>0)SeinHealthController::set_Amount(hp,std::min(life+reward,SeinHealthController::get_MaxHealth(hp)));
                float energy=bonus.energy;
                if(energy>0)SeinEnergy::Gain(mp,energy);
                if(measure){
                    lifeGained=SeinHealthController::get_Amount(hp)-life;
                    energyGained=SeinEnergy::get_Current(mp)-energyBefore;
                }
            }
            if(review::running && review::sentryCheck && review::armedShot && weapon==Weapon::Sentry)++review::hits;
            if(arrow)element=arrow->contact(element);
            record_contact(weapon,element,at,force,enemy,hammerSeal);
            if(weapon!=Weapon::Hammer || !hammerTempo){
                arsenal.landed(weapon,linger);
                if(weapon==Weapon::Hammer)hammerTempo=true;
            }
            if(element!=Affinity::Original) modloader::info("Genesis",std::format("{} hit {:.2f} tempo {}",arsenal.get(weapon).name,result.AmountReceived,arsenal.tempo));
        }
        if(measure){
            review::combatLog<<std::format("{:.3f},{},{},{},{},{},{},",
                U::Time::get_unscaledTime()-review::origin,review::index,contactIndex,arsenal.slot[contactIndex],
                int(charged),int(practiceHit),talents.skulls.mask)
                <<std::format("{},{},{},{},{},{},{},{},",amount,effectFactor,skullFactor,
                    bonus.power,launchFactor,modified,sent,result.AmountReceived)
                <<std::format("{},{},{},{},{}",std::hypot(requestedForce.x,requestedForce.y),
                    std::hypot(sentForce.x,sentForce.y),sentStun,lifeGained,energyGained)
                <<std::format(",{},{},{},{},{},{}",measuredOri.x,measuredOri.y,measuredEnemy.x,measuredEnemy.y,native,seal)
                <<std::format(",{},{},{}",stun,requestedStun,offer.limit)<<std::endl;
        }
        if (result.AmountReceived > 0 && kind==Type::Sword) {
            if (sample.record && sample.move) {
                if(review::running){++review::hits;review::note("enemy-hit");}
                sample.hits++;
                sample.delivered+=result.AmountReceived;
            }
            if(!stock && result.DamageReceiver)
                impact(app::classes::Damage::GetDamageEffectPosition(result.DamageReceiver,hit));
        }
        if (resolving && result.AmountReceived > 0) {
            if(effects.ready(enemy)) seals.erase(enemy);
            else if(element==Affinity::Radiant){
                auto* collider=self->fields.m_collider;
                if(collider && il2cpp::unity::is_valid(collider)){
                    auto b=Unity::Collider::get_bounds(collider);
                    auto* component=reinterpret_cast<app::Component_1*>(enemy);
                    auto p=Unity::Transform::get_position(Unity::Component::get_transform(component));
                    if(b.m_Extents.x>0 && b.m_Extents.y>0)
                        seals[enemy]={b.m_Center.x-p.x,b.m_Center.y-p.y,b.m_Extents.x,b.m_Extents.y};
                }
            }
            effects.hit(enemy,weapon,element,linger);
            if(review::running && (review::debugVariantsCheck || review::windCheck || review::wheelCheck) && practiceHit && weapon==review::testWeapon && result.AmountReceived>0){
                ++review::hits;
                review::debugApplied|=element==Affinity::Ember?effects.markFactor(enemy)==1.25:
                    element==Affinity::Umbral?effects.markFactor(enemy)==.75:
                    element==Affinity::Radiant?effects.sealed(enemy):
                    element==Affinity::Storm?arsenal.tempo>0:
                    element==Affinity::Wind?review::fieldsSeen==0:element==Affinity::Frost && review::fieldsSeen>0;
            }
            if(enemy==trainingEnemy.get())++trainingEnemy.hits;
            if(review::running && review::spikeTalents && practiceHit && weapon==Weapon::Spike){
                const int slot=arsenal.slot[int(weapon)];
                const bool applied=slot==review::index-15 && review::switchedSpike>=0 &&
                    (slot==1?effects.markFactor(enemy)==1.25:slot==4?effects.markFactor(enemy)==.75:
                     slot==3?arsenal.tempo>0:slot==2?review::fieldsSeen>0:!effects.marked(enemy));
                if(applied)++review::hits;
                review::note(std::format("spear hit,{},effect {},tempo {}",slot,applied,arsenal.tempo));
            }
            if(review::running && review::sealCheck && practiceHit && weapon==review::testWeapon){
                ++review::hits;
                review::note(std::format("seal test native {} factor {} received {} burst {}",native,seal,result.AmountReceived,hammerSeal));
            }
            if(review::running && review::bowTargets && enemy==trainingEnemy.get() && weapon==Weapon::Arc && result.AmountReceived>0){
                auto expected=genesis::weapons[int(Weapon::Arc)][review::index-10].element;
                bool applied=expected==Affinity::Original?!effects.marked(enemy) && !review::fieldsSeen:
                    expected==Affinity::Ember?effects.markFactor(enemy)==1.25:
                    expected==Affinity::Radiant?(review::holdBow?
                        readyBefore && !effects.sealed(enemy) && result.AmountReceived>amount:
                        !readyBefore && effects.sealed(enemy)):expected==Affinity::Storm?arsenal.tempo>0:expected==Affinity::Wind?!review::fieldsSeen:review::fieldsSeen>0;
                if(expected==Affinity::Radiant)review::note(std::format("seal before {} after {} damage {:.1f} received {:.1f}",readyBefore,effects.sealed(enemy),amount,result.AmountReceived));
                applied=applied && arsenal.get(weapon).element==expected && (!review::holdBow || review::switchedBow>=0);
                if(applied)++review::hits;
                review::note(std::format("bow hit,{},effect {}",arsenal.get(weapon).name,applied));
            }
        }
        resolving = nullptr;
        return result;
    }

    IL2CPP_INTERCEPT(void, SeinDamageReciever, OnRecieveDamage, app::SeinDamageReciever* self, app::Damage* hit) {
        auto* owner = enabled && hit ? hit->fields.DamageOwner : nullptr;
        if(owner && owner->fields.m_Entity && owner->fields.m_Entity==reinterpret_cast<app::Entity*>(trainingEnemy.get()))return;
        if(!enabled || !hit || hit->fields.m_amount<=0) return next::SeinDamageReciever::OnRecieveDamage(self,hit);
        auto amount=hit->fields.m_amount;
        auto* hp=app::classes::SeinDamageReciever::get_HealthController(self);
        float before=hp?app::classes::SeinHealthController::get_Amount(hp):0;
        if(owner && owner->fields.m_Entity) hit->fields.m_amount*=float(effects.markFactor(owner->fields.m_Entity));
        auto* attacker=owner?owner->fields.m_Entity:nullptr;
        const bool bossHit=boss_attacker(attacker);
        const float incomingFactor=talents.skulls.incoming(attacker!=nullptr,bossHit);
        if(review::encounterCheck && review::running && attacker)
            review::note(std::format("skull hit bossGroup {} factor {} raw {}",bossHit,incomingFactor,hit->fields.m_amount));
        hit->fields.m_amount*=incomingFactor;
        if(talents.enabled){
            float factor=talents.incoming()-talents.motionGuard(movement.tree,Unity::Time::get_time()-movement.start);
            auto since=Unity::Time::get_time()-lastLaunch;
            if(talent_bound(6))factor-=talents.launchGuard(since);
            if(talent_bound(5))factor-=talents.regenGuard(regen.phase==Regen::Aura);
            hit->fields.m_amount*=std::max(.1f,factor);
        }
        auto priorBarrier=barrier;
        hit->fields.m_amount=barrier.absorb(hit->fields.m_amount);
        hit->fields.m_amount=float(regen.incoming(hit->fields.m_amount));
        bool partial=hit->fields.m_amount>0;
        next::SeinDamageReciever::OnRecieveDamage(self, hit);
        hit->fields.m_amount=amount;
        if(hp && il2cpp::unity::is_valid(hp) && app::classes::SeinHealthController::get_Amount(hp)<before){combat.engage();regen.interrupt();recast={};}
        else if(partial)barrier=priorBarrier;
        else if(priorBarrier.left>barrier.left)combat.engage();
        if(priorBarrier.left>barrier.left)barrier_contact(hit);
    }
    IL2CPP_INTERCEPT(void, Moon::EnemyEntity, OnDisable, app::EnemyEntity* self) {
        lastElement.erase(self);
        if (resolving == self) resolving = nullptr;
        effects.forget(self);
        seals.erase(self);forget_slow(self);
        next::Moon::EnemyEntity::OnDisable(self);
    }
    IL2CPP_INTERCEPT(void, Moon::EnemyEntity, OnDied, app::EnemyEntity* self, app::DamageResult result) {
        if(enabled && inWorld && talents.skulls.has(Skull::Volatile) && self!=trainingEnemy.get() && explosions.size()<48){
            const auto at=app::classes::Moon::Entity::get_EntityRootPosition(reinterpret_cast<app::Entity*>(self));
            if(std::isfinite(at.x) && std::isfinite(at.y))explosions.push_back({at});
        }
        lastElement.erase(self);
        if (resolving == self) resolving = nullptr;
        effects.forget(self);
        seals.erase(self);forget_slow(self);
        next::Moon::EnemyEntity::OnDied(self, result);
    }
    IL2CPP_INTERCEPT(void, SeinDamageReciever, OnKill, app::SeinDamageReciever* self, app::Damage* hit) {
#ifdef GENESIS_GLADES_TRIAL
        end_trial();
#endif
        ironDeath=enabled && inWorld && talents.skulls.has(Skull::Iron) && talents.skulls.wellSaved;
        ironReturn=false;explosions.clear();lastElement.clear();
        resolving = nullptr;
        effects.clear();
        clear_fields();arsenal.advance(10);
        lastStrike={};lastContact.fill(-100);movement={};followUp=false;lastLaunch=-100;
        seals.clear();
        reset_regen_player();
        next::SeinDamageReciever::OnKill(self, hit);
    }
}

#include <Modloader/app/methods/UnityEngine/GUI.h>
#include <Modloader/app/methods/UnityEngine/Event.h>
#include <Modloader/app/methods/UnityEngine/Input.h>
#include <Modloader/app/methods/UnityEngine/Texture2D.h>
#include <Modloader/app/methods/UnityEngine/Camera.h>
#include <cmath>
#include <format>

namespace {
    namespace U = app::classes::UnityEngine;
    using Key = app::KeyCode__Enum;
    using Color = app::Color;
    constexpr Color white{.91f,.98f,1.f,1.f}, blue{.5f,.88f,.95f,1.f};
    bool open = false, frozen = false;
    int target = 0;
    float elapsed = 0;
    genesis::Effects<int> practice;
    struct Dummy { float stamp = -10; int hits = 0; double damage = 0; };
    Dummy targets[2];
    float contact = -10;
    std::string feedback = "Strike a target to test this affinity.";
    const char* name() {
        if(stock) return "Spirit Edge   /   Original";
        return arsenal.get(Weapon::Edge).name;
    }
    Color tone() {
        if(stock) return {.54f,.91f,1,1};
        if(active.affinity=="frost") return {.39f,.9f,1,1};
        if(active.affinity=="wind") return {.17f,1,.65f,1};
        if(active.affinity=="storm") return {.09f,.48f,1,1};
        return active.affinity == "radiant" ? Color{1,.85f,.14f,1} :
               active.affinity == "ember" ? Color{1,.45f,.13f,1} : Color{.79f,.54f,1,1};
    }
    void clear_bursts();
    void change(int index) {
        if(!tints.empty() || sample.move) {feedback="Finish the swing first."; return;}
        arsenal.selectDebug(Weapon::Edge,index);
        bool base=index==0;
        if(!base) active.affinity=index==1?"ember":index==2?"radiant":index==3?"umbral":index==4?"storm":index==5?"frost":"wind";
        release_effects(0,true);
        clear_bursts();
        stock=base;
        // Changing affinity resets the practice targets only.
        practice.clear();
        targets[0] = targets[1] = {};
        contact = -10;
        frozen = false;
        feedback = "New affinity applied. Both targets reset.";
        modloader::info("Genesis", std::string("Equipped ") + name());
    }
    void strike() {
        if (frozen || elapsed-contact < (stock ? .5 : active.recoverySeconds(.5))) return;
        auto& d = targets[target];
        auto factor = practice.markFactor(target)*practice.sealFactor(target,Weapon::Edge)*arsenal.damage(Weapon::Edge);
        if(!stock) practice.landed(target, active, true);
        d.damage = 10*factor;
        ++d.hits;
        contact = elapsed;
        d.stamp = factor == 4 ? -10 : elapsed;
        feedback = std::format("Target {}    /    {:g} damage    /    {} hit{}", target ? "B" : "A", d.damage, d.hits, d.hits==1?"":"s");
        modloader::info("Genesis", feedback);
    }
    // A soft radial sprite generated once per Unity texture lifetime.
    app::Texture* glow_texture(bool halo=false) {
        static GCHandleId handles[2]{};
        auto& handle=handles[halo?1:0];
        if (handle) {
            auto* prior = reinterpret_cast<app::Texture*>(il2cpp::gchandle_target(handle));
            if (prior && il2cpp::unity::is_valid(prior)) return prior;
            il2cpp::gchandle_free(handle);
            handle = 0;
        }
        constexpr int n = 48;
        std::array<unsigned char, n*n*4> pixels{};
        for (int j=0; j<n; ++j) for (int i=0; i<n; ++i) {
            float x=(i+.5f)*2/n-1, y=(j+.5f)*2/n-1;
            float a=std::max(0.f,1-x*x-y*y);
            int k=4*(j*n+i);
            pixels[k]=pixels[k+1]=pixels[k+2]=255;
            float opacity=a*a*a;
            if(halo){
                float r=std::sqrt(x*x+y*y);
                float rise=std::clamp((r-.30f)/.22f,0.f,1.f);
                float fall=std::clamp((1-r)/.48f,0.f,1.f);
                opacity=rise*rise*(3-2*rise)*fall*fall;
            }
            pixels[k+3]=static_cast<unsigned char>(255*opacity);
        }
        auto* tex=app::classes::types::Texture2D::create();
        U::Texture2D::ctor_4(tex,n,n,app::TextureFormat__Enum::RGBA32,false,false);
        U::Texture2D::LoadRawTextureData_1(tex,pixels.data(),static_cast<int>(pixels.size()));
        U::Texture2D::Apply_1(tex,false,true);
        handle=il2cpp::gchandle_new(tex);
        return reinterpret_cast<app::Texture*>(tex);
    }
    app::Texture* soft=nullptr;
    void glow(float x,float y,float w,float h,Color c,float alpha) {
        c.a=alpha;
        U::GUI::set_color(c);
        U::GUI::DrawTexture_1({x-w*.5f,y-h*.5f,w,h},soft);
    }
    void capture_regen(){
        static std::set<int> shots;
        if(!playingRegen || regen.phase!=Regen::Casting || regen.age<.52 || !shots.insert(int(regen.kind)).second) return;
        auto path=modloader::base_path()/std::format("NativeRegen-{}-{}.png",regen.name(),U::Time::get_frameCount());
        U::ScreenCapture::CaptureScreenshot_1(il2cpp::string_new(path.wstring()));
    }
    struct Impact { app::Vector3 point{}; float start=-10; Color color{}; };
    std::array<Impact,6> bursts;
    unsigned nextBurst=0;
    float captureAt=-1, captureStarted=-10;
    void clear_bursts() {bursts={};nextBurst=0;}
    void impact(app::Vector3 p) {
        float t=U::Time::get_unscaledTime();
        const auto& last=bursts[(nextBurst+5)%6];
        if(t-last.start<.11f && std::hypot(last.point.x-p.x,last.point.y-p.y)<1.4f) return;
        bursts[nextBurst++%6]={p,t,tone()};
        static bool firstEmber=true,firstRadiant=true;
        const bool automatic=review::running && ((firstEmber && active.affinity=="ember") ||
                                                   (firstRadiant && active.affinity=="radiant"));
        if((captureSwing || t-captureStarted<.36f || automatic) && captureAt<0) {
            if(active.affinity=="ember") firstEmber=false;
            if(active.affinity=="radiant") firstRadiant=false;
            captureAt=t+.08f;
            captureStarted=-10;
        }
    }
    IL2CPP_INTERCEPT(void, MeleeComboMoveSword, OnCollision, app::MeleeComboMoveSword* self,
                     app::Collider* other, app::Vector3 dir, app::Vector3 point) {
        next::MeleeComboMoveSword::OnCollision(self,other,dir,point);
        if(sample.move==self) {
            if(sample.record)sample.contacts++;
            auto* spawned=self->fields._.m_hitEffectSpawnedThisFrame;
            if(!stock && spawned && spawned!=sample.lastHit && il2cpp::unity::is_valid(spawned)) {
                sample.lastHit=spawned;
                if(!sample.hitTinted) impact(il2cpp::unity::get_position(spawned));
                tint_contact(spawned);
                sample.hitTinted=true;
            }
        }
        // Broad-phase contacts include dozens of overlap checks on an empty swing.
        // Enemy bursts come from ResolveDamage after damage is confirmed.
    }
    IL2CPP_INTERCEPT(void, MeleeComboMove, OnGroundCollision, app::MeleeComboMove* self,
                     app::Vector2 point, app::Vector2 normal, app::Vector3 surface,
                     app::SurfaceMaterialType__Enum material, bool force, bool charged) {
        next::MeleeComboMove::OnGroundCollision(self,point,normal,surface,material,force,charged);
        if(enabled && !stock && !tints.empty() && sample.move) {
            if(reinterpret_cast<app::MeleeComboMove*>(sample.move)!=self) return;
            if(sample.lastSurface!=self->fields.m_effectSpawnedThisFrame) {
                sample.lastSurface=self->fields.m_effectSpawnedThisFrame;
                tint_contact(sample.lastSurface);
            }
            if(sample.lastHit!=self->fields.m_hitEffectSpawnedThisFrame) {
                sample.lastHit=self->fields.m_hitEffectSpawnedThisFrame;
                tint_contact(sample.lastHit);
            }
            if(sample.groundBurst) return;
            sample.groundBurst=true;
            impact({point.x,point.y,0});
        }
    }
    // Scale in screen space, but reproject the hit point each frame so camera
    // movement cannot drag the explosion away from the contact.
    void flame(float x,float y,float u,float scale) {
        constexpr Color red{.98f,.055f,.012f,1}, orange{1,.26f,.018f,1}, gold{1,.55f,.09f,1};
        const float flash=std::exp(-u*6.f);
        const float fade=(1-u)*(1-u);
        glow(x,y,254*scale,183*scale,red,.43f*fade);
        glow(x,y,133*scale,100*scale,red,.71f*flash);
        glow(x,y,92*scale,76*scale,orange,.93f*flash);
        glow(x,y,37*scale,28*scale,gold,.82f*flash);
        // Uneven arcs of luminous debris with separate leading and trailing hues.
        for(int i=0;i<14;++i) {
            float delay=(i%5)*.021f;
            float age=(u-delay)/(1-delay);
            if(age<0) continue;
            float angle=i*2.399963f;
            float speed=scale*(47+19*(i%5));
            float vx=std::cos(angle)*speed;
            float vy=-(.55f+.72f*std::sin(angle))*speed;
            float alpha=1-age;
            for(int j=0;j<7;++j) {
                float v=std::max(0.f,age-j*.012f);
                float d=1-std::pow(1-v,3.f);
                float px=x+vx*d;
                float py=y+vy*d+scale*(v*v*56-12*v);
                float size=scale*(5+(i%3)*1.5f)*(1.3f-.6f*v);
                glow(px,py,size*2,size*2,j<2?orange:red,alpha*(.8f-.10f*j));
                if(!j) glow(px,py,size*.83f,size, gold,alpha*.94f);
            }
        }
        for(int i=0;i<6;i++) {
            float p=u*(1+.07f*i);
            if(p>=1) continue;
            float px=x+scale*((i-2.5f)*8+10*std::sin(i+6*p)*p);
            float py=y-scale*p*(53+14*(i%4));
            glow(px,py,scale*32*(1-p),scale*(51+8*(i%4)),i%2?red:orange,.48f*(1-p));
        }
    }

    void burst(float x,float y,float seconds, Color color, float scale) {
        const float u=seconds/.54f;
        if(u<0 || u>=1) return;
        if(color.r>.99f && color.g<.6f) {
            flame(x,y,u,scale);
            return;
        }
        float fade=(1-u)*(1-u);
        if(color.r>.99f) {
            // Gold corona with a short sunburst and a small ivory center.
            glow(x,y,274*scale,190*scale,{1,.84f,.07f,1},.72f*fade);
            for(int i=0;i<8;i++) {
                float a=i*.785398f+.23f;
                for(int j=0;j<10;j++) {
                    float d=scale*(6+j*(i%2?3:5))*(.55f+u*1.6f);
                    float w=scale*(15-j);
                    glow(x+d*std::cos(a),y+d*std::sin(a),w,w,color,.72f*fade);
                }
            }
        }
        glow(x,y,102*scale,70*scale,color,.52f*fade);
        glow(x,y,31*scale,22*scale,{1,.94f,.74f,1},.64f*fade);
        // Emit in two staggered waves. Lift away from the contact and fall back.
        for(int i=0;i<16;++i) {
            float age=(u-.035f*(i%5))/(1-.035f*(i%5));
            if(age<0) continue;
            float a=i*2.39996f, r=scale*(34+12*(i%4));
            float dx=std::cos(a),dy=-.64f-.58f*std::sin(a);
            for(int j=0;j<4;++j) {
                float v=std::max(0.f,age-.019f*j);
                float d=r*(1-(1-v)*(1-v));
                float sx=x+dx*d,sy=y+dy*d+v*v*32*scale;
                glow(sx,sy,11*scale,13*scale,color,(1-age)*(.76f-.19f*j));
                if(!j) glow(sx,sy,4*scale,5*scale,{1,.87f,.52f,1},1-age);
            }
        }
    }

    bool placed=false, touched=false;
    app::Vector3 orb{};
    // Draw from the combat clock so hit refresh, pause and consumption agree.
    #include "FieldView.inl"
    void draw_marks(app::Camera* camera,float width,float height) {
        const float s=height/1080.f;
        effects.visit([&](const void* key,const std::string& kind,double seconds,bool ready) {
            auto* enemy=static_cast<app::EnemyEntity*>(const_cast<void*>(key));
            if(!enemy || !il2cpp::unity::is_valid(enemy)) return;
            auto* component=reinterpret_cast<app::Component_1*>(enemy);
            auto* go=U::Component::get_gameObject(component);
            if(!go || !U::GameObject::get_activeInHierarchy(go)) return;
            auto pos=U::Transform::get_position(U::Component::get_transform(component));
            auto screen=U::Camera::WorldToScreenPoint_2(camera,pos);
            if(screen.z<=0 || screen.x<0 || screen.x>width || screen.y<0 || screen.y>height) return;
            float x=screen.x,y=height-screen.y-23*s;
            float t=static_cast<float>(seconds);
            if(review::running && !review::marks){++review::marks;review::note("mark,"+kind);}
            if(review::running && ready && !review::sealReady){review::sealReady=true;review::note("seal-ready");}
            bool seal=kind=="radiant",fire=kind=="ember";
            Color hue=kind=="frost"?Color{.45f,.92f,1,1}:fire?Color{1,.19f,.025f,1}:seal?Color{1,.85f,.04f,1}:Color{.69f,.24f,1,1};
            float fade=seal?1.f:std::clamp(float(effects.remaining(key))*3,0.f,1.f);
            if(seal){
                float rx=36*s,ry=32*s;
                if(auto i=seals.find(key);i!=seals.end()){
                    const auto& b=i->second;
                    pos.x+=b.dx;pos.y+=b.dy;
                    auto c=U::Camera::WorldToScreenPoint_2(camera,pos);
                    pos.x+=b.rx;pos.y+=b.ry;
                    auto corner=U::Camera::WorldToScreenPoint_2(camera,pos);
                    x=c.x;y=height-c.y;
                    rx=std::clamp(std::abs(corner.x-c.x),18*s,160*s);
                    ry=std::clamp(std::abs(corner.y-c.y),18*s,160*s);
                }
                // A hollow falloff leaves the body visible. Only the transition pulses.
                float flash=genesis::sealPulse(t);
                auto* halo=glow_texture(true);
                auto light=[&](float margin,Color color){
                    float w=(rx+s*margin)*1.90f,h=(ry+s*margin)*1.90f;
                    U::GUI::set_color(color);
                    U::GUI::DrawTexture_1({x-w,y-h,2*w,2*h},halo);
                };
                light(2,{1,.84f,.12f,ready?.36f:.22f});
                if(flash>0) light(5+10*flash,{1,.9f,.46f,.68f*flash});
            } else for(int i=0;i<12;i++) {
                float phase=std::fmod(t*(fire?1.27f:.71f)+i*.618034f,1.f);
                float a=i*2.39996f-t*3.3f;
                float dx=std::cos(a)*(fire?26.f:34.f);
                float dy=fire?22-78*phase:17*std::sin(a)-16*phase;
                float px=x+s*dx,py=y+s*dy;
                float alpha=fade*std::sin(phase*3.14159f);
                glow(px,py,s*19,s*(fire?30:19),hue,.83f*alpha);
                glow(px,py,s*7,s*(fire?13:7),kind=="frost"?Color{.82f,.97f,1,1}:fire?Color{1,.7f,.09f,1}:Color{.93f,.68f,1,1},alpha);
            }
            if(!review::running)return;
            static std::set<std::string> recorded;
            auto tag=kind+(ready?"-ready":"");
            if(t>.18f && (!ready || t>=3.06f) && recorded.insert(tag).second) {
                auto path=modloader::base_path()/std::format("Mark-{}-{}.png",tag,U::Time::get_frameCount());
                U::ScreenCapture::CaptureScreenshot_1(il2cpp::string_new(path.wstring()));
            }
        });
    }

    void blade(app::Camera* camera,app::MeleeWeaponSword* sword,float height) {
        auto* stick=sword->fields.WeaponCollider;
        if(!stick || !stick->fields.WeaponBase || !stick->fields.WeaponTop) return;
        auto base=U::Transform::get_position(stick->fields.WeaponBase);
        auto tip=U::Transform::get_position(stick->fields.WeaponTop);
        if(sample.record && sample.move) {
            sample.length=std::max(sample.length,std::hypot(tip.x-base.x,tip.y-base.y));
            sample.radius=stick->fields.Radius;
        }
        auto a=U::Camera::WorldToScreenPoint_2(camera,base);
        auto b=U::Camera::WorldToScreenPoint_2(camera,tip);
        float len=std::hypot(b.x-a.x,b.y-a.y);
        if(len<5 || len>height*.4f || a.z<=0 || b.z<=0) return;
        float t=U::Time::get_unscaledTime();
        float s=height/1080.f;
        Color col=tone();
        if(!stock) {
            // The native renderer supplies the sharp core. Keep the halo translucent
            // and continuous at different zoom levels and resolutions.
            int steps=std::clamp(static_cast<int>(std::ceil(len/(4*s))),8,64);
            for(int i=0;i<steps;++i) {
                float f=.18f+.8f*i/steps;
                float x=a.x+(b.x-a.x)*f, y=height-a.y-(b.y-a.y)*f;
                float w=s*(active.affinity=="radiant"?46-22*f:32-16*f);
                glow(x,y,w,w,col,active.affinity=="radiant"?.245f:.14f);
            }
            for(int i=0;i<9;++i) {
                float f=.24f+.7f*std::fmod(i*.618034f+t*.17f,1.f);
                float p=std::fmod(t*1.9f+i*.381966f,1.f);
                float x=a.x+(b.x-a.x)*f+s*p*9*std::sin(i*4.2f+t*6);
                float y=height-a.y-(b.y-a.y)*f-p*s*(12+3*(i%6));
                glow(x,y,s*10,s*16,col,.42f*(1-p));
                glow(x,y,s*3,s*5,{1,.86f,.55f,1},.82f*(1-p));
            }
        }
        if(placed && !touched && !frozen) {
            float dx=tip.x-base.x,dy=tip.y-base.y;
            float q=std::clamp(((orb.x-base.x)*dx+(orb.y-base.y)*dy)/(dx*dx+dy*dy+.0001f),0.f,1.f);
            if(std::hypot(base.x+q*dx-orb.x,base.y+q*dy-orb.y)<.68f) {
                if(!stock) impact(orb);
                strike();
                touched=true;
            }
        }
    }

    // The WotW tracker uses ChargeJump for Launch and MeditateSpell for Regenerate.
    // Avoid cut content, story flags and temporary equipment such as the torch.
    void grant_practice_skills(app::GameController* game) {
        using namespace app::classes;
        using A=app::AbilityType__Enum;
        using E=app::EquipmentType__Enum;
        using B=app::SpellInventory_Binding__Enum;
        struct Skill { A ability; E item; };
        static constexpr Skill skills[]{
            {A::Bash,E::Ability_Bash},
            {A::DoubleJump,E::Ability_DoubleJump},
            {A::ChargeJump,E::Spell_ChargeJump},
            {A::Glide,E::AutoAbility_Glide},
            {A::WaterBreath,E::AutoAbility_WaterBreath},
            {A::Grenade,E::Spell_StickyMine},
            {A::SpiritLeash,E::Ability_Leash},
            {A::GlowSpell,E::Spell_Glow},
            {A::SpiritSpearSpell,E::Spell_Spear},
            {A::MeditateSpell,E::Spell_Meditate},
            {A::Bow,E::Weapon_Bow},
            {A::Hammer,E::Weapon_Hammer},
            {A::Sword,E::Weapon_Sword},
            {A::Digging,E::Ability_Digging},
            {A::DashNew,E::AutoAbility_Dash},
            {A::WaterDash,E::AutoAbility_WaterDash},
            {A::ChakramSpell,E::Spell_Chakram},
            {A::Blaze,E::Spell_Blaze},
            {A::FeatherFlap,E::Ability_FeatherFlap},
            {A::TurretSpell,E::Spell_Turret},
            {A::DamageUpgradeA,E::AutoAbility_DamageUpgradeA},
            {A::DamageUpgradeB,E::AutoAbility_DamageUpgradeB},
            {A::WallJump,E::None},
            {A::BowCharge,E::None},
            {A::WeaponCharge,E::None},
        };
        static_assert([]{
            for(size_t i=0;i<std::size(skills);i++)
                for(size_t j=0;j<i;j++)
                    if(skills[i].ability==skills[j].ability ||
                       (skills[i].item!=E::None && skills[i].item==skills[j].item)) return false;
            return true;
        }());
        auto* chars=types::Characters::get_class()->static_fields;
        auto* p=chars->HasSein?chars->m_sein:nullptr;
        auto* menu=Game::UI::get_Menu();
        if(!inWorld || Grdk::Wrapper::get_InitializedOk() || !p || !il2cpp::unity::is_valid(p) ||
           !p->fields.PlayerAbilities || !p->fields.PlayerSpells || (menu && menu->fields.m_isPaused) ||
           GameController::get_InputLocked(game) || GameController::get_IsSuspended(game)) {
            feedback="Local practice and player control required.";
            return;
        }
        auto* abilities=p->fields.PlayerAbilities;
        auto* spells=p->fields.PlayerSpells;
        int owned=0;
        for(auto [ability,item]:skills) {
            if(!PlayerAbilities::HasAbility(abilities,ability)){
                PlayerAbilities::SetAbility(abilities,ability,true);
                if(item!=E::None) SpellInventory::AddNewSpellToInventory(spells,item,true);
            }
            if(PlayerAbilities::HasAbility(abilities,ability)) ++owned;
            else modloader::info("Genesis",std::format("Unconfirmed ability {}",int(ability)));
        }
        auto bind_empty=[&](B button,E item){
            if(SpellInventory::GetBoundEquipmentType(spells,button)==E::None &&
               !SpellInventory::IsItemBound(spells,item))
                SpellInventory::UpdateBinding_2(spells,button,item);
        };
        bind_empty(B::ButtonX,E::Weapon_Sword);
        bind_empty(B::ButtonY,E::Spell_Meditate);
        bind_empty(B::ButtonB,E::Weapon_Bow);
        feedback=std::format("{}/{} skills owned. Open the ability wheel.",owned,std::size(skills));
        modloader::info("Genesis",feedback);
    }

    void toggle_orb(){
            auto* chars=app::classes::types::Characters::get_class()->static_fields;
            if(placed) {
                placed=false;
                feedback="Practice orb dismissed.";
            } else if(chars->HasSein && chars->m_sein) {
                orb=app::classes::SeinCharacter::get_Position(chars->m_sein);
                orb.x-=1.55f;
                orb.y+=.75f;
                placed=true;
                feedback="Strike the orb on your left.";
            }
        }
    void toggle_capture(){
            captureSwing = !captureSwing;
            captureAt=-1;
            feedback = captureSwing ? "Next swing capture armed." : "Swing capture canceled.";
        }
    void screenshot(){
            auto path = modloader::base_path() / std::format("Genesis-{}-{}.png", stock?"stock":active.affinity, U::Time::get_frameCount());
            U::ScreenCapture::CaptureScreenshot_1(il2cpp::string_new(path.wstring()));
        }
    void restore_loadout(){
        if(!restoreGear || sample.move || !tints.empty())return;
        regen.kind=forge.recovery;
        change(forge.enabled?forge.equipped[0]:0);
        for(int w=1;w<Forge::weaponCount;w++)arsenal.select(Weapon(w),forge.enabled?forge.equipped[w]:0);
        restoreGear=false;
    }
    void update_seeker();
    int light_balance();
    enum class BarrierCue {Raise,Contact,Break};
    void barrier_sound(app::SeinCharacter*,BarrierCue);
    #include "ReviewRun.inl"
    #include "PracticeMenu.inl"
    void label(float,float,const std::string&,Color);
    #include "IconTint.inl"
    #include "Torch.inl"
    #include "Shield.inl"
    #include "TorchBaseline.inl"
    #include "IconReview.inl"
    #include "WheelReview.inl"
    #include "ShieldIconsReview.inl"
    // Disposable StandardCheck world only. Use the same input paths and
    // persistence as the debugger, then leave via the native title screen.
    void review_skull_edits(app::GameController* self,float now){
        using namespace app::classes;
        static int step=0;
        static float due=0;
        if(now<due)return;
        auto* menu=Game::UI::get_Menu();
        if(!menu || worldClient || SaveSlotsManager::get_CurrentSlotIndex()!=1){
            review::finish("unexpected skull test world");return;
        }
        if(step==0){
            if(talents.skulls.mask!=3075 || talents.skulls.titanBonus!=60 || talents.skulls.wrathBonus!=70 ||
               talents.skulls.colossusBonus!=40 || talents.skulls.furyBonus!=30){review::finish("new game lost skulls");return;}
            if(GameController::get_InputLocked(self) || GameController::get_IsSuspended(self))return;
            MenuScreenManager::ShowMenuScreen(menu,ScreenId::Inventory,true,false,true);
        }else if(step==1){
            if(!book()){review::finish("inventory did not open");return;}
            enter_debug(0);cursor=SkullRow;
        }else if(step<=12){
            constexpr unsigned keys[]={Accept,Accept,Down,Right,Down,Left,Down,Right,Down,Accept,0};
            pending=keys[step-2];menu_update();
            if(step==12){
                if(!open || debugSkull!=Skull::Famine || talents.skulls.mask!=3078 || talents.skulls.wrathBonus!=80 ||
                   talents.skulls.colossusBonus!=30 || talents.skulls.furyBonus!=40){
                    review::finish("debugger skull selection failed");return;
                }
                U::ScreenCapture::CaptureScreenshot_1(il2cpp::string_new((modloader::base_path()/"SkullDebug.png").wstring()));
            }
        }else if(step==13){
            pending=Back;menu_update();
            if(debugSkull>=0 || !open){review::finish("debugger skull back failed");return;}
            leave_debug();MenuScreenManager::HideMenuScreen(menu,false,true);
        }else{
            if(GameController::get_InputLocked(self) || GameController::get_IsSuspended(self))return;
            setupCheck=false;standardCheck=false;
            review::profiles=review::switchCheck=true;
            review::visits=review::profileIndex=1;
            review::loaded=review::continuing=false;
            review::profileSince=-1;
            GameController::GoBackToMainMenu(self,false,app::RestartReason__Enum::Quit);
            return;
        }
        due=now+(step==0 || step==12 || step==13?1.f:.35f);
        ++step;
    }
    IL2CPP_INTERCEPT(void, GameController, Update, app::GameController* self) {
        next::GameController::Update(self);
        release_effects(U::Time::get_unscaledTime(),!inWorld);
        if(!inWorld && pacedCharge) restore_charge();
        if(enabled) clean_regen_colors(!inWorld);
        if(!enabled) return;
        static float last=U::Time::get_unscaledTime();
        auto now=U::Time::get_unscaledTime();
        float dt=std::clamp(now-last,0.f,.1f);
        last=now;
        if(!frozen) elapsed+=dt;
        practice.advance(dt,frozen);
        // Poll mouse edges per rendered frame. FixedUpdate can skip wheel ticks.
        if(!review::running){
            if(campaignOpen && campaign.skullCursor>=0)skull_pointer(campaign.skullCursor,campaign.skulls,now);
            else if(!campaignOpen && open && debugSkull>=0)skull_pointer(debugSkull,talents.skulls,now);
        }
        if(campaignOpen){update_campaign(self);return;}
        if(!inWorld && worldOpened>=0)dispatch_world();
        if(review::profiles && review::playing()){
            using namespace app::classes;
            if(review::switchCheck && !inWorld)load_talents(false);
            if(U::Input::GetKeyDown_1(Key::Escape) || std::filesystem::exists(modloader::base_path()/"stop.flag")){
                review::finish("profiles interrupted");return;
            }
            static int vendor=0,balance=0,vendorPrice=0;
            const auto vendorSlot=review::utilityCheck?app::SpiritShardType__Enum::Vitality:app::SpiritShardType__Enum::TripleJump;
            auto utilityInventory=[](bool purchased){
                return talents.enabled && forge.enabled && burstRewards && !forge.owned && talents.shrines.empty() &&
                    talents.pickups.size()==size_t(purchased) && talents.budget()==int(purchased) &&
                    talents.pickups.contains(genesis::mapShards[0])==purchased;
            };
            static float since=-1;
            static float vendorDeadline=0;
            static float due=0;
            if(vendor){
                if(now<due)return;
                auto* menu=Game::UI::get_Menu();
                auto* player=regen_player();
                if(!menu || !player || !worldClient || SaveSlotsManager::get_CurrentSlotIndex()!=1){
                    review::finish("vendor context lost");return;
                }
                auto* shards=player->fields.PlayerSpiritShards;
                if(!shards){review::finish("vendor inventory unavailable");return;}
                if(vendor==-2){
                    // The NPC supplies the inventory. Opening the panel directly
                    // bypasses the interaction and can leave an empty grid.
                    if(now>vendorDeadline){review::finish("Twillen interaction unavailable");return;}
                    due=now+.25f;
                    auto* loader=types::InstantLoadScenesController::get_class()->static_fields->Instance;
                    if(!loader || InstantLoadScenesController::get_IsLoading(loader) ||
                       GameController::get_InputLocked(self) || !player->fields.Abilities)return;
                    auto* wrapper=player->fields.Abilities->fields.InteractionWrapper;
                    auto* state=wrapper?wrapper->fields.State:nullptr;
                    if(!state || state->fields.m_isInNPCInteraction)return;
                    auto* target=SeinInteraction::GetAvailableInteractable(state);
                    if(!target)return;
                    const void* type=target->klass;
                    if(type!=types::ShardTraderEntity::get_class() && type!=types::ShardTraderNPC::get_class()){
                        review::finish("interaction target is not Twillen");return;
                    }
                    auto* stock=type==types::ShardTraderEntity::get_class()
                        ?reinterpret_cast<app::ShardTraderEntity*>(target)->fields.ShardsInStock
                        :reinterpret_cast<app::ShardTraderNPC*>(target)->fields.ShardsInStock;
                    review::note(std::format("Twillen interaction stock {}",stock?stock->fields._size:-1));
                    vendor=-1;vendorDeadline=now+35.f;
                    SeinInteraction::StartInteraction(state,target);
                    return;
                }
                if(vendor==-1 || (vendor==5 && GameController::get_InputLocked(self))){
                    if(vendor==5 && (now>vendorDeadline || menu->fields.CurrentScreen==ScreenId::ShardsShop)){
                        review::finish("Twillen closing dialogue stuck");return;
                    }
                    if(menu->fields.CurrentScreen!=ScreenId::ShardsShop){
                        if(now>vendorDeadline){review::finish("Twillen interaction did not open shop");return;}
                        // Only advance dialogue in the verified vendor interaction on the test copy.
                        due=now+.65f;
                        auto* boxes=U::Object::FindObjectsOfType_1(il2cpp::get_runtime_type(types::NPCMessageBox::get_class()));
                        if(boxes && boxes->max_length==1){
                            auto* box=reinterpret_cast<app::NPCMessageBox*>(boxes->vector[0]);
                            if(!box || !il2cpp::unity::is_valid(box) || NPCMessageBox::get_IsSuspended(box))return;
                            auto& f=box->fields;
                            if(f.m_state==app::NPCMessageBox_State__Enum::Writing && f.MessageBox){
                                MessageBox::FinishWriting(f.MessageBox);return;
                            }
                            if(f.m_state!=app::NPCMessageBox_State__Enum::Completed || f.m_remainingWaitTime>0)return;
                            review::note(std::format("Twillen dialogue X {} Y {} A {} B {}",!!f.XInteractionBinding,!!f.YInteractionBinding,!!f.AInteractionBinding,!!f.BInteractionBinding));
                            if(vendor==-1 && f.XInteractionBinding && f.XInteractionBinding->fields.Action){
                                NPCMessageBox::EndMessageBox(box,f.XInteractionBinding->fields.Action);
                            }else{
                                auto* cmd=types::Input_Cmd::get_class()->static_fields->DialogueAdvance;
                                if(!cmd)return;
                                auto& key=cmd->fields;
                                const bool before=key.IsPressed,was=key.WasPressed,used=key.Used;
                                key.IsPressed=true;key.WasPressed=key.Used=false;
                                NPCMessageBox::UpdateComplete(box);
                                key.IsPressed=before;key.WasPressed=was;key.Used=used;
                            }
                            return;
                        }
                        auto* prompts=U::Object::FindObjectsOfType_1(il2cpp::get_runtime_type(types::InteractiveMessageBox::get_class()));
                        if(prompts && prompts->max_length==1){
                            auto* box=reinterpret_cast<app::InteractiveMessageBox*>(prompts->vector[0]);
                            if(box && il2cpp::unity::is_valid(box) && box->fields.m_state==app::InteractiveMessageBox_State__Enum::Completed)
                                InteractiveMessageBox::Complete(box);
                        }
                        return;
                    }
                    vendor=1;due=now+1.f;return;
                }
                if(vendor==4){
                    sync_world();
                    const bool shard=PlayerSpiritShards::HasShard(shards,vendorSlot);
                    bool flagsMatch=true;
                    for(int i=0;i<genesis::rewardCount;++i){
                        const bool expected=review::utilityCheck?i==0:i==1 || i==26 || i==42 || i==47 || i==51;
                        if(world_flag(i)!=expected){
                            flagsMatch=false;
                            review::note(std::format("Unexpected post-purchase reward flag {}",i));
                        }
                    }
                    review::note(std::format("Twillen spent {} expected {} flags match {} owned {} points {} shard {}",balance-light_balance(),vendorPrice,flagsMatch,forge.owned,talents.budget(),shard));
                    const bool ok=balance-light_balance()==vendorPrice && flagsMatch && !shard &&
                        (review::utilityCheck?utilityInventory(true):talents.budget()==2 &&
                        talents.pickups.contains(genesis::mapShards[1]) && talents.shrines.size()==1 && talents.shrines.contains("seed-4") &&
                        forge.owned==(Forge::bit(0,5)|Forge::bit(5,4)|Forge::bit(3,4)));
                    if(!ok){review::finish("vendor reward mismatch");return;}
                    vendor=5;vendorDeadline=now+30.f;return;
                }
                if(vendor==5){
                    if(now>vendorDeadline){review::finish("vendor checkpoint unavailable");return;}
                    if(GameController::get_InputLocked(self) || !GameController::IsOriInSafeSpotForCheckpoint(self))return;
                    GameController::CreateCheckpointWithSave(self);
                    vendor=6;due=now+3.f;return;
                }
                if(vendor==6){
                    // Visit vanilla first so live inventory cannot satisfy the reload check.
                    vendor=0;
                    ++review::visits;review::profileIndex=0;
                    review::continuing=review::loaded=false;
                    review::profileSince=since=-1;
                    GameController::GoBackToMainMenu(self,false,app::RestartReason__Enum::Quit);
                    return;
                }
                if(menu->fields.CurrentScreen!=ScreenId::ShardsShop){review::finish("vendor closed");return;}
                auto* screens=U::Object::FindObjectsOfType_1(il2cpp::get_runtime_type(types::SpiritShardsShopScreen::get_class()));
                if(!screens || screens->max_length!=1){review::finish("vendor screen missing");return;}
                auto* screen=reinterpret_cast<app::SpiritShardsShopScreen*>(screens->vector[0]);
                auto* stock=shards->fields.InventoryItemsAvailableToBuy;
                auto* grid=screen->fields.Grid;
                auto* items=grid?grid->fields.m_itemsCache:nullptr;
                if(vendor==1){
                    review::note(std::format("Twillen offers {} grid {}",stock?stock->fields._size:-1,items?items->fields._size:-1));
                    if(!stock || !stock->fields._size){review::finish("vendor stock empty");return;}
                    bool offered=false;
                    for(auto id:il2cpp::ListIterator(stock))offered|=id==vendorSlot;
                    if(!offered){review::finish("vendor target not offered");return;}
                    if(!items || !items->fields._size){review::finish("vendor grid empty");return;}
                }
                auto* item=SpiritShardsShopScreen::GetActualInventoryItem(screen,vendorSlot);
                if(!item){review::finish("vendor slot missing");return;}
                if(vendor==1)SpiritShardsShopScreen::FocusOnShard(screen,item);
                if(vendor==2)U::ScreenCapture::CaptureScreenshot_1(il2cpp::string_new((modloader::base_path()/"TwillenRandom.png").wstring()));
                if(vendor==3){
                    auto* selected=SpiritShardsShopScreen::get_SelectedSpiritShard(screen);
                    review::note(std::format("Twillen initialized {} selected {} target {}",screen->fields.m_isInited,
                        selected?int(selected->fields.m_type):-1,int(item->fields.m_type)));
                    if(!selected || selected->fields.m_type!=vendorSlot){review::finish("vendor wrong item");return;}
                    if(!SpiritShardsShopScreen::CanPurchase(screen)){review::finish("vendor cannot purchase");return;}
                    SpiritShardsShopScreen::CompletePurchase(screen);
                    MenuScreenManager::HideMenuScreen(menu,false,true);
                }
                ++vendor;due=now+1.f;return;
            }
            if(!review::switchCheck || !review::continuing || !inWorld || !regen_player() ||
               GameController::get_InputLocked(self) || GameController::get_IsRestarting(self))return;
            if(since<0)since=now;
            if(now-since<3)return;
            load_talents(true);
            int slot=SaveSlotsManager::get_CurrentSlotIndex();
            review::note(std::format("Gameplay visit {} slot {} randomizer {} forge {} file {}",review::visits,slot,worldClient,forge.randomized,talentFile.string()));
            if(review::skullCheck){
                if(slot!=1 || worldClient || forge.randomized || forge.enabled || !talents.enabled ||
                   talentFile.empty() || talents.skulls.mask!=3078 || talents.skulls.titanBonus!=60 ||
                   talents.skulls.colossusBonus!=30 || talents.skulls.furyBonus!=40 ||
                   talents.skulls.wrathBonus!=80 || int(GameController::get_GameDifficultyMode(self))!=2){
                    review::finish("skull reload mismatch");return;
                }
                review::note("skull overrides restored");
                review::finish("standard ready");return;
            }
            if(slot!=review::profileIndex || worldClient!=(slot!=0) || forge.randomized!=worldClient || talentFile.empty() ||
               (worldClient && savedCampaign.seedValue()!=(slot==2?"67897":"12345"))){
                review::finish("gameplay mismatch");return;
            }
            if(worldClient){
                sync_world();
                const bool second=slot==2;
                const auto folder=worldFolder(slot),session=modloader::base_path();
                auto bytes=[](const std::filesystem::path& path){
                    // FileSeedSource reads the generated seed in Windows text mode.
                    std::ifstream in(path);
                    return std::string(std::istreambuf_iterator<char>(in),std::istreambuf_iterator<char>());
                };
                const auto parsed=bytes(session/"parsed-seed.txt");
                const bool seed=!parsed.empty() && parsed==bytes(folder/"world.wotwr");
                const auto settings=bytes(session/"settings.json");
                const auto snapshot=session/"loaded-client.json";
                const auto mismatch=genesis::preferenceMismatch(
                    genesis::Json::parse(settings,nullptr,false),genesis::Json::parse(bytes(snapshot),nullptr,false));
                if(!mismatch.empty()){
                    review::note("Client preference mismatch: "+mismatch);
                    review::finish("client settings mismatch");return;
                }
                std::error_code ec;
                std::filesystem::rename(snapshot,session/std::format("client-visit-{}.json",review::visits),ec);
                if(ec){review::finish("could not archive settings snapshot");return;}
                review::note("All 22 client preferences, controller mode and cursor confinement matched");
                int minimap=-1;
                float shake=-1;
                std::ifstream(session/"loaded-options.txt")>>minimap>>shake;
                const int difficulty=int(GameController::get_GameDifficultyMode(self));
                const bool options=!settings.empty() && genesis::Json::parse(settings,nullptr,false)==
                    genesis::Json::parse(bytes(folder/"settings.json"),nullptr,false) &&
                    difficulty==(second?2:1) && minimap==int(!second) && std::abs(shake-(second?.65f:.95f))<.001f;
                const bool purchased=vendorPrice>0 && review::visits==3 && !second;
                const bool rewards=review::utilityCheck?utilityInventory(purchased):burstRewards && forge.enabled && talents.enabled==!second &&
                    (second ? talents.pickups.empty() && talents.shrines.empty() && forge.owned==Forge::bit(0,3) :
                     talents.budget()==2 && talents.pickups.contains(genesis::mapShards[1]) &&
                     talents.shrines.size()==1 && talents.shrines.contains("seed-4") &&
                     forge.owned==(Forge::bit(0,5)|Forge::bit(int(Weapon::Burst),4)|(purchased?Forge::bit(3,4):0)));
                bool flags=true;
                for(int i=0;i<genesis::rewardCount;++i){
                    const bool expected=review::utilityCheck?(purchased && i==0):second?i==29:i==1 || i==26 || i==47 || i==51 || (purchased && i==42);
                    if(world_flag(i)!=expected){flags=false;review::note(std::format("unexpected reward flag {}",i));}
                }
                review::note(std::format("Seed {} parsed match {} settings {} difficulty {} minimap {} shake {} rewards {} native flags {}",
                    savedCampaign.seedValue(),seed,options,difficulty,minimap,shake,rewards,flags));
                if(!seed || !options || !rewards || !flags){review::finish("resume state mismatch");return;}
                if(purchased){
                    auto* shards=regen_player()->fields.PlayerSpiritShards;
                    review::note(std::format("Twillen reload balance {} expected {} owned {}",light_balance(),balance-vendorPrice,forge.owned));
                    const bool intact=shards && !PlayerSpiritShards::HasShard(shards,vendorSlot) &&
                        light_balance()==balance-vendorPrice;
                    review::finish(intact?"vendor ready":"vendor reload mismatch");return;
                }
                if(!second && review::visits==1 && std::filesystem::exists(session/"vendor.flag")){
                    genesis::LightGrant grant;grant.move(1);
                    std::ifstream priceFile(session/"vendor.flag");
                    if(!(priceFile>>vendorPrice) || vendorPrice<=0 || vendorPrice>grant.amount()){
                        review::finish("vendor price missing or invalid");return;
                    }
                    auto* menu=Game::UI::get_Menu();
                    if(!menu || !add_debug_light(grant)){review::finish("vendor setup failed");return;}
                    balance=light_balance();
                    auto* player=regen_player();
                    const auto pos=SeinCharacter::get_Position(player);
                    review::visit_point(player,{-281.3f,-4236.4f,pos.z});
                    vendor=-2;due=now+1.f;vendorDeadline=now+12.f;return;
                }
            }else if(talents.budget()!=0 || !talents.shrines.empty() || forge.owned!=0 || talents.enabled){
                review::finish("unexpected vanilla rewards");return;
            }
            constexpr int twoSeeds[]={0,1,2,1,2,0};
            if(++review::visits==(review::secondSeed?int(std::size(twoSeeds)):3) && !vendorPrice){review::finish("switches ready");return;}
            review::profileIndex=review::secondSeed?twoSeeds[review::visits]:1-slot;
            review::continuing=review::loaded=false;
            review::profileSince=since=-1;
            GameController::GoBackToMainMenu(self,false,app::RestartReason__Enum::Quit);
            return;
        }
        if(standardCheck && review::playing() && review::loaded){
            static float since=U::Time::get_unscaledTime();
            float t=U::Time::get_unscaledTime()-since;
            if(t>75 || std::filesystem::exists(modloader::base_path()/"stop.flag")){review::finish("standard timeout");return;}
            if(inWorld && regen_player()){
                load_talents(true);
                if(!talentFile.empty() && t>7){
                    if(genesis::unified() && !savedAt(campaignRoot(),1)){
                        static float attempt=-1;
                        if(t>attempt+3 && app::classes::SaveSlotsManager::get_CurrentSlotIndex()==1 &&
                           !worldClient && app::classes::GameController::IsOriInSafeSpotForCheckpoint(self)){
                            attempt=t;
                            app::classes::GameController::CreateCheckpointWithSave(self);
                        }
                        return;
                    }
                    int difficulty=int(app::classes::GameController::get_GameDifficultyMode(self));
                    if(review::skullCheck){
                        if(difficulty!=2 || !talents.enabled || forge.enabled || forge.randomized){
                            review::finish("skull world options mismatch");return;
                        }
                        review_skull_edits(self,now);return;
                    }
                    review::note(std::format("Standard difficulty {} talents {} elements {} randomized {}",difficulty,talents.enabled,forge.enabled,forge.randomized));
                    review::finish(difficulty==2 && talents.enabled && !forge.enabled && !forge.randomized?"standard ready":"standard mismatch");
                }
            }
            return;
        }
        if(worldCheck && review::playing()){
            if(std::filesystem::exists(modloader::base_path()/"stop.flag") || U::Input::GetKeyDown_1(Key::Escape)){review::finish("stopped");return;}
            if(review::loaded){
                static auto start=now;
                if(now-start>70){review::finish("world timeout");return;}
                if(inWorld && regen_player() && !app::classes::GameController::get_InputLocked(self)){
                    load_talents(true);sync_world();
                    if(!talentFile.empty() && forge.randomized && (talents.enabled || review::secondSeed)){
                        static auto since=now;
                        using namespace app::classes;
                        float t=now-since;
                        auto* player=regen_player();
                        static auto home=SeinCharacter::get_Position(player);
                        static int phase=0;
                        if(phase==0 && t>3){
                            U::ScreenCapture::CaptureScreenshot_1(il2cpp::string_new((modloader::base_path()/"World.png").wstring()));
                            phase=1;
                        }
                        if(review::fragmentCheck){
                            if(t>4)review::test_fragments(player,now,home);
                            return;
                        }
                        // Mixed goals change placements. Save this new world for a Continue preview.
                        if(review::goalCheck || review::utilityCheck){
                            static float requestedAt=-1;
                            if(phase==1 && t>4 && GameController::IsOriInSafeSpotForCheckpoint(self)){
                                GameController::CreateCheckpointWithSave(self);
                                requestedAt=now;phase=2;
                            }else if(phase==2 && now-requestedAt>3){
                                review::finish(savedCampaign.seedValue()=="12345" && forge.enabled && talents.enabled?
                                    "world ready":"mixed goal world mismatch");
                            }
                            return;
                        }
                        static bool resuming=std::filesystem::exists(modloader::base_path()/"resume.flag");
                        // Seed 12345 has different placements for each reward table.
                        const int slotIndex=burstRewards?26:fangReward?23:26;
                        const int returnPhase=review::secondSeed?2:burstRewards?5:4;
                        auto verify=[&](){
                            if(review::secondSeed){
                                review::note(std::format("seed {} Umbral Edge {} mask {} talents {}",savedCampaign.seedValue(),world_flag(29),forge.owned,talents.enabled));
                                return savedCampaign.seedValue()=="67897" && !talents.enabled && forge.enabled &&
                                    int(GameController::get_GameDifficultyMode(self))==2 &&
                                    world_flag(29) && !world_flag(51) && forge.owned==Forge::bit(0,3);
                            }
                            bool intact=(fangReward?forge.unlocked(0,5) && world_flag(47):forge.unlocked(3,1) && world_flag(39)) && talents.budget()==2 && talents.pickups.contains(genesis::mapShards[1]) &&
                                talents.shrines.size()==1 && savedCampaign.seedValue()=="12345" && world_flag(1) && world_flag(slotIndex);
                            review::note(std::format("seed {} points {} weapon {} shrine points {} flags {} {} {}",savedCampaign.seedValue(),talents.budget(),
                                fangReward?forge.unlocked(0,5):forge.unlocked(3,1),talents.shrines.size(),world_flag(fangReward?47:39),world_flag(1),world_flag(slotIndex)));
                            if(burstRewards)intact=intact && forge.unlocked(int(Weapon::Burst),4) && world_flag(51);
                            return intact;
                        };
                        if(resuming){
                            if(t>5){
                                if(legacyRewards){
                                    bool intact=forge.unlocked(4,1) && talents.budget()==1 && talents.pickups.contains(18) &&
                                        savedCampaign.seedValue()=="12345" && world_flag(43) && world_flag(0);
                                    review::finish(intact?"resume ready":"legacy resume failed");
                                }else review::finish(verify()?"resume ready":"resume failed");
                            }
                            return;
                        }
                        if(t<4)return;
                        static float moved=0;
                        if(phase>=1 && phase<returnPhase){
                            const int indices[]={slotIndex,1,fangReward?47:39,51};
                            app::Vector3 sites[]={{-851.85f,-4403.19f,home.z},{-439.52f,-4461.38f,home.z},{-332.26f,-4437.58f,home.z},{955.73f,-4147.91f,home.z}};
                            if(burstRewards){sites[0]={-231.5f,-3868.9f,home.z};sites[2]={-597.37f,-4548.30f,home.z};}
                            else if(fangReward){sites[0]={-282.5f,-4012.5f,home.z};sites[2]={567.34f,-4443.36f,home.z};}
                            auto target=sites[review::secondSeed?3:phase-1];
                            auto index=review::secondSeed?29:indices[phase-1];
                            if(!moved){
                                if(!burstRewards && fangReward && phase==1){
                                    auto* spells=player->fields.PlayerSpells;
                                    auto* skills=player->fields.PlayerAbilities;
                                    if(!PlayerAbilities::HasAbility(skills,app::AbilityType__Enum::Sword)){
                                        PlayerAbilities::SetAbility(skills,app::AbilityType__Enum::Sword,true);
                                        SpellInventory::AddNewSpellToInventory(spells,app::EquipmentType__Enum::Weapon_Sword,true);
                                    }
                                    SpellInventory::UpdateBinding_2(spells,Slot::ButtonX,app::EquipmentType__Enum::Weapon_Sword);
                                }
                                review::visit_point(player,target);
                                moved=now;
                            }else if(!world_flag(index) && now-moved<6){
                                if(!burstRewards && fangReward && phase!=2){
                                    float elapsed=now-moved;
                                    if(elapsed>1 && std::fmod(elapsed,.64f)<.1f)review::attackUntil=U::Time::get_time()+.08f;
                                    target.x+=std::sin(elapsed*3)*1.25f;
                                    target.y-=.6f;
                                }else target.y-=std::min(1.5f,now-moved);
                                SeinCharacter::set_Position(player,target);
                                SeinCharacter::set_Speed(player,{0,0,0});
                            }else if(now-moved>3){
                                review::note(std::format("reward {} collected {}",genesis::rewardName(index),world_flag(index)));
                                phase++;moved=0;
                            }
                        }else if(phase==returnPhase){
                            review::visit_point(player,home);phase++;moved=now;
                        }else if(phase==returnPhase+1 && now-moved>3){
                            if(!GameController::IsOriInSafeSpotForCheckpoint(self))return;
                            if(!verify()){review::finish("pickup check failed");return;}
                            GameController::CreateCheckpointWithSave(self);
                            review::note("Requested post-reward checkpoint");
                            ++phase;moved=now;
                        }else if(phase==returnPhase+2 && now-moved>3){
                            review::finish(verify()?"world ready":"pickup check failed");
                        }
                    }
                }
            }
            return;
        }
        const bool reviewing=review::playing();
        if(!reviewing)load_talents(inWorld);
        if(inWorld && regen_player()){
            combat.restrictChanges=talents.combatLock;
            const auto* ui=app::classes::Game::UI::get_Menu();
            combat.tick(U::Time::get_deltaTime(),open || (ui && ui->fields.m_isPaused) ||
                app::classes::GameController::get_IsSuspended(self),app::classes::ShrineCombat::IsAnyShrineRunning(),false);
            if(combat.locked())shopConfirm=false;
        }else combat={};
        if(reviewing){review::run(self);if(review::wheelTesting && !review::originalCheck)update_torch(self);return;}
        if(inWorld)sync_world();
        restore_loadout();
        if(review::talentCheck && inWorld && !talents.enabled){
            talents.enabled=true;
            for(int i=1;i<=5;i++)talents.pickups.insert(i);
            talents.toggle(0,4);talents.toggle(0,8);
            if(light_balance()<genesis::Talents::refundCost)add_debug_light(genesis::LightGrant{});
            talentTree=0;talentNode=12;
            if(!std::filesystem::exists(modloader::base_path()/"shop.flag"))change(1);
            save_talents();
        }
        menu_update();
        update_seeker();
        static bool masteryRun=false;
        if(masteryRun && inWorld)check_mastery(now);
        else if(review::talentCheck && open && talentPage && tabShot && !std::filesystem::exists(modloader::base_path()/"shop.flag")){
            // Feed the same button edges the controller handler consumes on the next frame.
            struct Step {int tree,node,spent;unsigned button;const char* picture;};
            static constexpr Step steps[]={
                {0,12,2,Accept,nullptr},{0,12,3,Up,"Allocated"},
                {0,8,3,Accept,nullptr},{0,8,3,Down,"Required"},
                {0,12,3,Accept,nullptr},{0,12,2,Up,nullptr},
                {0,8,2,Up,nullptr},{0,4,2,Up,nullptr},{0,4,2,Right,nullptr},
                {4,0,0,Down,nullptr},{4,0,0,Up,"ArcBranch"},
                {4,0,0,Right,nullptr},{3,0,0,Right,nullptr},{1,0,0,Right,"SpikeBranch"},{2,0,0,Right,nullptr},
                {15,0,0,Right,"SpiritStarBranch"},{16,0,0,Right,"BlazeBranch"},
                {12,0,0,Right,"Offense"},{0,0,2,Up,nullptr},{0,0,2,Right,"TreeSelector"},
                {13,0,0,Down,"GeneralUtility"},{13,0,0,Right,nullptr},{5,0,0,Up,"Utility"},
                {5,0,0,Right,nullptr},{14,0,0,Down,"GeneralMovement"},{14,0,0,Right,nullptr},
                {8,0,0,Right,"DoubleJump"},{10,0,0,Right,nullptr},{9,0,0,Right,nullptr},
                {11,0,0,Right,nullptr},{6,0,0,Up,"Movement"},{6,0,0,Right,nullptr},
                {7,0,0,Down,"Seeker"},{7,0,0,Up,nullptr},{7,0,0,Left,nullptr},
                {6,0,0,Left,nullptr},{5,0,0,Left,nullptr},{0,0,2,Down,nullptr},
                {0,0,2,Down,nullptr},{0,0,2,0,nullptr}
            };
            static size_t step=0;
            static float due=now+.65f;
            if(step<std::size(steps) && now>=due){
                auto check=steps[step];
                bool ok=talentTree==check.tree && talentNode==std::max(check.node,genesis::firstNode(check.tree)) && talents.spent(check.tree)==check.spent &&
                        talents.unspent()==5-talents.spent(0) && talents.valid() && branchFocus==(step>=8 && step!=10 && step!=33 && step<39) &&
                        treeSelector.top==((step>=19 && step<=20) || (step>=23 && step<=24) || (step>=31 && step<=32) || (step>=34 && step<=37));
                static int beforeRefund=0;
                if(step==0)beforeRefund=light_balance();
                if(step==3)ok=ok && feedback==talents.hint(0,8) && light_balance()==beforeRefund;
                if(step==5)ok=ok && light_balance()==beforeRefund-genesis::Talents::refundCost;
                if(check.picture)U::ScreenCapture::CaptureScreenshot_1(il2cpp::string_new((modloader::base_path()/(std::string(check.picture)+".png")).wstring()));
                if(!ok || !check.button){
                    if(ok)masteryRun=true;
                    else std::ofstream(modloader::base_path()/"allocation-result.txt")<<std::format("step {} tree {} node {} spent {}",step,talentTree,talentNode,talents.spent(talentTree));
                    step=std::size(steps);
                }else{pending=check.button;step++;due=now+.23f;}
            }
        }
        if(review::talentCheck && book() && std::filesystem::exists(modloader::base_path()/"shop.flag"))
            check_store();
        if(!inWorld){paidShopSave.clear();storyTorchQueued=grantOnResume=queuedCast=false;return;}
        if(trainingEnemy.queued && !book() && !app::classes::GameController::get_InputLocked(self) && regen_player() && trainingEnemy.ready()){
            auto at=app::classes::SeinCharacter::get_Position(regen_player());
            at.x+=4.f;at.y+=.2f;
            feedback=trainingEnemy.spawn(at)?"Practice enemy placed.":"Red mantis unavailable in this area.";
        }
        auto* menu=app::classes::Game::UI::get_Menu();
        if(open || (menu && menu->fields.m_isPaused) || app::classes::GameController::get_InputLocked(self) ||
            app::classes::GameController::get_IsSuspended(self) || !regen_player()){
            // A paused menu can stop FixedUpdate entirely.
            recast={};
            return;
        }
        // The unlock is in the expansion file, but the wallet is in Ori's checkpoint.
        // Coalesce purchases and wait for normal gameplay in the same world.
        if(!paidShopSave.empty()){
            if(paidShopSave!=talentFile)paidShopSave.clear();
            else if(!book() && !app::classes::Grdk::Wrapper::get_InitializedOk() &&
                    app::classes::GameController::IsOriInSafeSpotForCheckpoint(self)){
                paidShopSave.clear();
                app::classes::GameController::CreateCheckpointWithSave(self);
                if(review::talentCheck && std::filesystem::exists(modloader::base_path()/"shop.flag"))
                    std::ofstream(modloader::base_path()/"shop-checkpoint.txt")<<light_balance();
            }
        }
        update_torch(self);
        if(storyTorchQueued){storyTorchQueued=false;toggle_practice_torch();}
        if(grantOnResume){grantOnResume=false;grant_practice_skills(self);}
        if(active.equipped("regen")){
            regenHeld=U::Input::GetKey(Key::H);
            bool pressed=U::Input::GetKeyDown_1(Key::H);
            if(!regen_grounded()){pressed=false;queuedCast=false;recast={};}
            if(pressed && playingRegen)recast.press(Regen::RecastInput::Keyboard,regen,regenHealDuration);
            if((queuedCast || pressed) && !playingRegen && regen.phase!=Regen::Casting){
                begin_regen(queuedCast?"On resume":"Keyboard",queuedCast);queuedCast=false;
            }
        }
    }

    void rect(float x,float y,float w,float h,Color color) {
        U::GUI::set_color(color);
        U::GUI::DrawTexture_1({x,y,w,h},reinterpret_cast<app::Texture*>(U::Texture2D::get_whiteTexture()));
    }
    void label(float x,float y,const std::string& str,Color color=white) {
        U::GUI::set_color(color);
        U::GUI::Label_1({x,y,404,26},il2cpp::string_new(str));
    }
    void sparks(float x,float y,float t,float radius,int count) {
        auto color=tone();
        for(int i=0;i<count;++i) {
            float p=std::fmod(t*(.45f+.033f*(i%9))+i*.618f,1.f);
            float a=i*2.39996f+t*.85f;
            float dx=std::sin(a)*radius*(.36f+p*.7f);
            float dy=std::cos(a)*radius*(.36f+p*.7f);
            if(active.affinity=="ember") dy-=p*radius*.7f;
            float size=1+3*(1-p);
            glow(x+dx,y+dy,size*4,size*4,color,.45f*(1-p));
            glow(x+dx,y+dy,size*1.4f,size*2.1f,color,1-p);
        }
    }
    #include "Moonwell.inl"
    void draw_difficulty_table(){
        // Read the three live objects directly. The randomizer intercepts the
        // current-mode getter and can change the shop multiplier on a read.
        auto* game=app::classes::types::GameController::get_class()->static_fields->Instance;
        if(!game || !il2cpp::unity::is_valid(game))return;
        const auto& f=game->fields;
        const auto current=int(app::classes::GameController::get_GameDifficultyMode(game));
        const app::GameController_GameModeBalanceSettings* modes[]={
            f.EasyModeBalanceSettings,f.NormalModeBalanceSettings,f.HardModeBalanceSettings};
        constexpr Color blue{.31f,.91f,1,1},faint{.58f,.78f,.89f,1},gold{1,.8f,.39f,1};
        label(525,345,"Game settings",blue);
        const char* names[]={"Ori deals","Ori takes","Boss health","Shop costs","Escape speed"};
        static bool captured=false;
        const bool report=!captured && review::skullCheck && review::playing() && modes[0] && modes[1] && modes[2];
        for(int r=0;r<5;r++)label(525,377+27*r,names[r],faint);
        for(int i=0;i<3;i++){
            float x=668+94*i;
            auto color=current==i?gold:white;
            label(x,345,genesis::difficulties[i],color);
            if(current==i)filament(x-4,370,63,gold);
            if(!modes[i]){label(x,377,"N/A",faint);continue;}
            const auto& b=modes[i]->fields;
            const float values[]={b.OriDealtDamageMultiplier,b.OriReceivedDamageMultiplier,
                b.BossesHealthMultiplier,b.ExperienceOrbCostMultiplier,b.EscapeSpeedMultiplier};
            if(report)review::note(std::format("Difficulty table {} dealt {} received {} boss {} cost {} escape {}",
                genesis::difficulties[i],values[0],values[1],values[2],values[3],values[4]));
            for(int r=0;r<5;r++)label(x,377+27*r,std::format("{:.2f}x",values[r]),color);
        }
        if(report)captured=true;
        label(525,519,worldClient?"Randomizer may override shop costs.":"Before skulls and talents.",faint);
    }
    void draw_skulls(const genesis::Skulls& mods,int cursor,bool debug){
        using S=genesis::Skulls;
        constexpr Color blue{.31f,.91f,1,1},faint{.58f,.78f,.89f,1},gold{1,.8f,.39f,1};
        for(int row=0;row<S::Count;row++){
            int i=S::order[row];
            float y=117+row*S::rowHeight;
            bool on=mods.has(S::Id(i)),focus=cursor==i;
            if(focus)selection(65,y,395,S::rowHeight-3);
            if(on)glow(89,y+19,27,27,gold,.75f);
            label(108,y+7,S::entries[i].name,focus?white:on?gold:faint);
            if(on && S::adjustable(i)){
                int bonus=mods.bonus(i);
                label(325,y+7,"<",bonus>S::minimum?blue:faint);
                label(361,y+7,std::format("+{}%",bonus),gold);
                label(432,y+7,">",bonus<S::maximum?blue:faint);
            }else label(373,y+7,on?"On":"Off",on?gold:faint);
        }
        const auto& item=S::entries[cursor];
        label(525,120,item.name,gold);
        label(830,120,std::format("{} active",mods.count()),blue);
        filament(518,148,390,blue);
        if(S::adjustable(cursor) && mods.has(S::Id(cursor))){
            auto target=cursor==S::Titan || cursor==S::Wrath?"Regular enemies":"Bosses and reinforcements";
            label(525,160,std::format("{}    +{}% {}",target,mods.bonus(cursor),
                  cursor==S::Titan || cursor==S::Colossus?"health":"damage"),white);
        }
        else label(525,160,item.rule,white);
        label(525,187,item.detail,faint);
        label(525,218,"Skull effects",blue);label(731,218,"Health",blue);label(832,218,"Damage",blue);
        for(int boss=0;boss<2;++boss){
            float y=244+boss*24.f;
            label(525,y,boss?"Bosses and reinforcements":"Regular enemies",faint);
            label(731,y,std::format("{:.2f}x",mods.health(1,boss)),gold);
            label(832,y,std::format("{:.2f}x",mods.incoming(true,boss)),gold);
        }
        label(525,298,std::format("Ori's hits    {:.2f}x",mods.outgoing(false)),blue);
        if(mods.has(S::Resistance))label(697,298,std::format("Repeated element    {:.3f}x",mods.outgoing(true)),faint);
        if(debug){
            draw_difficulty_table();
            label(525,588,feedback.empty()?"Changes save to this world only.":feedback,gold);
        }else{
            label(525,413,"Only the debugger can change skulls",faint);
            label(525,443,"after you start this world.",faint);
        }
        filament(65,561,900,blue);
        label(65,583,"Up / Down    Choose     A / Enter / Click    Toggle",blue);
        label(65,614,"B / Esc    Return",blue);
        if(S::adjustable(cursor) && mods.has(S::Id(cursor)))
            label(525,614,"Hold left / right or scroll     +10% to +400%",blue);
    }
    #include "CampaignView.inl"
    constexpr Color cyan{.31f,.91f,1,1},dim{.58f,.78f,.89f,1};
    void variant_details(int index,const genesis::Variant& item,float x,float y){
        const auto w=Weapon(index);
        const bool linger=lingering(w);
        std::string first=item.detail,second;
        if(w==Weapon::Shield){
            second=item.element==Affinity::Storm?"Gain 0.08 per action or 0.2 per hit.":
                item.element==Affinity::Radiant?"Release to activate for up to 6s.":
                item.element==Affinity::Frost?"Crystals appear when the barrier ends.":
                item.element==Affinity::Umbral || item.element==Affinity::Ember?"On break or expiry. Range 4 m for 4s.":
                "Costs 1 energy. Lasts up to 6s.";
        }else switch(item.element){
            case Affinity::Ember:
                first=w==Weapon::Sentry?"Hit the same foe twice within 2s for Frenzy.":
                    w==Weapon::Spike || w==Weapon::Hammer?"Apply Frenzy to enemies near the impact.":
                    w==Weapon::Arc?"The first enemy hit by each arrow gains Frenzy.":"Apply Frenzy on hit.";
                second=std::format("Foes deal and take 25% more damage for {}s.",linger?5:4);
                break;
            case Affinity::Umbral:
                first="Apply Veil on hit.";
                second=std::format("Foes deal and take 25% less damage for {}s.",linger?5:4);
                break;
            case Affinity::Radiant:
                first=std::format("Seal for {}. Early hits restart the timer.",linger?"2.65s":"3s");
                second="Break with hammer for 2.5x + burst, others 4x.";
                break;
            case Affinity::Frost:{
                auto crystal=genesis::Field::make(w,item.element,0,0,0,1,0,linger);
                first=w==Weapon::Hammer?"Slower wind-up. Slams plant a crystal.":
                    w==Weapon::Sentry?"Sentry hits plant a crystal every 1.35s.":"Impacts plant an ice crystal.";
                second=std::format("Bursts after {}s and slows foes for {}s.",crystal.delay,crystal.chillDuration());
                break;
            }
            case Affinity::Storm:
                if(w==Weapon::Edge || w==Weapon::Star || w==Weapon::Arc || w==Weapon::Burst || w==Weapon::Blaze){
                    first=std::format("-5% base damage. Hit again within {} to keep Tempo.",linger?"1.6s":"1.2s");
                    second="Each stack adds 7.5% weapon damage, up to 30%.";
                }else if(w==Weapon::Sentry)second="Storm Tempo decays 55% slower while firing.";
                else if(w==Weapon::Hammer)second="At 3 Tempo, slams add a shockwave.";
                else if(w==Weapon::Spike)second="Each spear hit adds 2/3 Tempo, up to 4.";
                break;
            case Affinity::Wind:
                first="Miss to send a gust at a nearby visible foe.";
                second=std::format("Gust range {:.1f} m. {}",23*genesis::Field::make(w,item.element,0,0,0,1,0,linger).delay,
                    w==Weapon::Sentry?(linger?"Sentry range +35%.":"Sentry range +20%."):"Direct hits produce no gust.");
                break;
            default:break;
        }
        label(x,y,first,dim);
        if(!second.empty())label(x,y+28,second,cyan);
    }
    void draw_combat_glow(float height){
        auto* ui=app::classes::types::UI::get_class()->static_fields->SeinUI;
        auto* sys=app::classes::types::UI_Cameras::get_class()->static_fields->System;
        auto valid=[](auto* p){return p && il2cpp::unity::is_valid(p);};
        if(!valid(ui) || !valid(ui->fields.AbilityBindingUI) || !U::GameObject::get_activeInHierarchy(ui->fields.AbilityBindingUI)
            || !valid(sys) || !valid(sys->fields.GUICamera))return;
        auto* camera=sys->fields.GUICamera->fields.Camera;
        if(!valid(camera))return;
        const float size=.13f*height;
        for(auto* anchor:{ui->fields.BindButtonXAnchor,ui->fields.BindButtonYAnchor,ui->fields.BindButtonBAnchor}){
            if(!valid(anchor))continue;
            auto p=U::Camera::WorldToScreenPoint_2(camera,U::Transform::get_position(anchor));
            glow(p.x,height-p.y,size,size,{1,.025f,.015f,1},.3f*std::min(1.f,combat.remaining*3));
        }
    }

#ifdef GENESIS_GLADES_TRIAL
    #include "GladesView.inl"
#endif
    #include "Seeker.inl"
    #include "PracticeView.inl"
}

void genesis_title_entered(){
#ifdef GENESIS_GLADES_TRIAL
    end_trial();
#endif
    trainingEnemy.dismiss();
    worldSlot=-1;highlightedSlot=-1;
    recoveryRewards=shieldRewards=torchRewards=extendedRewards=legacyRewards=fangReward=burstRewards=false;
    setWorldRules(true);
}

void draw_genesis(bool title) {
    if(!enabled) return;
    if(title && inWorld){
#ifdef GENESIS_GLADES_TRIAL
        end_trial();
#endif
        combat={};
        skullEncounter={};stunLimit.starts.clear();
        healthTraces.clear();
        // Debugger overrides belong to this visit. A respawn in the same
        // world keeps the selected affinity via reset_regen_player().
        reset_regen_player();
        regen.kind=Regen{}.kind;
        lastStrike={};lastContact.fill(-100);
        ironDeath=ironReturn=false;explosions.clear();
        lastElement.clear();
        lastCast=noCast;
        storyTorchQueued=queuedCast=grantOnResume=false;
    }
    inWorld = !title;
    // These overlays use fixed rectangles, so Unity layout and input passes
    // need no draw calls. Preserve text input for seeds and template names.
    if(auto* ev=U::Event::get_current()){
        const auto eventType=U::Event::get_type(ev);
        if(eventType!=app::EventType__Enum::Repaint){
            if(eventType==app::EventType__Enum::KeyDown && title && campaignOpen &&
               campaign.skullCursor<0 && !switchPrompt && seedEditor.open){
                const auto ch=U::Event::get_character(ev);
                if(ch>=32 && ch<127)seedEditor.type(char(ch));
            }
            return;
        }
    }
    refresh_icons(title);
    if(title) review::title();
    auto old=U::GUI::get_color();
    const float width=static_cast<float>(U::Screen::get_width());
    const float height=static_cast<float>(U::Screen::get_height());
    soft=glow_texture();
    if(!title){draw_custom_binding(width,height,Wheel::torch,forge.torchButton);draw_custom_binding(width,height,Wheel::shield,forge.shieldButton);if(review::wheelTesting && review::running && (holding_story_torch() || review::permanentCheck))label(width*.32f,height*.12f,(review::originalCheck || review::permanentCheck)?review::baselineCaption:"ORIGINAL TORCH",white);}else{permanentStick=nullptr;practiceStick=nullptr;torchBurns.clear();}
    if(!title && talents.enabled && talents.selected[7])draw_seeker(width,height);
    if(!title && !book() && talents.combatLock && combat.locked())draw_combat_glow(height);
    if(title && campaignOpen)draw_campaign(width,height);
    if(title && !campaignOpen && review::requested)label(width*.04f,height*.09f,"GENESIS TEST COPY   /   Launch.cmd for normal play",white);
    if(title && !campaignOpen && worldDetails.slot>=0 && worldOpened<0 &&
       app::classes::TitleScreenManager::get_CurrentScreen()==app::TitleScreenManager_Screen__Enum::ProfileSelected){
        const float opacity=worldDetails.opacity();
        auto* style=U::GUISkin::get_label(U::GUI::get_skin());
        int size=U::GUIStyle::get_fontSize(style);
        auto matrix=U::GUI::get_matrix(),m=matrix;
        float s=std::min(width/1030.f,height/680.f);
        float h=48+24.f*worldDetails.lines.size();
        s=std::min(s,height*.61f/h);
        m.m00=m.m11=s;m.m03=width-278*s;m.m13=std::max(height*.29f,(height-h*s)*.5f);
        U::GUI::set_matrix(m);
        auto ink=[opacity](float x,float y,const std::string& str,Color tint){
            if(opacity<=0)return;
            tint.a*=opacity;
            auto* msg=il2cpp::string_new(str);
            for(auto offset:{-1.f,1.f}){
                U::GUI::set_color({.03f,.012f,.02f,.75f*opacity});
                U::GUI::Label_1({x+offset,y+1,340,26},msg);
            }
            U::GUI::set_color(tint);
            U::GUI::Label_1({x,y,340,26},msg);
        };
        U::GUIStyle::set_fontSize(style,17);
        ink(0,0,"World Settings",white);
        glow(124,30,335,3.8f,{1,.94f,.82f,1},.86f*opacity);
        glow(124,30,193,15,{1,.94f,.82f,1},.16f*opacity);
        float y=35;
        for(const auto& [key,value]:worldDetails.lines){
            U::GUIStyle::set_fontSize(style,14);
            if(!key.empty())ink(0,y,key+":",white);
            U::GUIStyle::set_fontSize(style,value.size()>16?12:14);
            ink(92,y,value.size()>22?value.substr(0,19)+"...":value,{.63f,.93f,1,1});
            y+=24;
        }
        U::GUIStyle::set_fontSize(style,size);
        U::GUI::set_matrix(matrix);
        if(review::playing()){
            static float since=U::Time::get_unscaledTime();
            static int captured=-1;
            if(captured!=worldDetails.slot && U::Time::get_unscaledTime()-(review::profiles?review::profileSince:since)>1.65f){
                captured=worldDetails.slot;
                U::ScreenCapture::CaptureScreenshot_1(il2cpp::string_new((modloader::base_path()/std::format("Continue{}.png",captured)).wstring()));
            }
        }
    }
    if(title && !campaignOpen && highlightedSlot>=0 && worldOpened<0 &&
       (highlightedMode==genesis::WorldKind::Invalid || highlightedMode==genesis::WorldKind::Conflict) &&
       app::classes::TitleScreenManager::get_CurrentScreen()==app::TitleScreenManager_Screen__Enum::SaveSlots){
        auto* style=U::GUISkin::get_label(U::GUI::get_skin());
        int size=U::GUIStyle::get_fontSize(style);
        float scale=std::min(width/1030.f,height/680.f);
        U::GUIStyle::set_fontSize(style,std::max(14,int(17*scale)));
        float x=width*.5f-157*scale,y=height*.09f;
        rect(x,y,314*scale,36*scale,{.008f,.035f,.067f,.91f});
        rect(x,y+35*scale,314*scale,scale,{.25f,.76f,.9f,.8f});
        label(x+16*scale,y+6*scale,std::format("SAVE  {:02}     /     {}",highlightedSlot+1,genesis::worldLabel(highlightedMode)),{.78f,.95f,1,1});
        U::GUIStyle::set_fontSize(style,size);
    }
    if(title && (worldOpened>=0 || transitionEnd>U::Time::get_unscaledTime())){
        rect(0,0,width,height,{.007f,.019f,.05f,1});
        glow(width*.5f,height*.5f,width*.7f,height*.6f,{.025f,.24f,.32f,1},.6f);
        label(width*.5f-62,height*.5f-13,"Starting your journey...");
    }
    if(!title && foundUntil>U::Time::get_unscaledTime()){
        auto matrix=U::GUI::get_matrix();
        float scale=std::min(width/1030.f,height/680.f);
        auto m=matrix;m.m00=m.m11=scale;m.m03=width*.5f;m.m13=height*.065f;
        U::GUI::set_matrix(m);
        float left=foundUntil-U::Time::get_unscaledTime();
        float alpha=std::clamp(std::min(left*2,(4-left)*6),0.f,1.f);
        auto* style=U::GUISkin::get_label(U::GUI::get_skin());
        int size=U::GUIStyle::get_fontSize(style);
        U::GUIStyle::set_fontSize(style,17);
        rect(-189,0,378,46,{.008f,.047f,.084f,.89f*alpha});
        Color jade{.37f,1,.84f,1};
        glow(-158,23,48,48,jade,.44f*alpha);
        glow(-158,23,8,19,jade,alpha);
        glow(-158,23,18,6,white,alpha);
        label(-134,9,foundVariant,{.78f,1,.96f,alpha});
        if(foundVariant.starts_with("Talent point found")){
            for(int i=0;i<genesis::combatPointCount;i++)rect(-134+i*10,39,8,2,{.37f,1,.84f,(i<talents.budget()?1.f:.18f)*alpha});
        }
        U::GUIStyle::set_fontSize(style,size);
        U::GUI::set_matrix(matrix);
    }
    if(title){effects.clear();seals.clear();clear_fields();placed=false;}
    if(tints.empty()) touched=false;
    if(!title && (
#ifdef GENESIS_GLADES_TRIAL
        frostTrial.active() ||
#endif
        barrier.visible() || !explosions.empty() || !fields.empty() || regen.phase!=Regen::Idle || !effects.empty() || !tints.empty() || placed || (nextBurst && U::Time::get_unscaledTime()-bursts[(nextBurst-1)%6].start<.54f))) {
        auto* current=app::classes::types::UI_Cameras::get_class()->static_fields->Current;
        auto* camera=current && il2cpp::unity::is_valid(current) ? app::classes::GameplayCamera::get_Camera(current) : U::Camera::get_main();
        if(review::running && regen.phase!=Regen::Idle) capture_regen();
#ifdef GENESIS_GLADES_TRIAL
        if(camera && frostTrial.active())draw_keeper(camera,width,height);
#endif
        if(camera && barrier.visible())draw_barrier(camera,height);
        if(camera && !fields.empty())draw_fields(camera,height);
        if(camera)for(const auto& blast:explosions){
            auto edge=blast.at;edge.x+=3.f;
            const auto center=U::Camera::WorldToScreenPoint_2(camera,blast.at);
            if(center.z<=0)continue;
            const float radius=std::abs(U::Camera::WorldToScreenPoint_2(camera,edge).x-center.x);
            const float pulse=std::min(blast.age,1.f);
            const float fade=std::clamp((1.25f-blast.age)*4.f,0.f,1.f);
            const Color ember{1,.32f,.11f,1};
            glow(center.x,height-center.y,radius*2,radius*2,ember,fade*(blast.age>=1?.9f:.15f));
            for(int j=0;j<36;++j){
                float angle=j*.174533f+blast.age;
                float size=radius*(.07f+pulse*.11f);
                glow(center.x+radius*std::cos(angle),height-center.y+radius*std::sin(angle),size,size,ember,fade);
            }
        }
        if(camera && !effects.empty()) draw_marks(camera,width,height);
        if(camera && placed) {
            auto p=U::Camera::WorldToScreenPoint_2(camera,orb);
            if(p.z>0) {
                float y=height-p.y;
                float r=height*.022f;
                glow(p.x,y,r*3.6f,r*3.6f,tone(),.52f);
                glow(p.x,y,r*1.6f,r*1.6f,tone(),.96f);
                glow(p.x,y,r*.58f,r*.58f,white,1);
                for(int j=0;j<20;++j) {
                    float a=elapsed+j*.314159f;
                    glow(p.x+r*std::cos(a),y+r*std::sin(a),5,5,tone(),.95f);
                }
            }
        }
        for(auto& [weapon, tint]:tints) {
            if(!camera || !il2cpp::unity::is_valid(weapon)) continue;
            auto* renderer=weapon->fields.SwordRenderer;
            if(!renderer || !il2cpp::unity::is_valid(renderer)) continue;
            auto pos=U::Camera::WorldToScreenPoint_2(camera,U::Renderer::get_bounds(renderer).m_Center);
            if(pos.z>0 && pos.x>0 && pos.y>0 && pos.x<width && pos.y<height) {
                blade(camera,weapon,height);
                static int firstFrame = -1;
                if(captureSwing) {
                    int frame = U::Time::get_frameCount();
                    if(firstFrame<0) firstFrame=frame;
                    if(frame-firstFrame>=(placed?12:6)) {
                        auto path=modloader::base_path() / std::format("Swing-{}-{}.png",stock?"stock":active.affinity,frame);
                        U::ScreenCapture::CaptureScreenshot_1(il2cpp::string_new(path.wstring()));
                        feedback="Swing captured.";
                        if(captureAt<0) captureStarted=U::Time::get_unscaledTime();
                        captureSwing=false;
                        firstFrame=-1;
                        modloader::info("Genesis", std::format("Swing at {:.0f}, {:.0f}",pos.x,pos.y));
                    }
                }
            }
        }
        if(camera) for(auto& hit:bursts) {
            float age=U::Time::get_unscaledTime()-hit.start;
            if(age<0 || age>.54f) continue;
            auto p=U::Camera::WorldToScreenPoint_2(camera,hit.point);
            // Keep the native impact timing and shape. A low-intensity wash
            // offsets the cool bloom in the original shader without a second burst.
            if(p.z>0){
                float scale=height/1080.f;
                float fade=std::max(0.f,1.f-age/.29f);
                glow(p.x,height-p.y,186*scale,146*scale,hit.color,.44f*fade*fade);
            }
        }
    }
    if(captureAt>=0 && U::Time::get_unscaledTime()>=captureAt) {
        auto path=modloader::base_path() / std::format("Impact-{}-{}.png",active.affinity,U::Time::get_frameCount());
        U::ScreenCapture::CaptureScreenshot_1(il2cpp::string_new(path.wstring()));
        captureAt=-1;
    }
    if(!title && (!review::playing() || ((review::skullCheck || review::wheelCheck || review::shieldCheck) && open))) draw_debug(width,height);
    if(review::running && review::regenCheck){
        rect(16,16,430,36,{.01f,.03f,.06f,.82f});
        label(27,22,std::format("{:02} / 12    Regenerate    {}    {}",review::index+1,
            review::issued?regen.name():"Preparing",review::index<Regen::Count?"Low HP":"Full HP"));
    }else if(review::running && review::encounterCheck){
        label(27,22,combat.locked()?"Encounter check     /     In combat":"Encounter check     /     Clear");
    }else if(review::running && (review::originalCheck || review::permanentCheck)){
        if(holding_story_torch() || review::permanentCheck){
            rect(16,16,430,36,{.01f,.03f,.06f,.82f});
            label(27,22,std::format("{:02} / 07    {} Torch    {} swings    {} effects",
                review::index+1,review::permanentCheck?"Permanent":"Original",review::baselineMoves,review::baselineVfx));
        }
    }else if(review::running && review::shieldCheck && review::index<7){
        rect(16,16,430,36,{.01f,.03f,.06f,.82f});
        label(27,22,std::format("{} / 7    {}    {}    {:.1f}",review::index+1,genesis::weapons[int(Weapon::Shield)][review::index].name,
            barrier.charging?"Charging":barrier.active()?"Protection":"Released",barrier.left));
    }else if(review::running && review::arsenalCheck && !review::iconCheck && !review::shieldCheck && review::index<30){
        rect(16,16,430,36,{.01f,.03f,.06f,.82f});
        label(27,22,std::format("{:02} / {}    {}    {}    {:.2f}s",review::index+1-(review::sentryCheck?25:0),review::windCheck?20:review::debugVariantsCheck?15:review::sentryCheck?5:review::meleeTalents?23:26,
            genesis::weapons[int(review::testWeapon)][0].name,(review::windCheck || review::debugVariantsCheck || review::meleeTalents || review::index%5 || (!review::sentryCheck && review::index==25))?arsenal.get(review::testWeapon).name:"Original",
            U::Time::get_unscaledTime()-review::origin));
    }else if(review::running && !review::iconCheck && !review::shieldCheck && review::index<int(review::takes.size())){
        auto take=review::takes[review::index];
        rect(16,16,430,36,{.01f,.03f,.06f,.82f});
        label(27,22,std::format("{:02} / 35    {}    {}    {}    {:.2f}s",review::index+1,
            take.recovery==-1?"Original":take.recovery>=0?regen.name():stock?"Original":active.affinity,
            take.enemy?"Enemy":take.recovery!=-2?"Regenerate":take.air?"Air":"Ground",
            take.strikes?std::to_string(take.strikes)+" hits":"",U::Time::get_unscaledTime()-review::origin));
    }
    U::GUI::set_color(old);
}

    genesis::Talents talents;
    using Forge=genesis::Forge;
    Forge forge;
    std::string foundVariant;
    float foundUntil=0;
    genesis::CombatLock combat;
    constexpr auto combatMessage="In combat   /   Loadout changes locked";
    void announce(const std::string& message){
        foundVariant=message;foundUntil=U::Time::get_unscaledTime()+4;
        modloader::info("Genesis",message);
    }
    bool restoreGear=false;
    void change(int index);
    genesis::TreeSelector treeSelector;
    int talentTree=12,talentNode=0;
    bool talentPage=false,branchFocus=false;
    bool oreBaseline=false;
    genesis::ProgressWriter progressWriter;
    float lastLaunch=-100,lastOre=-100;
    float verticalLaunch=0;
    bool followUp=false;
    struct MovementWindow {int tree=-1;float start=0;bool pending=false;} movement;
    void start_motion(int tree){
        if(talents.enabled && talents.selected[tree])
            movement={tree,U::Time::get_time(),true};
    }
    IL2CPP_INTERCEPT(void, SeinDoubleJump, PerformDoubleJump,app::SeinDoubleJump* self){
        auto base=self->fields.JumpStrength;
        const auto scale=talents.motionScale(8);
        if(scale!=1)self->fields.JumpStrength*=scale;
        next::SeinDoubleJump::PerformDoubleJump(self);
        if(scale!=1)self->fields.JumpStrength=base;
        start_motion(8);
    }
    IL2CPP_INTERCEPT(void, SeinBashAttack, JumpOffTarget,app::SeinBashAttack* self,float angle){
        auto base=self->fields.BashVelocity;
        const auto scale=talents.motionScale(9);
        if(scale!=1)self->fields.BashVelocity*=scale;
        next::SeinBashAttack::JumpOffTarget(self,angle);
        if(scale!=1)self->fields.BashVelocity=base;
        start_motion(9);
    }
    IL2CPP_INTERCEPT(void, SeinDashNew, EnterMove,app::SeinDashNew* self){
        next::SeinDashNew::EnterMove(self);
        start_motion(10);
    }
    IL2CPP_INTERCEPT(void, SeinDashNew, OnProcessRootMotion,app::SeinDashNew* self,app::Vector3 v){
        const auto scale=talents.motionScale(10);
        v.x*=scale;v.y*=scale;v.z*=scale;
        next::SeinDashNew::OnProcessRootMotion(self,v);
    }
    IL2CPP_INTERCEPT(void, SeinSpiritLeashAbility, EnterFling,app::SeinSpiritLeashAbility* self){
        auto base=self->fields.HookFlingSpeedMaximum;
        const auto scale=talents.motionScale(11);
        if(scale!=1)self->fields.HookFlingSpeedMaximum*=scale;
        next::SeinSpiritLeashAbility::EnterFling(self);
        if(scale!=1)self->fields.HookFlingSpeedMaximum=base;
        start_motion(11);
    }
    std::filesystem::path talentFile;
    bool talent_bound(int tree){
        if(!talents.enabled) return false;
        if(tree<0)return false;
        if(tree>=7 && tree<15)return true;
        auto* p=regen_player();
        using E=app::EquipmentType__Enum;
        constexpr E items[]={E::Weapon_Sword,E::Spell_Spear,E::Spell_Turret,E::Weapon_Hammer,E::Weapon_Bow,E::Spell_Meditate,E::Spell_ChargeJump,E::Spell_Chakram,E::Spell_Blaze};
        return p && p->fields.PlayerSpells && app::classes::SpellInventory::IsItemBound(p->fields.PlayerSpells,items[tree>=15?tree-8:tree]);
    }
    void sync_overflow(){
#ifdef GENESIS_WORLD_CLIENT
        using Source=genesis::OverflowSource;
        genesis::setOverflowSource(!worldClient || !talents.enabled || talentFile.empty()?Source::Shard:
            talents.has(13,4)?Source::Learned:Source::Unspent);
#endif
    }
    bool save_talents(){
        if(!progressWriter.save(talentFile,talents,forge,savedCampaign))return false;
        sync_overflow();
        return true;
    }
    bool save_collected(){
        const bool retry=progressWriter.pending;
        if(progressWriter.save(talentFile,talents,forge,savedCampaign,true)){
            if(retry)announce("World rewards saved.");
            return true;
        }
        if(!retry)announce("Unable to save world rewards. Retrying.");
        return false;
    }
    void load_talents(bool inGame){
        if(!inGame){
            if(progressWriter.pending && !save_talents())
                modloader::info("Genesis","Unsaved rewards on world exit "+talentFile.string());
            progressWriter={};oreBaseline=false;movement={};savedCampaign.seed=0;savedCampaign.textSeed.clear();
            foundUntil=0;combat={};forge={};restoreGear=false;talentFile.clear();talents={};
            sync_overflow();
            talentPage=false;lastLaunch=lastOre=-100;followUp=false;return;
        }
        if(!talentFile.empty() || (review::requested && !review::wheelCheck && !review::talentCheck && !review::switchCheck && !worldCheck && !pickupCheck && !standardCheck) || app::classes::Grdk::Wrapper::get_InitializedOk() || !regen_player())return;
        auto* slot=app::classes::SaveSlotsManager::get_CurrentSaveSlot();
        if(!slot || !slot->fields.Identifier)return;
        auto id=slot->fields.Identifier->fields;
        if(!(id.A||id.B||id.C||id.D))return;
        if(standardCheck)modloader::info("Genesis",std::format("Standard selected {} expected {} confirmed {}",app::classes::SaveSlotsManager::get_CurrentSlotIndex(),campaignSlot,confirmed));
        int selectedSlot=app::classes::SaveSlotsManager::get_CurrentSlotIndex();
        // Continue and backup loads can bypass the save-list callbacks entirely.
        if(sharedWorld() && selectedSlot!=worldSlot){
            static float retryAt=0;
            auto now=U::Time::get_unscaledTime();
            if(now<retryAt)return;
            if(!selectSavedWorld(selectedSlot)){retryAt=now+2;return;}
            retryAt=0;
        }
        auto folder=sharedWorld()?(worldClient?worldFolder(selectedSlot):campaignRoot()):modloader::base_path();
        auto path=folder/"SandboxSaves"/std::format("talents-{}-{}-{}-{}-{}.json",
            app::classes::SaveSlotsManager::get_CurrentSlotIndex(),id.A,id.B,id.C,id.D);
        try{
            if(worldClient && std::filesystem::exists(folder/"campaign.json")){
                const auto meta=genesis::Json::parse(std::ifstream(folder/"campaign.json"));
                const bool existing=std::filesystem::exists(path);
                genesis::Json data;
                if(existing){
                    data=genesis::Json::parse(std::ifstream(path));
                    if(!data.is_object())return;
                }
                if(!genesis::restoreRandomizedProgress(meta,selectedSlot,data,talents,forge,savedCampaign)){
                    static std::filesystem::path warned;
                    if(warned!=path){
                        warned=path;
                        announce("World progress mismatch. Saving mod rewards disabled.");
                    }
                    return;
                }
                // Native flags recover already collected rewards on the next sync.
                if(!existing){
                    talentFile=path;
                    save_collected();
                }
            }else if(std::filesystem::exists(path)){
                auto data=genesis::Json::parse(std::ifstream(path));
                if(!genesis::decodeProgress(data,talents,forge,savedCampaign))return;
            }
            else if(confirmed && campaignSlot==app::classes::SaveSlotsManager::get_CurrentSlotIndex()){
                talents.enabled=campaign.talents;
                talents.skulls=campaign.skulls;
                talents.combatLock=campaign.combatLock;
                forge.enabled=campaign.elements;
                forge.randomized=campaign.shuffle;
                savedCampaign.seed=campaign.seed;savedCampaign.textSeed=campaign.textSeed;
                talentFile=path;
                if(!save_talents()){talentFile.clear();return;}
                modloader::info("Genesis",std::format("Campaign saved for slot {}",campaignSlot));
            }
            confirmed=false;campaignSlot=-1;
            talentFile=path;
            sync_overflow();
            restoreGear=true;
        }catch(...){talents={};}
    }
    // Classic saves retain the original inventory and rewards.
    IL2CPP_INTERCEPT(bool, PlayerSpiritShards, IsGlobalShardEquipped_1,app::PlayerSpiritShards* self,app::SpiritShardType__Enum type){
        return !talents.enabled && next::PlayerSpiritShards::IsGlobalShardEquipped_1(self,type);
    }
    IL2CPP_INTERCEPT(bool, PlayerSpiritShards, IsGlobalShardEquipped_2,app::PlayerSpiritShards* self,app::PlayerUberStateShards_Shard* shard){
        return !talents.enabled && next::PlayerSpiritShards::IsGlobalShardEquipped_2(self,shard);
    }
    IL2CPP_INTERCEPT(void, SeinPickupProcessor, OnCollectSpiritShardPickup, app::SeinPickupProcessor* self,app::SpiritShardPickup* pickup){
        if(worldClient || !talents.enabled || !pickup || talentFile.empty())
            return next::SeinPickupProcessor::OnCollectSpiritShardPickup(self,pickup);
        // The world pickup owns collection state. Replace just the processor's reward.
        int id=int(pickup->fields.SpiritShardType);
        if(std::find(genesis::mapShards.begin(),genesis::mapShards.end(),id)==genesis::mapShards.end())
            return next::SeinPickupProcessor::OnCollectSpiritShardPickup(self,pickup);
        if(talents.pickups.contains(id) || talents.pickups.size()>=22)return;
        talents.pickups.insert(id);
        if(!save_collected())return;
        announce(std::format("Talent point found    /    {} of 22",talents.budget()));
    }
    std::string discovery_key(app::Component_1* pickup){
        auto pos=U::Transform::get_position(U::Component::get_transform(pickup));
        return std::format("{:.0f}/{:.0f}",pos.x,pos.y);
    }
    IL2CPP_INTERCEPT(void, SeinPickupProcessor, OnCollectedShardSlotUpgrade,app::SeinPickupProcessor* self,app::ShardSlotUpgradePickup* item){
        if(!worldClient && talents.enabled && item && !talentFile.empty()){
            if(talents.shrines.size()>=5)return;
            auto key=discovery_key(reinterpret_cast<app::Component_1*>(item));
            if(talents.shrines.insert(key).second){
                if(save_collected())announce(std::format("New talent build unlocked    /    {} slots",1+talents.shrines.size()));
            }
            return;
        }
        next::SeinPickupProcessor::OnCollectedShardSlotUpgrade(self,item);
    }
    void apply_ore_bonus(){
        auto* p=regen_player();
        float now=U::Time::get_time();
        const auto reward=talents.oreReward(now-lastOre);
        if(p && reward.energy>0)app::classes::SeinEnergy::Gain(p->fields.Energy,reward.energy);
        if(p && reward.life>0 && p->fields.Mortality && p->fields.Mortality->fields.Health){
            using namespace app::classes;
            auto* hp=p->fields.Mortality->fields.Health;
            auto amount=SeinHealthController::get_Amount(hp);
            if(amount>0)SeinHealthController::set_Amount(hp,std::min(amount+reward.life,SeinHealthController::get_MaxHealth(hp)));
        }
        if(p && p->fields.Level && reward.light>0)
            app::classes::SeinLevel::GainExperience(p->fields.Level,reward.light);
        lastOre=now;
    }
    IL2CPP_INTERCEPT(void, SeinPickupProcessor, OnCollectOrePickup,app::SeinPickupProcessor* self,app::OrePickup* item){
        auto key=!worldClient && (talents.enabled || forge.enabled) && !talentFile.empty() && item?discovery_key(reinterpret_cast<app::Component_1*>(item)):std::string{};
        next::SeinPickupProcessor::OnCollectOrePickup(self,item);
        if(key.empty() || !talents.discoveries.insert(key).second)return;
        save_collected();
        apply_ore_bonus();
    }
    app::SerializedIntUberState* randomized_stat(int index){
        using namespace app::classes;
        app::UberID group{},id{};
        group.klass=id.klass=types::UberID::get_class();
        group.fields.m_id=14;id.fields.m_id=index;
        auto* raw=Moon::UberStateCollection::GetState(&group,&id);
        if(!raw || reinterpret_cast<void*>(raw->klass)!=reinterpret_cast<void*>(types::SerializedIntUberState::get_class()))return nullptr;
        return reinterpret_cast<app::SerializedIntUberState*>(raw);
    }
    int randomized_ore_count(){
        auto* ore=randomized_stat(5); // RandoStats.oreCollected, unaffected by spending.
        return ore?app::classes::Moon::SerializedIntUberState::get_Value(ore):-1;
    }
    IL2CPP_INTERCEPT(void, GameWorld, VisitMapAreasAtPosition,app::GameWorld* self,app::Vector3 where){
        next::GameWorld::VisitMapAreasAtPosition(self,where);
        const auto range=talents.revealRange();
        if(range<=0)return;
        for(float d:{-range,range}){
            next::GameWorld::VisitMapAreasAtPosition(self,{where.x+d,where.y,where.z});
            next::GameWorld::VisitMapAreasAtPosition(self,{where.x,where.y+d,where.z});
        }
    }
    IL2CPP_INTERCEPT(float, SeinSpiritMagnet, get_AttractionDistance,app::SeinSpiritMagnet* self){
        return talents.pickupRange(next::SeinSpiritMagnet::get_AttractionDistance(self));
    }
    IL2CPP_INTERCEPT(float, SeinChargeJump, get_MoveCooldown,app::SeinChargeJump* self){
        auto base=next::SeinChargeJump::get_MoveCooldown(self);
        return talent_bound(6)?talents.launchCooldown(base):base;
    }
    IL2CPP_INTERCEPT(void, SeinChargeJump, Jump,app::SeinChargeJump* self,app::Vector2 direction){
        next::SeinChargeJump::Jump(self,direction);
        if(!talent_bound(6))return;
        lastLaunch=U::Time::get_time();verticalLaunch=direction.y;followUp=true;
        auto* p=regen_player();
        if(!p)return;
        using namespace app::classes;
        const auto reward=talents.launchReward(direction.y,arsenal.tempo!=0,!forge.enabled);
        if(reward.energy>0)SeinEnergy::Gain(p->fields.Energy,reward.energy);
        if(reward.life>0){
            auto* hp=p->fields.Mortality->fields.Health;
            SeinHealthController::set_Amount(hp,std::min(SeinHealthController::get_Amount(hp)+reward.life,SeinHealthController::get_MaxHealth(hp)));
        }
        arsenal.remaining+=reward.tempo;
    }
    bool world_flag(int index){
        using namespace app::classes;
        app::UberID group{},id{};
        group.klass=id.klass=types::UberID::get_class();
        group.fields.m_id=9;id.fields.m_id=legacyRewards?100+index:genesis::rewardState(index);
        auto* raw=Moon::UberStateCollection::GetState(&group,&id);
        if(!raw)return false;
        if(!legacyRewards){
            if(reinterpret_cast<void*>(raw->klass)!=reinterpret_cast<void*>(types::SerializedIntUberState::get_class()))return false;
            return Moon::SerializedIntUberState::get_Value(reinterpret_cast<app::SerializedIntUberState*>(raw))==1;
        }
        if(reinterpret_cast<void*>(raw->klass)!=reinterpret_cast<void*>(types::SerializedBooleanUberState::get_class()))return false;
        return Moon::SerializedBooleanUberState::get_Value(reinterpret_cast<app::SerializedBooleanUberState*>(raw));
    }
    bool fragment_overflow_enabled(){
#ifdef GENESIS_WORLD_CLIENT
        using namespace app::classes;
        if(!worldClient || !talents.enabled || talentFile.empty())return false;
        app::UberID group{},id{};
        group.klass=id.klass=types::UberID::get_class();
        group.fields.m_id=4;id.fields.m_id=150;
        auto* raw=Moon::UberStateCollection::GetState(&group,&id);
        return raw && reinterpret_cast<void*>(raw->klass)==reinterpret_cast<void*>(types::SerializedBooleanUberState::get_class()) &&
            Moon::SerializedBooleanUberState::get_Value(reinterpret_cast<app::SerializedBooleanUberState*>(raw));
#else
        return false;
#endif
    }
    void sync_world(){
        if(talentFile.empty() || (!worldClient && !progressWriter.pending))return;
        static float due=-1;
        float now=U::Time::get_unscaledTime();
        if(now<due)return;
        due=now+.25f;
        if(!worldClient || !app::classes::Moon::UberStateCollection::get_Instance()){
            if(progressWriter.pending)save_collected();
            return;
        }
        bool dirty=progressWriter.pending;
        if(talents.enabled || forge.enabled){
            const int count=randomized_ore_count();
            if(count>=0){
                int gained=talents.syncOre(count);
                dirty|=gained>0;
                // Restore missed discoveries on load without healing or paying out a chain.
                if(oreBaseline)for(int i=0;i<gained;i++)apply_ore_bonus();
                oreBaseline=true;
            }
        }
        dirty|=genesis::collectWorldRewards(talents,forge,fangReward,burstRewards,world_flag,extendedRewards,torchRewards,shieldRewards);
        if(dirty)save_collected();
    }

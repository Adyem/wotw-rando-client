    genesis::Talents talents;
    using Forge=genesis::Forge;
    Forge forge;
    std::string foundVariant;
    float foundUntil=0,combatUntil=0;
    void announce(const std::string& message){
        foundVariant=message;foundUntil=U::Time::get_unscaledTime()+4;
        modloader::info("Genesis",message);
    }
    bool restoreGear=false;
    void change(int index);
    genesis::TreeSelector treeSelector;
    int talentTree=12,talentNode=0;
    bool talentPage=false,branchFocus=false;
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
        if(talents.has(8,4))self->fields.JumpStrength*=1.1f;
        next::SeinDoubleJump::PerformDoubleJump(self);
        if(talents.has(8,4))self->fields.JumpStrength=base;
        start_motion(8);
    }
    IL2CPP_INTERCEPT(void, SeinBashAttack, JumpOffTarget,app::SeinBashAttack* self,float angle){
        auto base=self->fields.BashVelocity;
        if(talents.has(9,4))self->fields.BashVelocity*=1.1f;
        next::SeinBashAttack::JumpOffTarget(self,angle);
        if(talents.has(9,4))self->fields.BashVelocity=base;
        start_motion(9);
    }
    IL2CPP_INTERCEPT(void, SeinDashNew, EnterMove,app::SeinDashNew* self){
        next::SeinDashNew::EnterMove(self);
        start_motion(10);
    }
    IL2CPP_INTERCEPT(void, SeinDashNew, OnProcessRootMotion,app::SeinDashNew* self,app::Vector3 v){
        if(talents.has(10,4)){v.x*=1.1f;v.y*=1.1f;v.z*=1.1f;}
        next::SeinDashNew::OnProcessRootMotion(self,v);
    }
    IL2CPP_INTERCEPT(void, SeinSpiritLeashAbility, EnterFling,app::SeinSpiritLeashAbility* self){
        auto base=self->fields.HookFlingSpeedMaximum;
        if(talents.has(11,4))self->fields.HookFlingSpeedMaximum*=1.1f;
        next::SeinSpiritLeashAbility::EnterFling(self);
        if(talents.has(11,4))self->fields.HookFlingSpeedMaximum=base;
        start_motion(11);
    }
    std::filesystem::path talentFile;
    bool talent_bound(int tree){
        if(!talents.enabled) return false;
        if(tree>=7)return true;
        auto* p=regen_player();
        using E=app::EquipmentType__Enum;
        constexpr E items[]={E::Weapon_Sword,E::Spell_Spear,E::Spell_Turret,E::Weapon_Hammer,E::Weapon_Bow,E::Spell_Meditate,E::Spell_ChargeJump};
        return p && p->fields.PlayerSpells && app::classes::SpellInventory::IsItemBound(p->fields.PlayerSpells,items[tree]);
    }
    bool save_talents(){
        if(talentFile.empty() || !talents.valid() || !forge.valid())return false;
        try{
            genesis::Json data={{"schema",6},{"profile",talents.profile},{"builds",talents.builds},{"seed",genesis::savedSeed(savedCampaign)},{"elements",forge.enabled},{"randomized",forge.randomized},
                {"variants",forge.owned},{"equipped",forge.equipped},{"shrines",talents.shrines},{"discoveries",talents.discoveries},{"enabled",talents.enabled},{"trees",talents.selected},
                {"pickups",talents.pickups},{"upgrades",talents.upgrades}};
            auto temp=talentFile;temp+=".tmp";
            {std::ofstream stream(temp);stream<<data.dump(2);stream.close();if(!stream)return false;}
            if(genesis::Json::parse(std::ifstream(temp))!=data)return false;
            if(std::filesystem::exists(talentFile)){
                auto backup=talentFile;backup+=".bak";
                std::filesystem::copy_file(talentFile,backup,std::filesystem::copy_options::overwrite_existing);
            }
            std::filesystem::rename(temp,talentFile);
            return true;
        }catch(...){return false;}
    }
    void load_talents(bool inGame){
        if(!inGame){movement={};savedCampaign.seed=0;savedCampaign.textSeed.clear();foundUntil=combatUntil=0;forge={};restoreGear=false;talentFile.clear();talents={};talentPage=false;lastLaunch=lastOre=-100;followUp=false;return;}
        if(!talentFile.empty() || (review::requested && !review::talentCheck && !worldCheck && !pickupCheck && !standardCheck) || app::classes::Grdk::Wrapper::get_InitializedOk() || !regen_player())return;
        auto* slot=app::classes::SaveSlotsManager::get_CurrentSaveSlot();
        if(!slot || !slot->fields.Identifier)return;
        auto id=slot->fields.Identifier->fields;
        if(!(id.A||id.B||id.C||id.D))return;
        if(standardCheck)modloader::info("Genesis",std::format("Standard selected {} expected {} confirmed {}",app::classes::SaveSlotsManager::get_CurrentSlotIndex(),campaignSlot,confirmed));
        auto folder=sharedWorld()?worldFolder(app::classes::SaveSlotsManager::get_CurrentSlotIndex()):modloader::base_path();
        auto path=folder/"SandboxSaves"/std::format("talents-{}-{}-{}-{}-{}.json",
            app::classes::SaveSlotsManager::get_CurrentSlotIndex(),id.A,id.B,id.C,id.D);
        try{
            if(std::filesystem::exists(path)){
                auto data=genesis::Json::parse(std::ifstream(path));
                int version=data.at("schema");
                if(version<1 || version>6)return;
                if(data.at("trees").size()!=(version==1?6:version<6?8:15))return;
                genesis::Talents pending;
                data.at("enabled").get_to(pending.enabled);
                for(size_t i=0;i<data.at("trees").size();i++)pending.selected[i]=data.at("trees").at(i).get<unsigned>();
                if(version>=2){
                    data.at("shrines").get_to(pending.shrines);
                    data.at("discoveries").get_to(pending.discoveries);
                }
                data.at("pickups").get_to(pending.pickups);
                if(version>=5){
                    data.at("upgrades").get_to(pending.upgrades);
                    data.at("profile").get_to(pending.profile);
                    const auto& builds=data.at("builds");
                    if(!builds.is_array() || builds.size()!=pending.builds.size())return;
                    for(size_t n=0;n<builds.size();n++){
                        const auto& row=builds.at(n);
                        if(!row.is_array() || row.size()!=(version==5?7:genesis::Talents::trees))return;
                        for(size_t i=0;i<row.size();i++)pending.builds[n][i]=row.at(i).get<unsigned>();
                    }
                }else{
                    int count=data.at("shop").get<int>();
                    if(count<0 || count>8)return;
                    pending.upgrades=(1u<<count)-1;
                    // Reallocate old builds that used retired merchant or shrine points.
                    if(pending.unspent()<0)for(int i=0;i<7;i++)pending.selected[i]=0;
                }
                if(!pending.valid())return;
                Forge stored;
                if(version>=3){
                    data.at("elements").get_to(stored.enabled);
                    data.at("randomized").get_to(stored.randomized);
                    data.at("variants").get_to(stored.owned);
                    if(data.at("equipped").size()!=5)return;
                    data.at("equipped").get_to(stored.equipped);
                    if(!stored.valid())return;
                }
                if(version>=4){
                    genesis::loadSeed(savedCampaign,data.at("seed"));
                }
                talents=pending;
                forge=stored;
            }
            else if(confirmed && campaignSlot==app::classes::SaveSlotsManager::get_CurrentSlotIndex()){
                talents.enabled=campaign.talents;
                forge.enabled=campaign.elements;
                forge.randomized=campaign.shuffle;
                savedCampaign.seed=campaign.seed;savedCampaign.textSeed=campaign.textSeed;
                talentFile=path;
                if(!save_talents()){talentFile.clear();return;}
                modloader::info("Genesis",std::format("Campaign saved for slot {}",campaignSlot));
            }
            confirmed=false;campaignSlot=-1;
            talentFile=path;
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
        if(!save_talents()){talents.pickups.erase(id);announce("Could not save talent point");return;}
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
                if(save_talents())announce(std::format("New talent build unlocked    /    {} slots",1+talents.shrines.size()));
                else{talents.shrines.erase(key);announce("Could not save shrine reward");}
            }
            return;
        }
        next::SeinPickupProcessor::OnCollectedShardSlotUpgrade(self,item);
    }
    IL2CPP_INTERCEPT(void, SeinPickupProcessor, OnCollectOrePickup,app::SeinPickupProcessor* self,app::OrePickup* item){
        auto key=(talents.enabled || forge.enabled) && !talentFile.empty() && item?discovery_key(reinterpret_cast<app::Component_1*>(item)):std::string{};
        next::SeinPickupProcessor::OnCollectOrePickup(self,item);
        if(key.empty() || !talents.discoveries.insert(key).second)return;
        if(!save_talents())modloader::info("Genesis","Failed to save discovery "+key);
        auto* p=regen_player();
        float now=U::Time::get_time();
        if(p && talents.has(7,2))app::classes::SeinEnergy::Gain(p->fields.Energy,1.f);
        if(p && talents.has(7,2) && talents.trained(7) && p->fields.Mortality && p->fields.Mortality->fields.Health){
            using namespace app::classes;
            auto* hp=p->fields.Mortality->fields.Health;
            auto amount=SeinHealthController::get_Amount(hp);
            if(amount>0)SeinHealthController::set_Amount(hp,std::min(amount+2.f,SeinHealthController::get_MaxHealth(hp)));
        }
        if(p && p->fields.Level && talents.has(7,3) && now>=lastOre && now-lastOre<=90)
            app::classes::SeinLevel::GainExperience(p->fields.Level,50);
        lastOre=now;
    }
    IL2CPP_INTERCEPT(void, GameWorld, VisitMapAreasAtPosition,app::GameWorld* self,app::Vector3 where){
        next::GameWorld::VisitMapAreasAtPosition(self,where);
        if(!talents.has(7,0))return;
        for(float d:{-3.f,3.f}){
            next::GameWorld::VisitMapAreasAtPosition(self,{where.x+d,where.y,where.z});
            next::GameWorld::VisitMapAreasAtPosition(self,{where.x,where.y+d,where.z});
        }
    }
    IL2CPP_INTERCEPT(float, SeinSpiritMagnet, get_AttractionDistance,app::SeinSpiritMagnet* self){
        return talents.pickupRange(next::SeinSpiritMagnet::get_AttractionDistance(self));
    }
    IL2CPP_INTERCEPT(float, SeinChargeJump, get_MoveCooldown,app::SeinChargeJump* self){
        auto base=next::SeinChargeJump::get_MoveCooldown(self);
        return talents.has(6,0)&&talent_bound(6)?base*.9f:base;
    }
    IL2CPP_INTERCEPT(void, SeinChargeJump, Jump,app::SeinChargeJump* self,app::Vector2 direction){
        next::SeinChargeJump::Jump(self,direction);
        if(!talent_bound(6))return;
        lastLaunch=U::Time::get_time();verticalLaunch=direction.y;followUp=true;
        auto* p=regen_player();
        if(!p)return;
        using namespace app::classes;
        if(talents.has(6,2)&&direction.y>0)SeinEnergy::Gain(p->fields.Energy,.1f);
        if(talents.has(6,3)){
            auto* hp=p->fields.Mortality->fields.Health;
            SeinHealthController::set_Amount(hp,std::min(SeinHealthController::get_Amount(hp)+.3f,SeinHealthController::get_MaxHealth(hp)));
        }
        if(talents.has(6,7)&&arsenal.tempo)arsenal.remaining+=.6;
    }
    bool world_flag(int index){
        using namespace app::classes;
        app::UberID group{},id{};
        group.klass=id.klass=types::UberID::get_class();
        group.fields.m_id=9;id.fields.m_id=(legacyRewards?100:genesis::rewardBase)+index;
        auto* raw=Moon::UberStateCollection::GetState(&group,&id);
        if(!raw)return false;
        if(!legacyRewards){
            if(reinterpret_cast<void*>(raw->klass)!=reinterpret_cast<void*>(types::SerializedIntUberState::get_class()))return false;
            return Moon::SerializedIntUberState::get_Value(reinterpret_cast<app::SerializedIntUberState*>(raw))==1;
        }
        if(reinterpret_cast<void*>(raw->klass)!=reinterpret_cast<void*>(types::SerializedBooleanUberState::get_class()))return false;
        return Moon::SerializedBooleanUberState::get_Value(reinterpret_cast<app::SerializedBooleanUberState*>(raw));
    }
    void sync_world(){
        if(!worldClient || talentFile.empty() || !app::classes::Moon::UberStateCollection::get_Instance())return;
        static float due=-1;
        float now=U::Time::get_unscaledTime();
        if(now<due)return;
        due=now+.25f;
        bool dirty=false;
        if(talents.enabled){
            for(int i=0;i<22;i++)if(!talents.pickups.contains(genesis::mapShards[i]) && world_flag(i))
                dirty|=talents.pickups.insert(genesis::mapShards[i]).second;
            for(int i=0;i<5;i++)if(world_flag(genesis::pointCount+i))dirty|=talents.shrines.insert("seed-"+std::to_string(i)).second;
        }
        if(forge.enabled)for(int i=0;i<20;i++)if(!forge.unlocked(i/4,i%4+1) && world_flag(genesis::weaponStart+i)){
            forge.grant(i/4,i%4+1);dirty=true;
        }
        if(forge.enabled && fangReward && !forge.unlocked(0,5) && world_flag(genesis::weaponStart+20)){
            forge.grant(0,5);dirty=true;
        }
        if(dirty && !save_talents())announce("Unable to save world rewards");
    }

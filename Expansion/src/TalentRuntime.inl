    genesis::Talents talents;
    using Forge=genesis::Forge;
    Forge forge;
    bool restoreGear=false;
    void change(int index);
    int talentTree=0,talentNode=0;
    bool talentPage=false,branchFocus=false;
    float lastLaunch=-100,lastOre=-100;
    float verticalLaunch=0;
    bool followUp=false;
    std::filesystem::path talentFile;
    bool talent_bound(int tree){
        if(!talents.enabled) return false;
        if(tree==7)return true;
        auto* p=regen_player();
        using E=app::EquipmentType__Enum;
        constexpr E items[]={E::Weapon_Sword,E::Spell_Spear,E::Spell_Turret,E::Weapon_Hammer,E::Weapon_Bow,E::Spell_Meditate,E::Spell_ChargeJump};
        return p && p->fields.PlayerSpells && app::classes::SpellInventory::IsItemBound(p->fields.PlayerSpells,items[tree]);
    }
    bool save_talents(){
        if(talentFile.empty() || !talents.valid() || !forge.valid())return false;
        try{
            genesis::Json data={{"schema",3},{"elements",forge.enabled},{"randomized",forge.randomized},
                {"variants",forge.owned},{"equipped",forge.equipped},{"shrines",talents.shrines},{"discoveries",talents.discoveries},{"enabled",talents.enabled},{"trees",talents.selected},
                {"pickups",talents.pickups},{"shop",talents.shop}};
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
        if(!inGame){forge={};restoreGear=false;talentFile.clear();talents={};talentPage=false;lastLaunch=lastOre=-100;followUp=false;return;}
        if(!talentFile.empty() || (review::requested && !review::talentCheck) || app::classes::Grdk::Wrapper::get_InitializedOk() || !regen_player())return;
        auto* slot=app::classes::SaveSlotsManager::get_CurrentSaveSlot();
        if(!slot || !slot->fields.Identifier)return;
        auto id=slot->fields.Identifier->fields;
        if(!(id.A||id.B||id.C||id.D))return;
        auto path=modloader::base_path()/"SandboxSaves"/std::format("talents-{}-{}-{}-{}-{}.json",
            app::classes::SaveSlotsManager::get_CurrentSlotIndex(),id.A,id.B,id.C,id.D);
        try{
            if(std::filesystem::exists(path)){
                auto data=genesis::Json::parse(std::ifstream(path));
                int version=data.at("schema");
                if(version<1 || version>3)return;
                if(data.at("trees").size()!=(version==1?6:8))return;
                genesis::Talents pending;
                data.at("enabled").get_to(pending.enabled);
                for(size_t i=0;i<data.at("trees").size();i++)pending.selected[i]=data.at("trees").at(i).get<unsigned>();
                if(version>=2){
                    data.at("shrines").get_to(pending.shrines);
                    data.at("discoveries").get_to(pending.discoveries);
                }
                data.at("pickups").get_to(pending.pickups);
                data.at("shop").get_to(pending.shop);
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
                talents=pending;
                forge=stored;
            }
            talentFile=path;
            restoreGear=true;
        }catch(...){talents={};}
    }
    // Preserve the actual pickup for a return to classic mode, but suppress its bonuses in talent mode.
    IL2CPP_INTERCEPT(bool, PlayerSpiritShards, IsGlobalShardEquipped_1,app::PlayerSpiritShards* self,app::SpiritShardType__Enum type){
        return !talents.enabled && next::PlayerSpiritShards::IsGlobalShardEquipped_1(self,type);
    }
    IL2CPP_INTERCEPT(bool, PlayerSpiritShards, IsGlobalShardEquipped_2,app::PlayerSpiritShards* self,app::PlayerUberStateShards_Shard* shard){
        return !talents.enabled && next::PlayerSpiritShards::IsGlobalShardEquipped_2(self,shard);
    }
    IL2CPP_INTERCEPT(void, SeinPickupProcessor, OnCollectSpiritShardPickup, app::SeinPickupProcessor* self,app::SpiritShardPickup* pickup){
        auto id=pickup?int(pickup->fields.SpiritShardType):-1;
        next::SeinPickupProcessor::OnCollectSpiritShardPickup(self,pickup);
        if(talents.enabled && id>=0 && talents.pickups.size()<22 && talents.pickups.insert(id).second){
            if(!save_talents())modloader::info("Genesis","Talent pickup could not be saved");
            else modloader::info("Genesis",std::format("Talent point from shard {}",id));
        }
    }
    std::string discovery_key(app::Component_1* pickup){
        auto pos=U::Transform::get_position(U::Component::get_transform(pickup));
        return std::format("{:.0f}/{:.0f}",pos.x,pos.y);
    }
    IL2CPP_INTERCEPT(void, SeinPickupProcessor, OnCollectedShardSlotUpgrade,app::SeinPickupProcessor* self,app::ShardSlotUpgradePickup* item){
        if(talents.enabled && item && talents.shrines.size()<5){
            auto key=discovery_key(reinterpret_cast<app::Component_1*>(item));
            if(talents.shrines.insert(key).second)save_talents();
        }
        next::SeinPickupProcessor::OnCollectedShardSlotUpgrade(self,item);
    }
    IL2CPP_INTERCEPT(void, SeinPickupProcessor, OnCollectOrePickup,app::SeinPickupProcessor* self,app::OrePickup* item){
        auto key=(talents.enabled || forge.enabled) && !talentFile.empty() && item?discovery_key(reinterpret_cast<app::Component_1*>(item)):std::string{};
        next::SeinPickupProcessor::OnCollectOrePickup(self,item);
        if(key.empty() || !talents.discoveries.insert(key).second)return;
        save_talents();
        auto* p=regen_player();
        float now=U::Time::get_time();
        if(p && talents.has(7,2))app::classes::SeinEnergy::Gain(p->fields.Energy,1.f);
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

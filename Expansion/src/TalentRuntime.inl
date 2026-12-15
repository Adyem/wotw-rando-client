    genesis::Talents talents;
    int talentTree=0,talentNode=0;
    bool talentPage=false;
    std::filesystem::path talentFile;
    bool talent_bound(int tree){
        if(!talents.enabled) return false;
        auto* p=regen_player();
        using E=app::EquipmentType__Enum;
        constexpr E items[]={E::Weapon_Sword,E::Spell_Spear,E::Spell_Turret,E::Weapon_Hammer,E::Weapon_Bow,E::Spell_Meditate};
        return p && p->fields.PlayerSpells && app::classes::SpellInventory::IsItemBound(p->fields.PlayerSpells,items[tree]);
    }
    bool save_talents(){
        if(talentFile.empty() || !talents.valid())return false;
        try{
            genesis::Json data={{"schema",1},{"enabled",talents.enabled},{"trees",talents.selected},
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
        if(!inGame){talentFile.clear();talents={};talentPage=false;return;}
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
                if(data.at("schema")!=1 || data.at("trees").size()!=6)return;
                genesis::Talents pending;
                data.at("enabled").get_to(pending.enabled);
                data.at("trees").get_to(pending.selected);
                data.at("pickups").get_to(pending.pickups);
                data.at("shop").get_to(pending.shop);
                if(!pending.valid())return;
                talents=pending;
            }
            talentFile=path;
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

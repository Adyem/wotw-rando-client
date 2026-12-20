    // Save cards and the Continue panel use the selected slot, never the last played campaign.
    struct WorldDetails {
        int slot=-1;
        genesis::Skulls mods;
        float opacity()const{
            using namespace app::classes;
            auto* title=types::TitleScreenManager::get_class()->static_fields->s_instance;
            auto* menu=title?title->fields.ProfileSelectedScreen:nullptr;
            if(!menu || !il2cpp::unity::is_valid(menu))return 0;
            auto* fade=menu->fields.FadeAnimator;
            auto* fader=menu->fields.Fader;
            float alpha=menu->fields.m_isVisible?1.f:0.f;
            if(fade && il2cpp::unity::is_valid(fade))alpha=LegacyTransparencyAnimator::get_FinalOpacity(fade);
            if(fader && il2cpp::unity::is_valid(fader)){
                if(MoonTimelineUiFader::get_IsFadingOut(fader) && fader->fields.FadeOutTimeline)
                    alpha=1-Moon::Timeline::MoonTimeline::get_NormalizedTime(fader->fields.FadeOutTimeline);
                else if(MoonTimelineUiFader::get_IsFadingIn(fader) && fader->fields.FadeInTimeline)
                    alpha=Moon::Timeline::MoonTimeline::get_NormalizedTime(fader->fields.FadeInTimeline);
            }
            return std::clamp(alpha,0.f,1.f);
        }
        std::vector<std::pair<std::string,std::string>> lines;
        void read(app::SaveSlotUI* card){
            using namespace app::classes;
            slot=-1;lines.clear();mods={};
            if(!card || !SaveSlotUI::get_HasSave(card))return;
            auto id=card->fields.SaveSlotIndex;
            auto* info=SaveSlotUI::get_SaveSlot(card);
            if(!info || id<0 || id>=10)return;
            slot=id;
            bool randomized=sharedWorld()?savedAt(worldFolder(id),id):worldClient;
            auto folder=randomized && sharedWorld()?worldFolder(id):campaignRoot();
            auto add=[&](std::string key,std::string value){lines.emplace_back(key,value);};
            add("World",randomized?"Randomized":"Vanilla");
            int d=int(info->fields.Difficulty);
            if(d>=0 && d<=3)add("Difficulty",d==3?"One Life":genesis::difficulties[d]);
            auto load=[](const std::filesystem::path& path){
                if(!std::filesystem::exists(path))return genesis::Json{};
                std::ifstream in(path);
                auto data=in?genesis::Json::parse(in,nullptr,false):genesis::Json{};
                // Null is reserved for absent progress. An existing unreadable
                // file must not silently revive the initial campaign choices.
                return data.is_object()?data:genesis::Json(false);
            };
            auto setting=[&](const genesis::Json& data,const char* key){
                return data.contains(key) && data[key].is_boolean()?(data[key].get<bool>()?"On":"Off"):"Unknown";
            };
            try{
                genesis::Json state;
                if(info->fields.Identifier){
                    auto guid=info->fields.Identifier->fields;
                    state=load(folder/"SandboxSaves"/std::format("talents-{}-{}-{}-{}-{}.json",id,guid.A,guid.B,guid.C,guid.D));
                }
                auto meta=randomized?load(folder/"campaign.json"):genesis::Json{};
                if(state.is_object() || meta.is_object()){
                    add("Talents",meta.contains("talents")?setting(meta,"talents"):setting(state,"enabled"));
                    add("Elements",setting(meta.contains("elements")?meta:state,"elements"));
                    add("Combat lock",(randomized?meta:state).value("combatLock",true)?"On":"Off");
                }
                // This preview can also drive Titan on the first room's spawns.
                // Use the same slot and seed validation as gameplay.
                genesis::Talents preview;
                genesis::Forge gear;
                genesis::SeedValue saved;
                const bool valid=randomized?
                    genesis::restoreRandomizedProgress(meta,id,state,preview,gear,saved):
                    state.is_null() || genesis::decodeProgress(state,preview,gear,saved);
                if(!valid)add("Progress","Invalid or mismatched");
                else{
                    mods=preview.skulls;
                    std::string names;
                    bool first=true;
                    for(int i=0;i<genesis::Skulls::Count;++i)if(mods.has(genesis::Skulls::Id(i))){
                        std::string name=genesis::Skulls::entries[i].name;
                        if(mods.adjustable(i))name+=std::format(" +{}%",mods.bonus(i));
                        if(!names.empty() && names.size()+2+name.size()>22){
                            add(first?"Skulls":"",names);first=false;names.clear();
                        }
                        if(!names.empty())names+=", ";
                        names+=name;
                    }
                    if(!names.empty())add(first?"Skulls":"",names);
                }
                if(!randomized)return;
                auto preferences=genesis::readWorldPreferences(folder,meta);
                if(*preferences.recovery())add("Options",preferences.recovery());
                if(meta.contains("seed")){
                    genesis::SeedValue seed;
                    genesis::loadSeed(seed,meta.at("seed"));
                    auto value=seed.seedValue();
                    for(char& ch:value)if(ch=='<' || ch=='>' || (unsigned char)ch<32)ch=' ';
                    for(size_t off=0;off<value.size() && off<45;off+=15)add(off?"":"Seed",value.substr(off,15));
                }
                std::ifstream input(folder/"world.wotwr");
                for(std::string line;std::getline(input,line);){
                    if(!line.starts_with("// Config: "))continue;
                    auto config=genesis::Json::parse(line.substr(11));
                    const auto& w=config.at("worldSettings").at(0);
                    add("Logic",w.value("difficulty","Unknown"));
                    auto spawn=w.value("spawn","Unknown");
                    if(spawn=="FullyRandom")spawn="Fully random";
                    add("Spawn",spawn);
                    add("Doors",setting(w,"randomizeDoors"));
                    if(w.contains("goals")){
                        const auto goals=genesis::goalLines(genesis::effectiveGoals(w));
                        for(size_t i=0;i<goals.size();++i)add(i?"":"Goals",goals[i]);
                    }
                    if(w.contains("tricks"))add("Tricks",std::to_string(w["tricks"].size()));
                    if(w.contains("headers"))add("Headers",std::to_string(w["headers"].size()+genesis::inlineUtility(w)));
                    break;
                }
            }catch(const std::exception&){modloader::info("Genesis","Some world details could not be read");}
        }
    } worldDetails;
    IL2CPP_INTERCEPT(void, SaveSlotUI, Apply, app::SaveSlotUI* self){
        next::SaveSlotUI::Apply(self);
        if(!enabled || !self || !self->fields.Difficulty || !app::classes::SaveSlotUI::get_HasSave(self))return;
        int slot=self->fields.SaveSlotIndex;
        if(slot<0 || slot>=10)return;
        auto* box=self->fields.Difficulty;
        auto descriptor=box->fields.m_currentMessage;
        if(!descriptor.Message)return;
        auto text=il2cpp::convert_csstring(descriptor.Message);
        if(text.empty())return;
        bool randomized=sharedWorld()?savedAt(worldFolder(slot),slot):worldClient;
        if(text.ends_with("\nRandomized") || text.ends_with("\nVanilla"))text.resize(text.rfind('\n'));
        descriptor.Message=il2cpp::string_new(text+(randomized?"\nRandomized":"\nVanilla"));
        app::classes::MessageBox::SetMessage(box,descriptor,nullptr,nullptr);
    }

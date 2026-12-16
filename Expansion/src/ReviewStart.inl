    // Only the isolated review launch sets this variable. No global input playback.
    namespace U=app::classes::UnityEngine;
    genesis::Campaign campaign;
    struct CampaignBrowser {
        bool browsing=false;
        int region=0,location=0;
        std::string feedback;
        std::vector<genesis::Campaign> history;
        void open(){
            browsing=true;region=location=0;
            const auto& groups=genesis::spawnRegions();
            for(int i=0;i<int(groups.size());i++){
                auto& names=groups[i].locations;
                auto it=std::find(names.begin(),names.end(),campaign.spawnName());
                if(it!=names.end()){region=i;location=int(it-names.begin());break;}
            }
        }
        void preset(){
            auto before=campaign;
            if(campaign.option==int(std::size(genesis::presets))+1){
                if(history.empty()){feedback="No preset to undo.";return;}
                auto& saved=history.back();
                campaign.logic=saved.logic;campaign.selectSpawn(saved.spawnName());
                campaign.trick=saved.trick;campaign.header=saved.header;campaign.values=saved.values;
                history.pop_back();feedback="Restored settings from before the preset.";
            }else if(campaign.applyPreset(campaign.option)){
                if(history.size()==16)history.erase(history.begin());
                history.push_back(before);
                feedback=campaign.option==int(std::size(genesis::presets))?"Enabled better starts, teleporters and refills.":"Preset applied. You can edit its settings.";
            }else feedback="Could not read the installed preset.";
        }
    } browser;
    std::string campaignHint;
    bool resumeWorld=false;
    bool pickupCheck=false,standardCheck=false;
    bool legacyRewards=false,fangReward=false;
    bool worldCheck=false,worldClient=false,worldBoot=false;
    int worldSlot=-1,returnSlot=-1;
    void setWorldRules(bool randomized){
#ifdef GENESIS_WORLD_CLIENT
        if(genesis::unified())genesis::setRandomizerRules(randomized);
#endif
        worldClient=randomized;
    }
    bool switchPrompt=false,standardStart=false;
    int highlightedSlot=-1;
    genesis::WorldKind highlightedMode=genesis::WorldKind::Empty;
    bool sharedWorld(){return std::getenv("GENESIS_SHARED_WORLD")!=nullptr;}
    auto campaignRoot(){
        auto base=std::filesystem::weakly_canonical(modloader::base_path());
        return sharedWorld()?base.parent_path():base;
    }
    auto worldFolder(int slot){return campaignRoot()/"Worlds"/std::to_string(slot);}
    bool savedAt(const std::filesystem::path& root,int slot){
        return std::filesystem::exists(root/"SandboxSaves"/std::format("saveFile{}.uberstate",slot));
    }
    int freeCampaignSlot(int current){
        return genesis::nextFreeSlot(current,[](int slot){
            return savedAt(campaignRoot(),slot) || savedAt(worldFolder(slot),slot);
        });
    }
    bool navigatingTitle(){return worldBoot || returnSlot>=0;}
    float worldOpened=-1,transitionEnd=-1;
    genesis::SeedEditor seedEditor;
    genesis::SeedValue savedCampaign;
    int campaignSlot=-1;
    bool campaignOpen=false,campaignFresh=false,confirmed=false,setupCheck=false;
    app::SaveSlotsUI* setupUI=nullptr;
    unsigned roll_seed(){
        return unsigned(std::chrono::steady_clock::now().time_since_epoch().count()%1000000000);
    }
    namespace review {
        bool armedShot=false;
        using namespace genesis::review;
        bool checkNewGame=false;
        bool talentCheck=false,arsenalCheck=false,sentryCheck=false;
        Weapon testWeapon=Weapon::Edge;
        int fieldsSeen=0;
        int layers=0,visuals=0,shots=0;
        bool requested=false,stopped=false,running=false,stockHeal=false,loaded=false;
        bool playing(){return requested && !stopped;}
        float jumpUntil=-1,attackUntil=-1,healUntil=-1;

        int index=0,issued=0,ground=0,air=0,hits=0,marks=0;
        bool cast=false,sealReady=false;
        float start=-1,origin=-1,readySince=-1;
        app::Vector3 home{};
        std::ofstream log;
        void note(const std::string& msg){
            if(!playing()) return;
            modloader::info("Genesis", "Review "+msg);
            if(log) log<<std::format("{:.3f},{},{}",U::Time::get_unscaledTime()-origin,index,msg)<<std::endl;
        }
        void finish(const char* why){
            if(!playing()) return;
            note(why); stopped=true; running=stockHeal=false;
            log.close();
            std::ofstream(modloader::base_path()/"done.txt")<<why;
        }
        void boot(){
            static bool seen=false;
            if(seen) return;
            seen=true;
            auto* flag=std::getenv("GENESIS_REVIEW");
            requested=enabled && flag && std::string(flag)=="1" && std::filesystem::exists(modloader::base_path()/"review.flag");
            arsenalCheck=requested && std::filesystem::exists(modloader::base_path()/"arsenal.flag");
            sentryCheck=arsenalCheck && std::filesystem::exists(modloader::base_path()/"sentry.flag");
            standardCheck=requested && std::filesystem::exists(modloader::base_path()/"standard.flag");
            pickupCheck=requested && std::filesystem::exists(modloader::base_path()/"pickups.flag");
            worldCheck=requested && std::filesystem::exists(modloader::base_path()/"world.flag");
            worldClient=std::getenv("GENESIS_WORLD")!=nullptr;
            if(!worldClient && !requested && std::getenv("GENESIS_HANDOFF")){
                if(auto* value=std::getenv("GENESIS_RETURN_SLOT"))returnSlot=genesis::parseReturnSlot(value);
            }
            if(worldClient && !std::getenv("GENESIS_LOBBY") && std::filesystem::exists(modloader::base_path()/"campaign.json")){
                try{
                    auto data=genesis::Json::parse(std::ifstream(modloader::base_path()/"campaign.json"));
                    fangReward=data.value("rewardVersion",1)>=3;
                    legacyRewards=data.value("rewardVersion",1)==1;
                    campaign.shuffle=true;
                    data.at("slot").get_to(worldSlot);
                    genesis::loadSeed(campaign,data.at("seed"));
                    data.at("elements").get_to(campaign.elements);
                    data.at("talents").get_to(campaign.talents);
                    data.at("difficulty").get_to(campaign.difficulty);
                    worldBoot=worldSlot>=0 && worldSlot<10 && campaign.difficulty>=0 && campaign.difficulty<3;
                }catch(...){modloader::info("Genesis","Invalid campaign metadata");}
            }
            if(requested){setupCheck=std::filesystem::exists(modloader::base_path()/"setup.flag");checkNewGame=!worldClient && !worldCheck && !setupCheck;note("armed");}
        }
        void title(){
            boot();
            if(!playing() && !navigatingTitle()) return;
            using namespace app::classes;
            if(Grdk::Wrapper::get_InitializedOk()){finish("cloud profile");return;}
            if(loaded) return;
            using S=app::TitleScreenManager_Screen__Enum;
            auto screen=TitleScreenManager::get_CurrentScreen();
            static int prior=-1;
            static float since=0;
            if(prior!=int(screen)){prior=int(screen);since=U::Time::get_unscaledTime();note(std::format("screen {}",prior));}
            if((setupCheck || checkNewGame) && !worldCheck && screen==S::ProfileSelected && !campaignOpen && !loaded){
                finish("unexpected stock difficulty");return;
            }
            if(screen==S::MainMenu && U::Time::get_unscaledTime()-since>1.5f){
                since=U::Time::get_unscaledTime()+30;
                TitleScreenManager::SetScreen(S::SaveSlots);
            }
        }

    }
    IL2CPP_INTERCEPT(void, TitleScreenPressStartLogic, FixedUpdate,app::TitleScreenPressStartLogic* self){
        next::TitleScreenPressStartLogic::FixedUpdate(self);
        if((!review::playing() && !navigatingTitle()) || self->fields.IgnoreCallbacks || self->fields.m_wasPressed) return;
        static int frames=0;
        if(++frames==100 && app::classes::TitleScreenManager::get_CurrentScreen()==app::TitleScreenManager_Screen__Enum::PressStart)
            app::classes::TitleScreenPressStartLogic::OnStartPressedCallback(self);
    }
    IL2CPP_INTERCEPT(void, SaveSlotsUI, EmptySaveSlotSelected,app::SaveSlotsUI* self){
        using namespace app::classes;
        if(campaignOpen)return;
        if(worldClient && worldOpened>=0){
            next::SaveSlotsUI::EmptySaveSlotSelected(self);
            return;
        }
        auto* slot=SaveSlotsUI::get_CurrentSaveSlot(self);
        if(genesis::unified() && slot){
            auto mode=genesis::inspectSlot(campaignRoot(),slot->fields.SaveSlotIndex);
            if(mode!=genesis::WorldKind::Empty)return;
        }
        if(!genesis::unified() && worldClient && (!sharedWorld() || (slot && savedAt(campaignRoot(),slot->fields.SaveSlotIndex)))){
            if(worldBoot || !enabled || !slot || SaveSlotUI::get_HasSave(slot) ||
               Grdk::Wrapper::get_InitializedOk() || SaveSlotsUI::get_IsCopying(self))return;
            setupUI=self;campaignSlot=slot->fields.SaveSlotIndex;
            standardStart=false;
            switchPrompt=campaignOpen=campaignFresh=true;
            campaignHint.clear();
            return;
        }
        if(!enabled || Grdk::Wrapper::get_InitializedOk() || !slot || SaveSlotUI::get_HasSave(slot) ||
           SaveSlotsUI::get_IsCopying(self))
            return next::SaveSlotsUI::EmptySaveSlotSelected(self);
        browser={};seedEditor={};campaign={};campaign.seed=roll_seed();confirmed=false;
        setupUI=self;campaignSlot=slot->fields.SaveSlotIndex;campaignOpen=true;campaignFresh=true;
        if(setupCheck && review::playing())review::loaded=true;
        campaignHint.clear();
        auto folder=worldFolder(campaignSlot);
        if(sharedWorld())campaign.shuffle=true;
        resumeWorld=std::filesystem::exists(folder/"SandboxSaves"/std::format("saveFile{}.uberstate",campaignSlot));
        if(resumeWorld){
            campaign.row=7;campaign.shuffle=true;
            try{
                auto data=genesis::Json::parse(std::ifstream(folder/"campaign.json"));
                genesis::loadSeed(campaign,data.at("seed"));
                campaign.difficulty=std::clamp(data.at("difficulty").get<int>(),0,2);
                campaign.talents=data.at("talents").get<bool>();
                campaign.elements=data.at("elements").get<bool>();
            }catch(...){campaignHint="Campaign data unavailable.";}
        }
        modloader::info("Genesis",std::format("Campaign options slot {}",campaignSlot));
    }
    IL2CPP_INTERCEPT(void, SaveSlotsUI, CancelDifficultyScreen,app::SaveSlotsUI* self){
        worldOpened=transitionEnd=-1;
        campaignSlot=-1;confirmed=false;
        next::SaveSlotsUI::CancelDifficultyScreen(self);
    }
    bool selectSavedWorld(int id){
        if(!sharedWorld())return true;
        if(id<0 || id>=10)return false;
        if(genesis::unified()){
            auto kind=genesis::inspectSlot(campaignRoot(),id);
            if(kind==genesis::WorldKind::Standard){
                if(!worldClient && id==worldSlot)return true;
                if(!genesis::applyWorldSettings(modloader::base_path(),campaignRoot()))return false;
                setWorldRules(false);
                worldSlot=genesis::startingStandard=id;legacyRewards=fangReward=false;
                modloader::info("Genesis",std::format("Standard save selected in slot {}",id));
                return true;
            }
            if(kind!=genesis::WorldKind::Randomized)return false;
        }
        if(id==worldSlot && worldClient)return true;
        try{
            auto folder=worldFolder(id);
            auto data=genesis::Json::parse(std::ifstream(folder/"campaign.json"));
            int version=genesis::worldRewardVersion(data,id);
            if(version && genesis::applyWorldSettings(modloader::base_path(),folder)){
                genesis::startingStandard=-1;
                setWorldRules(true);
                fangReward=version==3;
                legacyRewards=version==1;
                worldSlot=id;
                modloader::info("Genesis",std::format("Applied saved settings for slot {} reward version {}",id,version));
                return true;
            }
        }catch(const std::exception& e){
            modloader::info("Genesis",std::format("Cannot read campaign for slot {} ({})",id,e.what()));
            return false;
        }
        modloader::info("Genesis",std::format("Cannot apply campaign settings for slot {}",id));
        return false;
    }
    IL2CPP_INTERCEPT(void, SaveSlotsUI, UsedSaveSlotSelected,app::SaveSlotsUI* self){
        if(sharedWorld()){
            auto* slot=app::classes::SaveSlotsUI::get_CurrentSaveSlot(self);
            if(!slot || !selectSavedWorld(slot->fields.SaveSlotIndex))return;
        }
        campaignSlot=-1;confirmed=false;
        next::SaveSlotsUI::UsedSaveSlotSelected(self);
    }
    IL2CPP_INTERCEPT(void, SaveSlotsUI, SetDifficulty,app::SaveSlotsUI* self,app::DifficultyMode__Enum mode){
        auto* slot=app::classes::SaveSlotsUI::get_CurrentSaveSlot(self);
        confirmed=slot && slot->fields.SaveSlotIndex==campaignSlot && !app::classes::SaveSlotUI::get_HasSave(slot);
        next::SaveSlotsUI::SetDifficulty(self,mode);
    }
    IL2CPP_INTERCEPT(void, SaveSlotsUI, FixedUpdate,app::SaveSlotsUI* self){
        if(campaignOpen)return;
        using namespace app::classes;
        const bool local=enabled && !navigatingTitle() && worldOpened<0 &&
            self->fields.Active && !Grdk::Wrapper::get_InitializedOk() &&
            TitleScreenManager::get_CurrentScreen()==app::TitleScreenManager_Screen__Enum::SaveSlots &&
            !SaveSlotsUI::get_IsCopying(self) && !SaveSlotsUI::get_PromptIsOpen(self);
        if(sharedWorld() && local){
            auto* slot=SaveSlotsUI::get_CurrentSaveSlot(self);
            int id=slot?slot->fields.SaveSlotIndex:-1;
            static float refresh=-1;
            float now=U::Time::get_unscaledTime();
            if(id!=highlightedSlot || now>=refresh){
                highlightedSlot=id;
                highlightedMode=genesis::inspectSlot(campaignRoot(),id);
                refresh=now+.65f;
            }
        }else highlightedSlot=-1;
        const bool wasSelecting=local && SaveSlotsUI::get_SelectingDifficulty(self);
        auto handleSlot=[&]{
            if(local && !wasSelecting && !self->fields.m_isLockedDownloadingSaves){
                auto* selected=SaveSlotsUI::get_CurrentSaveSlot(self);
                auto* button=Core::Input::GetCommand(app::Input_Command__Enum::MenuSelect);
                bool accept=button && button->fields.IsPressed && !button->fields.WasPressed && !button->fields.Used;
                if(selected && SaveSlotUI::get_IsReady(selected) &&
                   (accept || SaveSlotsUI::get_ClickedCurrentItem(self))){
                    // Some controller paths skip UsedSaveSlotSelected. Keep native save
                    // and backup navigation intact after applying this slot's settings.
                    if(SaveSlotUI::get_HasSave(selected)){
                        if(!selectSavedWorld(selected->fields.SaveSlotIndex)){
                            if(accept)button->fields.Used=true;
                            return;
                        }
                        return next::SaveSlotsUI::FixedUpdate(self);
                    }
                    if(accept)button->fields.Used=true;
                    modloader::info("Genesis","Opening campaign before profile selection");
                    SaveSlotsUI::EmptySaveSlotSelected(self);
                    return;
                }
            }
            next::SaveSlotsUI::FixedUpdate(self);
        };
        static bool press=false;
        if(press && review::playing()){
            press=false;
            auto* slot=SaveSlotsUI::get_CurrentSaveSlot(self);
            auto* select=Core::Input::GetCommand(app::Input_Command__Enum::MenuSelect);
            if(!local || !slot || slot->fields.SaveSlotIndex!=1 || SaveSlotUI::get_HasSave(slot) || !select){
                review::finish("unexpected menu target");return;
            }
            auto& b=select->fields;
            bool prior=b.WasPressed,current=b.IsPressed,used=b.Used;
            b.WasPressed=false;b.IsPressed=true;b.Used=false;
            handleSlot();
            b.WasPressed=prior;b.IsPressed=current;b.Used=used;
        }else handleSlot();
        if(campaignOpen)return;
        // Some native navigation paths can enter difficulty without calling the slot callback.
        if(local && !wasSelecting && SaveSlotsUI::get_SelectingDifficulty(self)){
            auto* selected=SaveSlotsUI::get_CurrentSaveSlot(self);
            if(selected && SaveSlotUI::get_IsReady(selected) && !SaveSlotUI::get_HasSave(selected) &&
               !SaveSlotsUI::get_IsCopying(self)){
                modloader::info("Genesis","Redirecting native difficulty to campaign setup");
                SaveSlotsUI::CancelDifficultyScreen(self);
                SaveSlotsUI::EmptySaveSlotSelected(self);
                return;
            }
        }
        if((!review::playing() && !navigatingTitle()) || review::loaded || !self->fields.Active || self->fields.m_isLockedDownloadingSaves ||
            Grdk::Wrapper::get_InitializedOk() || TitleScreenManager::get_CurrentScreen()!=app::TitleScreenManager_Screen__Enum::SaveSlots ||
            SaveSlotsUI::get_PromptIsOpen(self) || SaveSlotsUI::get_SelectingDifficulty(self) || SaveSlotsUI::get_IsCopying(self)) return;
        auto* slot=SaveSlotsUI::get_CurrentSaveSlot(self);
        int target=returnSlot>=0?returnSlot:worldBoot?worldSlot:((setupCheck||worldCheck||review::checkNewGame)?1:0);
        if(slot && slot->fields.SaveSlotIndex!=target){
            SaveSlotsUI::SetCurrentItemAndScrollNow(self,target);
            return;
        }
        if(!slot || !SaveSlotUI::get_IsReady(slot) || (!navigatingTitle() && SaveSlotUI::get_HasSave(slot)==(setupCheck||worldCheck||review::checkNewGame))) return;
        static int frames=0;
        if(++frames<45) return;
        if(review::checkNewGame)frames=44;
        if(returnSlot>=0){
            // A standard save hidden in the other runtime must never be treated as an empty slot.
            returnSlot=-1;
            if(!SaveSlotUI::get_HasSave(slot)){
                SaveSlotsUI::EmptySaveSlotSelected(self);
                if(campaignOpen && !resumeWorld && !switchPrompt){
                    if(auto* value=std::getenv("GENESIS_STANDARD_OPTIONS")){
                        std::string_view options(value);
                        if(options.size()==3 && options[0]>='0' && options[0]<='2' &&
                           options.substr(1).find_first_not_of("01")==std::string_view::npos){
                            campaign.difficulty=options[0]-'0';
                            campaign.talents=options[1]=='1';campaign.elements=options[2]=='1';
                            campaign.shuffle=false;campaign.row=7;
                            campaignHint="Standard settings restored. A to start.";
                        }
                    }
                }
            }
            return;
        }
        if(worldBoot){
            if(worldCheck){
                if(!std::filesystem::exists(modloader::base_path()/"ready.flag"))
                    std::ofstream(modloader::base_path()/"ready.flag")<<"empty slot";
                if(!std::filesystem::exists(modloader::base_path()/"record.flag"))return;
                review::loaded=true;
            }
            worldBoot=false;
            if(SaveSlotUI::get_HasSave(slot)){
                modloader::info("Genesis","Opening saved world");
                SaveSlotsUI::UsedSaveSlotSelected(self);
                if(worldCheck)std::ofstream(modloader::base_path()/"resume-prompt.flag")<<"continue";
            }
            else{
                campaignSlot=target;confirmed=true;worldOpened=U::Time::get_unscaledTime();
                SaveSlotsUI::EmptySaveSlotSelected(self);
            }
            return;
        }
        if(setupCheck || worldCheck || review::checkNewGame){
            if(!std::filesystem::exists(modloader::base_path()/"ready.flag"))
                std::ofstream(modloader::base_path()/"ready.flag")<<"empty slot";
            if(!std::filesystem::exists(modloader::base_path()/"record.flag"))return;
            if((setupCheck || review::checkNewGame) && !worldCheck){
                // Exercise the real slot selection from the input command, including any inlined calls.
                static int attempts=0;
                if(++attempts>90){review::finish("menu select failed");return;}
                if(attempts%15==1){
                    review::note("pressing menu select on empty slot");
                    press=true;
                }
                return;
            }
            review::loaded=true;
            if(worldCheck){
                campaignSlot=target;campaign.shuffle=true;campaign.seed=12345;
                worldOpened=U::Time::get_unscaledTime();confirmed=true;
                review::note("opening world");
            }
            SaveSlotsUI::EmptySaveSlotSelected(self);
            return;
        }
        review::loaded=true;
        review::note("loading isolated slot");
        SaveSlotsUI::UsedSaveSlotSelected(self);
        std::ofstream(modloader::base_path()/"resume-prompt.flag")<<"slot confirmed";
    }
    void dispatch_world(){
        using namespace app::classes;
        float now=U::Time::get_unscaledTime();
        if(worldOpened<0)return;
        if(now-worldOpened>8){
            worldOpened=-1;return;
        }
        if(now-worldOpened<1.5f)return;
        const char* names[]={"0. easyMode","0. normalMode","0. hardMode"};
        auto* button=U::GameObject::Find(il2cpp::string_new(names[campaign.difficulty]));
        if(!button)return;
        auto* menu=il2cpp::unity::get_component<app::CleverMenuItem>(button,types::CleverMenuItem::get_class());
        if(!menu || !menu->fields.PressedCallback)return;
        worldOpened=-1;
        transitionEnd=now+3;
        modloader::info("Genesis",std::format("Starting game on {}",genesis::difficulties[campaign.difficulty]));
        il2cpp::invoke(menu->fields.PressedCallback,"Invoke");
    }

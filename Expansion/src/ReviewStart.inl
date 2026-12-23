    // Only the isolated review launch sets this variable. No global input playback.
    namespace U=app::classes::UnityEngine;
    genesis::Campaign campaign;
    void reset_setup_panel();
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
    bool launchingWorld=false;
    void request_world(int slot);
    bool pickupCheck=false,standardCheck=false;
    bool recoveryRewards=false,shieldRewards=false,torchRewards=false,extendedRewards=false,legacyRewards=false,fangReward=false,burstRewards=false;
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
    bool sharedWorld(){return genesis::steamRelease() || std::getenv("GENESIS_SHARED_WORLD")!=nullptr;}
    auto campaignRoot(){
        auto base=std::filesystem::weakly_canonical(modloader::base_path());
        return sharedWorld()?base.parent_path():base;
    }
    auto worldFolder(int slot){return campaignRoot()/"Worlds"/std::to_string(slot);}
    bool savedAt(const std::filesystem::path& root,int slot){
        return std::filesystem::exists(root/"SandboxSaves"/std::format("saveFile{}.uberstate",slot));
    }
    #include "WorldDetails.inl"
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
        bool bowTargets=false,bowCheck=false,holdBow=false,bowConfirmed=false;
        int impactVariant=-1;
        bool spikeTalents=false;
        bool sealCheck=false,meleeTalents=false,regenCheck=false;
        struct MeleeTake {Weapon weapon; int slot; bool breaks=false;};
        constexpr MeleeTake meleeTakes[]={
            {Weapon::Edge,0},{Weapon::Edge,1},{Weapon::Edge,3},{Weapon::Edge,4},
            {Weapon::Edge,5},{Weapon::Edge,2},{Weapon::Hammer,0,true},
            {Weapon::Hammer,1},{Weapon::Hammer,2},{Weapon::Hammer,3},
            {Weapon::Hammer,4},{Weapon::Edge,0,true},{Weapon::Hammer,0}
        };
        int switchedSpike=-1;
        bool holdSpike=false;
        app::Vector3 spikeTarget{};
        int switchedBow=-1;
        bool armedShot=false,burstConfirmed=false;
        using namespace genesis::review;
        bool copiedSave=false,profiles=false;
        int profileIndex=0;
        bool switchCheck=false,continuing=false,secondSeed=false,goalCheck=false,utilityCheck=false,fragmentCheck=false;
        bool skullCheck=false;
        int visits=0;
        float profileSince=-1;
        bool talentCheck=false,arsenalCheck=false,sentryCheck=false,burstCheck=false,radiantCheck=false;
        bool iconCheck=false,shieldCheck=false,originalCheck=false,wheelCheck=false,wheelTesting=false,wheelHeld=false,wheelPassed=true;
        void test_wheel(app::GameController* game);
        void test_shield_icons(app::GameController* game);
        bool encounterCheck=false,windCheck=false,windMiss=false;
        int gustHits=0;
        float pendingHealth=-1;
        float gustAt=-1;
        float interactUntil=-1;
        float bossVisibleAt=-100;
        bool debugVariantsCheck=false,debugApplied=false;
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
        std::ofstream log,combatLog;
        void note(const std::string& msg){
            if(!playing()) return;
            modloader::info("Genesis", "Review "+msg);
            if(log) log<<std::format("{:.3f},{},{}",U::Time::get_unscaledTime()-origin,index,msg)<<std::endl;
        }
        void finish(const char* why){
            if(!playing()) return;
            note(why); stopped=true; running=stockHeal=false;
            log.close();
            if(combatLog.is_open())combatLog.close();
            std::ofstream(modloader::base_path()/"done.txt")<<why;
        }
        void boot(){
            static bool seen=false;
            if(seen) return;
            seen=true;
            auto* flag=std::getenv("GENESIS_REVIEW");
            requested=!genesis::steamRelease() && enabled && flag && std::string(flag)=="1" && std::filesystem::exists(modloader::base_path()/"review.flag");
            regenCheck=requested && std::filesystem::exists(modloader::base_path()/"regen.flag");
            arsenalCheck=requested && std::filesystem::exists(modloader::base_path()/"arsenal.flag");
            shieldCheck=arsenalCheck && std::filesystem::exists(modloader::base_path()/"shield.flag");
            wheelCheck=arsenalCheck && std::filesystem::exists(modloader::base_path()/"wheel.flag");
            iconCheck=wheelCheck && std::filesystem::exists(modloader::base_path()/"icons.flag");
            originalCheck=wheelCheck && std::filesystem::exists(modloader::base_path()/"original-torch.flag");
            windCheck=arsenalCheck && std::filesystem::exists(modloader::base_path()/"wind.flag");
            encounterCheck=arsenalCheck && std::filesystem::exists(modloader::base_path()/"encounters.flag");
            debugVariantsCheck=arsenalCheck && std::filesystem::exists(modloader::base_path()/"debug-variants.flag");
            bowTargets=arsenalCheck && std::filesystem::exists(modloader::base_path()/"bow-targets.flag");
            spikeTalents=arsenalCheck && std::filesystem::exists(modloader::base_path()/"spike-talents.flag");
            meleeTalents=arsenalCheck && std::filesystem::exists(modloader::base_path()/"melee-talents.flag");
            sealCheck=meleeTalents || (arsenalCheck && std::filesystem::exists(modloader::base_path()/"seals.flag"));
            bowCheck=bowTargets || arsenalCheck && std::filesystem::exists(modloader::base_path()/"bow.flag");
            radiantCheck=arsenalCheck && std::filesystem::exists(modloader::base_path()/"radiant.flag");
            burstCheck=arsenalCheck && std::filesystem::exists(modloader::base_path()/"burst.flag");
            sentryCheck=arsenalCheck && std::filesystem::exists(modloader::base_path()/"sentry.flag");
            standardCheck=requested && std::filesystem::exists(modloader::base_path()/"standard.flag");
            skullCheck=standardCheck && genesis::unified() && std::filesystem::exists(modloader::base_path()/"skulls.flag");
            pickupCheck=requested && std::filesystem::exists(modloader::base_path()/"pickups.flag");
            worldCheck=requested && std::filesystem::exists(modloader::base_path()/"world.flag");
            worldClient=genesis::steamRelease() || std::getenv("GENESIS_WORLD")!=nullptr;
            if(!worldClient && !requested && std::getenv("GENESIS_HANDOFF")){
                if(auto* value=std::getenv("GENESIS_RETURN_SLOT"))returnSlot=genesis::parseReturnSlot(value);
            }
            if(worldClient && !genesis::steamRelease() && !std::getenv("GENESIS_LOBBY") && std::filesystem::exists(modloader::base_path()/"campaign.json")){
                try{
                    auto data=genesis::Json::parse(std::ifstream(modloader::base_path()/"campaign.json"));
                    recoveryRewards=data.value("rewardVersion",1)>=8;
                    shieldRewards=data.value("rewardVersion",1)>=7;
                    torchRewards=data.value("rewardVersion",1)>=6;
                    extendedRewards=data.value("rewardVersion",1)>=5;
                    burstRewards=data.value("rewardVersion",1)>=4;
                    fangReward=data.value("rewardVersion",1)>=3;
                    legacyRewards=data.value("rewardVersion",1)==1;
                    campaign.shuffle=true;
                    data.at("slot").get_to(worldSlot);
                    genesis::loadSeed(campaign,data.at("seed"));
                    data.at("elements").get_to(campaign.elements);
                    campaign.combatLock=data.value("combatLock",true);
                    data.at("talents").get_to(campaign.talents);
                    if(!campaign.skulls.read(data))throw std::runtime_error("Invalid skull options");
                    data.at("difficulty").get_to(campaign.difficulty);
                    worldBoot=worldSlot>=0 && worldSlot<10 && campaign.difficulty>=0 && campaign.difficulty<3;
                }catch(...){modloader::info("Genesis","Invalid campaign metadata");}
            }
            profiles=requested && genesis::unified() && std::filesystem::exists(modloader::base_path()/"profiles.flag");
            switchCheck=profiles && std::filesystem::exists(modloader::base_path()/"switch.flag");
            goalCheck=requested && std::filesystem::exists(modloader::base_path()/"goals.flag");
            utilityCheck=requested && std::filesystem::exists(modloader::base_path()/"utility.flag");
            fragmentCheck=requested && std::filesystem::exists(modloader::base_path()/"fragments.flag");
            secondSeed=requested && std::filesystem::exists(modloader::base_path()/"second-seed.flag");
            if(requested){
                setupCheck=std::filesystem::exists(modloader::base_path()/"setup.flag");
                copiedSave=!profiles && !worldBoot && !worldCheck && !setupCheck;
                note("armed");
            }
        }
        bool pendingWorldResume=false;
        void resumeProfile(){
            using namespace app::classes;
            if(continuing)return;
            auto age=U::Time::get_unscaledTime()-profileSince;
            if(age>8.f){finish("Continue screen timeout");return;}
            if(age<1.3f || worldDetails.opacity()<.95f)return;
            auto* menu=types::TitleScreenManager::get_class()->static_fields->s_instance->fields.ProfileSelectedScreen;
            namespace Nav=app::classes::CleverMenuItemSelectionManager;
            int choice=-1;
            std::string observed;
            for(int i=0;i<Nav::get_MenuItemsCount(menu);++i){
                auto* item=Nav::GetMenuItem(menu,i);
                if(!il2cpp::unity::is_valid(item))continue;
                auto name=il2cpp::unity::get_object_name(item);
                auto boxes=il2cpp::unity::get_components_in_children<app::MessageBox>(il2cpp::unity::get_game_object(item),types::MessageBox::get_class());
                for(auto* box:boxes)if(auto* label=MessageBox::get_CurrentMessage(box))name+=" "+il2cpp::convert_csstring(label);
                observed+=" ["+name+"]";
                for(auto& c:name)if(c>='A' && c<='Z')c+='a'-'A';
                if(name.find("continue")==std::string::npos)continue;
                if(choice>=0){note(observed);finish("ambiguous Continue");return;}
                choice=i;
            }
            if(choice<0){note(observed);finish("missing Continue");return;}
            auto* target=Nav::GetMenuItem(menu,choice);
            if(Nav::get_CurrentMenuItem(menu)!=target)Nav::SetCurrentItem(menu,choice,true);
            if(age<2.6f || Nav::get_CurrentMenuItem(menu)!=target)return;
            note("verified Continue"+observed);
            if(copiedSave)note("copied world opened Continue directly");
            continuing=true;
            pendingWorldResume=false;
            Nav::PressCurrentItem(menu);
        }
        void title(){
            boot();
            if(!playing() && !navigatingTitle()) return;
            using namespace app::classes;
            if(Grdk::Wrapper::get_InitializedOk()){finish("cloud profile");return;}
            if((copiedSave || pendingWorldResume) && playing() && loaded && !continuing){
                if(campaignOpen){finish("unexpected new game options");return;}
                if(TitleScreenManager::get_CurrentScreen()==app::TitleScreenManager_Screen__Enum::ProfileSelected){
                    if(copiedSave && (worldDetails.slot!=0 || worldClient)){finish("unexpected copied world");return;}
                    if(pendingWorldResume && worldDetails.slot!=worldSlot){finish("unexpected world slot");return;}
                    resumeProfile();
                }else if(U::Time::get_unscaledTime()-profileSince>8.f)finish("Continue screen timeout");
                return;
            }
            if(profiles && playing()){
                auto now=U::Time::get_unscaledTime();
                if(campaignOpen || std::filesystem::exists(modloader::base_path()/"stop.flag")){finish("profiles interrupted");return;}
                if(loaded && TitleScreenManager::get_CurrentScreen()==app::TitleScreenManager_Screen__Enum::ProfileSelected && now-profileSince>2.5f){
                    if(profileIndex!=worldDetails.slot || worldClient!=(!skullCheck && profileIndex!=0)){finish("wrong mode");return;}
                    if(skullCheck && (worldDetails.mods.mask!=3078 || worldDetails.mods.wrathBonus!=80 ||
                       worldDetails.mods.colossusBonus!=30 || worldDetails.mods.furyBonus!=40)){
                        finish("wrong skull list on Continue");return;
                    }
                    if(switchCheck){
                        resumeProfile();
                        return;
                    }
                    if(profileIndex==1){finish("profiles ready");return;}
                    ++profileIndex;loaded=false;profileSince=now;
                    TitleScreenManager::SetScreen(app::TitleScreenManager_Screen__Enum::SaveSlots);
                    return;
                }
            }
            if(loaded) return;
            using S=app::TitleScreenManager_Screen__Enum;
            auto screen=TitleScreenManager::get_CurrentScreen();
            static int prior=-1;
            static float since=0;
            if(prior!=int(screen)){prior=int(screen);since=U::Time::get_unscaledTime();note(std::format("screen {}",prior));}
            if(setupCheck && !worldCheck && screen==S::ProfileSelected && !campaignOpen && !loaded){
                finish("unexpected stock difficulty");return;
            }
            if(switchCheck && visits>0 && screen==S::RaceMenuScreen && U::Time::get_unscaledTime()-since>2.f){
                note("Returning from Spirit Trials to main menu");
                TitleScreenManager::SetScreen(S::MainMenu);
                return;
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
        static int frames=0,visit=-1;
        if(visit!=review::visits){visit=review::visits;frames=0;}
        if(app::classes::TitleScreenManager::get_CurrentScreen()==app::TitleScreenManager_Screen__Enum::PressStart && ++frames==100)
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
        if(!enabled || Grdk::Wrapper::get_InitializedOk() || !slot || SaveSlotsUI::get_IsCopying(self))
            return next::SaveSlotsUI::EmptySaveSlotSelected(self);
        if(launchingWorld || worldBoot)return;
        if(SaveSlotUI::get_HasSave(slot)){SaveSlotsUI::UsedSaveSlotSelected(self);return;}
        const int id=slot->fields.SaveSlotIndex;
        if(id<0 || id>=10)return;
        auto mode=genesis::inspectSlot(campaignRoot(),id);
        if(mode!=genesis::WorldKind::Empty){
            // A legacy split client cannot see the other save directory. Go straight
            // to its native used-slot menu, without opening new-world setup.
            if(genesis::unified() || review::requested || !std::getenv("GENESIS_HANDOFF"))return;
            if(mode==genesis::WorldKind::Randomized && !worldClient){request_world(id);return;}
            if(mode==genesis::WorldKind::Standard && worldClient && sharedWorld()){
                std::ofstream out(modloader::base_path()/"next-world.txt");
                out<<"return:"<<id;out.close();
                if(out){launchingWorld=true;U::Application::Quit_2();}
            }
            return;
        }
        worldDetails={};
        reset_setup_panel();browser={};seedEditor={};campaign={};campaign.seed=roll_seed();confirmed=false;
        setupUI=self;campaignSlot=slot->fields.SaveSlotIndex;campaignOpen=true;campaignFresh=true;
        if(setupCheck && review::playing())review::loaded=true;
        campaignHint.clear();
        // Keep the original route and quest choices. Add travel support for
        // new randomized games without changing recorded fixture item pools.
        if(!review::requested)campaign.header[40]=campaign.header[41]=true;
        if(sharedWorld())campaign.shuffle=true;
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
                worldSlot=genesis::startingStandard=id;recoveryRewards=shieldRewards=torchRewards=extendedRewards=legacyRewards=fangReward=burstRewards=false;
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
                recoveryRewards=version>=8;shieldRewards=version>=7;torchRewards=version>=6;extendedRewards=version>=5;burstRewards=version>=4;fangReward=version>=3;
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
        worldDetails.read(app::classes::SaveSlotsUI::get_CurrentSaveSlot(self));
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
                        worldDetails.read(selected);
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
            const bool occupied=review::copiedSave || review::profiles;
            int expected=review::profiles?review::profileIndex:occupied?0:1;
            if(!local || !slot || slot->fields.SaveSlotIndex!=expected || !SaveSlotUI::get_IsReady(slot) ||
               SaveSlotUI::get_HasSave(slot)!=occupied || !select){
                review::finish("unexpected menu target");return;
            }
            auto& b=select->fields;
            bool prior=b.WasPressed,current=b.IsPressed,used=b.Used;
            b.WasPressed=false;b.IsPressed=true;b.Used=false;
            handleSlot();
            b.WasPressed=prior;b.IsPressed=current;b.Used=used;
            if(occupied){
                if(campaignOpen || SaveSlotsUI::get_SelectingDifficulty(self)){review::finish("unexpected new game options");return;}
                review::loaded=true;
                review::profileSince=U::Time::get_unscaledTime();
                return;
            }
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
        int target=review::profiles?review::profileIndex:returnSlot>=0?returnSlot:worldBoot?worldSlot:((setupCheck||worldCheck)?1:0);
        if(slot && slot->fields.SaveSlotIndex!=target){
            SaveSlotsUI::SetCurrentItemAndScrollNow(self,target);
            return;
        }
        if(!slot || !SaveSlotUI::get_IsReady(slot) || (!navigatingTitle() && SaveSlotUI::get_HasSave(slot)==(setupCheck||worldCheck))) return;
        if(review::profiles){
            auto now=U::Time::get_unscaledTime();
            if(!std::filesystem::exists(modloader::base_path()/"ready.flag"))std::ofstream(modloader::base_path()/"ready.flag")<<"occupied";
            if(!std::filesystem::exists(modloader::base_path()/"record.flag"))return;
            if(review::profileSince<0)review::profileSince=now;
            static bool capturedSlots=false;
            if(target==0 && !capturedSlots && now-review::profileSince>.9f){
                capturedSlots=true;
                U::ScreenCapture::CaptureScreenshot_1(il2cpp::string_new((modloader::base_path()/"Slots.png").wstring()));
            }
            if(now-review::profileSince<1.6f)return;
            press=true;
            return;
        }
        static int frames=0;
        if(++frames<45) return;
        if(returnSlot>=0){
            // A standard save hidden in the other runtime must never be treated as an empty slot.
            returnSlot=-1;
            if(SaveSlotUI::get_HasSave(slot))SaveSlotsUI::UsedSaveSlotSelected(self);
            else{
                SaveSlotsUI::EmptySaveSlotSelected(self);
                if(campaignOpen && !switchPrompt){
                    if(auto* value=std::getenv("GENESIS_STANDARD_OPTIONS")){
                        std::string_view options(value);
                        if(campaign.skulls.readOptions(options,campaign.combatLock)){
                            campaign.difficulty=options[0]-'0';
                            campaign.talents=options[1]=='1';campaign.elements=options[2]=='1';
                            campaign.shuffle=false;campaign.row=9;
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
                if(worldCheck){
                    review::pendingWorldResume=true;
                    review::profileSince=U::Time::get_unscaledTime();
                }
            }
            else{
                campaignSlot=target;confirmed=true;worldOpened=U::Time::get_unscaledTime();
                SaveSlotsUI::EmptySaveSlotSelected(self);
            }
            return;
        }
        if(setupCheck || worldCheck){
            if(!std::filesystem::exists(modloader::base_path()/"ready.flag"))
                std::ofstream(modloader::base_path()/"ready.flag")<<"empty slot";
            if(!std::filesystem::exists(modloader::base_path()/"record.flag"))return;
            if(setupCheck && !worldCheck){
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
        if(review::copiedSave){
            auto ready=modloader::base_path()/"ready.flag";
            if(!std::filesystem::exists(ready))std::ofstream(ready)<<"occupied";
            if(!std::filesystem::exists(modloader::base_path()/"record.flag"))return;
            review::note("pressing menu select on copied world");
            press=true;
        }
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

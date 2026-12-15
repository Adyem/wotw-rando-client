    // Only the isolated review launch sets this variable. No global input playback.
    namespace U=app::classes::UnityEngine;
    genesis::Campaign campaign;
    unsigned campaignSeed=0;
    int campaignSlot=-1;
    bool campaignOpen=false,confirmed=false,setupCheck=false;
    app::SaveSlotsUI* setupUI=nullptr;
    unsigned roll_seed(){
        return unsigned(std::chrono::steady_clock::now().time_since_epoch().count()%1000000000);
    }
    namespace review {
        using namespace genesis::review;
        bool talentCheck=false;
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
            if(requested){setupCheck=std::filesystem::exists(modloader::base_path()/"setup.flag");note("armed");}
        }
        void title(){
            boot();
            if(!playing()) return;
            using namespace app::classes;
            if(Grdk::Wrapper::get_InitializedOk()){finish("cloud profile");return;}
            if(loaded) return;
            using S=app::TitleScreenManager_Screen__Enum;
            auto screen=TitleScreenManager::get_CurrentScreen();
            static int prior=-1;
            static float since=0;
            if(prior!=int(screen)){prior=int(screen);since=U::Time::get_unscaledTime();note(std::format("screen {}",prior));}
            if(screen==S::MainMenu && U::Time::get_unscaledTime()-since>1.5f){
                since=U::Time::get_unscaledTime()+30;
                TitleScreenManager::SetScreen(S::SaveSlots);
            }
        }

    }
    IL2CPP_INTERCEPT(void, TitleScreenPressStartLogic, FixedUpdate,app::TitleScreenPressStartLogic* self){
        next::TitleScreenPressStartLogic::FixedUpdate(self);
        if(!review::playing() || self->fields.IgnoreCallbacks || self->fields.m_wasPressed) return;
        static int frames=0;
        if(++frames==100 && app::classes::TitleScreenManager::get_CurrentScreen()==app::TitleScreenManager_Screen__Enum::PressStart)
            app::classes::TitleScreenPressStartLogic::OnStartPressedCallback(self);
    }
    IL2CPP_INTERCEPT(void, SaveSlotsUI, EmptySaveSlotSelected,app::SaveSlotsUI* self){
        using namespace app::classes;
        if(campaignOpen)return;
        auto* slot=SaveSlotsUI::get_CurrentSaveSlot(self);
        if(!enabled || Grdk::Wrapper::get_InitializedOk() || !slot || SaveSlotUI::get_HasSave(slot) ||
           SaveSlotsUI::get_IsCopying(self) || (review::requested && !setupCheck))
            return next::SaveSlotsUI::EmptySaveSlotSelected(self);
        campaign={};campaign.seed=roll_seed();confirmed=false;
        setupUI=self;campaignSlot=slot->fields.SaveSlotIndex;campaignOpen=true;
        modloader::info("Genesis",std::format("Campaign options slot {}",campaignSlot));
    }
    IL2CPP_INTERCEPT(void, SaveSlotsUI, CancelDifficultyScreen,app::SaveSlotsUI* self){
        campaignSlot=-1;confirmed=false;
        next::SaveSlotsUI::CancelDifficultyScreen(self);
    }
    IL2CPP_INTERCEPT(void, SaveSlotsUI, UsedSaveSlotSelected,app::SaveSlotsUI* self){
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
        next::SaveSlotsUI::FixedUpdate(self);
        using namespace app::classes;
        if(!review::playing() || review::loaded || !self->fields.Active || self->fields.m_isLockedDownloadingSaves ||
            Grdk::Wrapper::get_InitializedOk() || TitleScreenManager::get_CurrentScreen()!=app::TitleScreenManager_Screen__Enum::SaveSlots ||
            SaveSlotsUI::get_PromptIsOpen(self) || SaveSlotsUI::get_SelectingDifficulty(self) || SaveSlotsUI::get_IsCopying(self)) return;
        auto* slot=SaveSlotsUI::get_CurrentSaveSlot(self);
        int target=setupCheck?1:0;
        if(slot && slot->fields.SaveSlotIndex!=target){
            SaveSlotsUI::SetCurrentItemAndScrollNow(self,target);
            return;
        }
        if(!slot || !SaveSlotUI::get_IsReady(slot) || SaveSlotUI::get_HasSave(slot)==setupCheck) return;
        static int frames=0;
        if(++frames<45) return;
        if(setupCheck){
            if(!std::filesystem::exists(modloader::base_path()/"ready.flag"))
                std::ofstream(modloader::base_path()/"ready.flag")<<"empty slot";
            if(!std::filesystem::exists(modloader::base_path()/"record.flag"))return;
            review::loaded=true;
            SaveSlotsUI::EmptySaveSlotSelected(self);
            return;
        }
        review::loaded=true;
        review::note("loading isolated slot");
        SaveSlotsUI::UsedSaveSlotSelected(self);
        std::ofstream(modloader::base_path()/"continue.flag")<<"slot confirmed";
    }

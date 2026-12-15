    // Only the isolated review launch sets this variable. No global input playback.
    namespace U=app::classes::UnityEngine;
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
            if(requested) note("armed");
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
    IL2CPP_INTERCEPT(void, SaveSlotsUI, FixedUpdate,app::SaveSlotsUI* self){
        next::SaveSlotsUI::FixedUpdate(self);
        using namespace app::classes;
        if(!review::playing() || review::loaded || !self->fields.Active || self->fields.m_isLockedDownloadingSaves ||
            Grdk::Wrapper::get_InitializedOk() || TitleScreenManager::get_CurrentScreen()!=app::TitleScreenManager_Screen__Enum::SaveSlots ||
            SaveSlotsUI::get_PromptIsOpen(self) || SaveSlotsUI::get_SelectingDifficulty(self) || SaveSlotsUI::get_IsCopying(self)) return;
        auto* slot=SaveSlotsUI::get_CurrentSaveSlot(self);
        if(slot && slot->fields.SaveSlotIndex!=0){
            SaveSlotsUI::SetCurrentItemAndScrollNow(self,0);
            return;
        }
        if(!slot || !SaveSlotUI::get_IsReady(slot) || !SaveSlotUI::get_HasSave(slot)) return;
        static int frames=0;
        if(++frames<45) return;
        review::loaded=true;
        review::note("loading isolated slot");
        SaveSlotsUI::UsedSaveSlotSelected(self);
        std::ofstream(modloader::base_path()/"continue.flag")<<"slot confirmed";
    }

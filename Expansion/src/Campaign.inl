    std::string campaignHint;
    void update_campaign(){
        using namespace app::classes;
        if(!campaignOpen)return;
        auto& c=campaign;
        float now=U::Time::get_unscaledTime();
        auto close=[&](){campaignOpen=false;previous=pending=0;suppressUntil=now+.25f;};
        if(!setupUI || !il2cpp::unity::is_valid(setupUI) || !setupUI->fields.Active ||
           TitleScreenManager::get_CurrentScreen()!=app::TitleScreenManager_Screen__Enum::SaveSlots){
            close();campaignSlot=-1;return;
        }
        unsigned k=pending;pending=0;
        if(setupCheck && review::playing()){
            static float start=now;
            static int step=0;
            if(now-start<.45f*step+.55f)return;
            constexpr unsigned actions[]={Right,Down,Accept,0,0,Down,Down,Down,Accept,Up,Right,Down,Accept,Down,Down,Accept,Right,0,Next,0,Next,0,Next,0,Back,Back};
            if(step==3 || step==17 || step==19 || step==21 || step==23){
                auto path=modloader::base_path()/(step==3?std::string("Campaign.png"):std::format("Randomizer-{}.png",c.page));
                U::ScreenCapture::CaptureScreenshot_1(il2cpp::string_new(path.wstring()));
            }
            k=step<int(std::size(actions))?actions[step++]:unsigned(Back);
        }
        if(c.page){
            if(k&Back){c.page=0;return;}
            if(k&(Prev|Next)){c.page=1+(c.page-1+((k&Next)?1:3))%4;c.option=0;}
            if(k&(Up|Down))c.option=(c.option+((k&Down)?1:c.count()-1))%c.count();
            if(k&(Accept|Left|Right))c.configure((k&Left)?-1:1);
            return;
        }
        if(c.editing){
            if(k&Left)c.digit=(c.digit+8)%9;
            if(k&Right)c.digit=(c.digit+1)%9;
            if(k&(Up|Down))c.adjust(k&Up?1:-1);
            for(int i=0;i<10;i++){
                if(U::Input::GetKeyDown_1(Key(int(Key::Alpha0)+i)) || U::Input::GetKeyDown_1(Key(int(Key::Keypad0)+i))){
                    unsigned unit=1;for(int j=c.digit;j<8;j++)unit*=10;
                    c.seed=c.seed-c.seed/unit%10*unit+i*unit;c.digit=(c.digit+1)%9;
                }
            }
            if(k&(Accept|Back))c.editing=false;
            return;
        }
        if(k&Back){
            close();campaignSlot=-1;
            if(setupCheck)review::finish(c.shuffle && c.row==6 && c.difficulty==2 && c.logic==1?"setup passed":"setup failed");
            return;
        }
        if(k)campaignHint.clear();
        if(k&(Up|Down))c.move(k&Down?1:-1);
        if(k&(Accept|Left|Right)){
            if(c.row<4)c.adjust(k&Left?-1:1);
            else if(c.row==4){c.editing=true;c.digit=0;}
            else if(c.row==5)c.seed=roll_seed();
            else if(c.row==6){c.page=1;c.option=0;}
            else if(k&Accept){
                auto* slot=SaveSlotsUI::get_CurrentSaveSlot(setupUI);
                if(!slot || slot->fields.SaveSlotIndex!=campaignSlot || SaveSlotUI::get_HasSave(slot))return;
                if(c.shuffle){campaignHint="Randomizer play is still in development.";return;}
                close();
                next::SaveSlotsUI::EmptySaveSlotSelected(setupUI);
                SaveSlotsUI::SetDifficulty(setupUI,app::DifficultyMode__Enum(c.difficulty));
            }
        }
    }

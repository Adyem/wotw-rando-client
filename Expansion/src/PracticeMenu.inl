    using ScreenId=app::MenuScreenManager_Screens__Enum;
    bool book(){
        if(!enabled || !inWorld) return false;
        auto* m=app::classes::Game::UI::get_Menu();
        if(!m || !m->fields.m_isPaused) return false;
        auto s=m->fields.CurrentScreen;
        return s==ScreenId::Inventory || s==ScreenId::WorldMap || s==ScreenId::Shards || s==ScreenId::Spells;
    }
    enum Row {Preset,Life,Energy,MaxLife,MaxEnergy,Restore,Edge,Element,Cast,Unlock,Choose,Strike,Freeze,Orb,Capture,Photo,Rows};
    int cursor=0;
    bool tabShot=false, queuedCast=false,grantOnResume=false;
    float suppressUntil=0,repeatAt=0;
    unsigned previous=0;
    enum Button:unsigned { Up=1,Down=2,Left=4,Right=8,Accept=16,Back=32,Prev=64,Next=128,Toggle=256 };
    unsigned pending=0;
    app::MenuTabManager* tabs=nullptr;
    int enteredFrom=0;
    void enter_debug(int from){
        open=true; enteredFrom=from; pending=0; previous=~0u;
        repeatAt=U::Time::get_unscaledTime()+.32f;
        feedback="Select a value or run a test.";
        modloader::info("Genesis","Debugger tab opened");
    }
    void leave_debug(){
        open=false;pending=0;
        suppressUntil=U::Time::get_unscaledTime()+.16f;
    }
    IL2CPP_INTERCEPT(void, MenuTabManager, OpenNextTab, app::MenuTabManager* self){
        if(book() && app::classes::Game::UI::get_Menu()->fields.CurrentScreen==ScreenId::Inventory){
            tabs=self; enter_debug(1);return;
        }
        next::MenuTabManager::OpenNextTab(self);
    }
    IL2CPP_INTERCEPT(void, MenuTabManager, OpenPreviousTab, app::MenuTabManager* self){
        if(book() && self->fields.Tabs){
            auto i=app::classes::MenuTabManager::GetPreviousPageIndex(self);
            auto& list=self->fields.Tabs->fields;
            if(i>=0 && i<list._size && list._items && list._items->vector[i] &&
                list._items->vector[i]->fields.Screen==ScreenId::Inventory){
                tabs=self; enter_debug(-1);return;
            }
        }
        next::MenuTabManager::OpenPreviousTab(self);
    }
    // Read the same remapped commands as the game, then isolate the page underneath.
    bool isolate=false;
    IL2CPP_INTERCEPT(bool, SmartInput::CompoundButtonInput, GetValue, app::CompoundButtonInput* input){
        return !isolate && next::SmartInput::CompoundButtonInput::GetValue(input);
    }
    IL2CPP_INTERCEPT(float, SmartInput::CompoundAxisInput, GetValue, app::CompoundAxisInput* input){
        return isolate?0.f:next::SmartInput::CompoundAxisInput::GetValue(input);
    }
    IL2CPP_INTERCEPT(void, PlayerInput, FixedUpdate, app::PlayerInput* self){
        if(!enabled || !inWorld) return next::PlayerInput::FixedUpdate(self);
        if(review::running){
            using namespace app::classes;
            using Cmd=app::Input_Command__Enum;
            float t=U::Time::get_time();
            isolate=true;
            next::PlayerInput::FixedUpdate(self);
            isolate=false;
            auto drive=[](Cmd cmd,bool held,bool& was){
                auto* b=Core::Input::GetCommand(cmd);
                if(!b) return;
                b->fields.WasPressed=was;
                b->fields.IsPressed=held;
                b->fields.Used=false;
                was=held;
            };
            static bool jumping=false,swinging=false,healing=false;
            drive(Cmd::Jump,t<review::jumpUntil,jumping);
            drive(SpellInventory::BindingToButton(Slot::ButtonX),t<review::attackUntil,swinging);
            drive(SpellInventory::BindingToButton(Slot::ButtonY),t<review::healUntil,healing);
            return;
        }
        float now=U::Time::get_unscaledTime();
        if(open && !book()) leave_debug();
        if(open){
            auto& f=self->fields;
            auto held=[](auto* b){return b && next::SmartInput::CompoundButtonInput::GetValue(b);};
            auto axis=[](auto* b){return b?next::SmartInput::CompoundAxisInput::GetValue(b):0.f;};
            float x=axis(f.HorizontalAnalogLeft)+axis(f.HorizontalDigiPad);
            float y=axis(f.VerticalAnalogLeft)+axis(f.VerticalDigiPad);
            unsigned keys=0;
            if(held(f.MenuUp)||y>.58f||U::Input::GetKey(Key::UpArrow)) keys|=Up;
            else if(held(f.MenuDown)||y<-.58f||U::Input::GetKey(Key::DownArrow)) keys|=Down;
            if(held(f.MenuLeft)||x<-.58f||U::Input::GetKey(Key::LeftArrow)) keys|=Left;
            else if(held(f.MenuRight)||x>.58f||U::Input::GetKey(Key::RightArrow)) keys|=Right;
            if(held(f.MenuSelect)||U::Input::GetKey(Key::Return)) keys|=Accept;
            if(held(f.MenuBack)||held(f.MenuClose)||U::Input::GetKey(Key::Escape)) keys|=Back;
            if(held(f.MenuPageLeft)) keys|=Prev;
            if(held(f.MenuPageRight)) keys|=Next;
            pending|=keys&~previous;
            if(keys!=previous) repeatAt=now+.36f;
            else if(now>repeatAt){pending|=keys&(Up|Down|Left|Right);repeatAt=now+.13f;}
            previous=keys;
        }
        isolate=open || now<suppressUntil;
        next::PlayerInput::FixedUpdate(self);
        isolate=false;
    }
    void debug_action(int row,int dir){
        using namespace app::classes;
        auto* p=regen_player();
        if(!p || Grdk::Wrapper::get_InitializedOk()){feedback="Local practice only.";return;}
        auto* hp=p->fields.Mortality->fields.Health;
        auto* mp=p->fields.Energy;
        float life=SeinHealthController::get_Amount(hp),maxHp=SeinHealthController::get_MaxHealth(hp);
        float energy=SeinEnergy::get_Current(mp),maxMp=SeinEnergy::get_MaxEnergy(mp);
        if(life<=0 || maxHp<1 || maxMp<0) return;
        feedback="Updated.";
        switch(row){
            case Preset: case Restore:{
                regen.reset();queuedCast=false;
                SeinHealthController::set_Amount(hp,row==Preset?Regen::presetLife(maxHp):maxHp);
                SeinEnergy::set_Current(mp,row==Preset?Regen::presetEnergy(maxMp):maxMp);
                feedback=row==Preset?"25% health and full energy. Ready to test.":"Health and energy refilled.";
                break;
            }
            case Life: SeinHealthController::set_Amount(hp,std::clamp(life+dir*5.f,1.f,maxHp));break;
            case Energy: SeinEnergy::set_Current(mp,std::clamp(energy+dir*.5f,0.f,maxMp));break;
            case MaxLife:{
                int base=SeinHealthController::get_BaseMaxHealth(hp);
                if((dir>0 && base>=200)||(dir<0 && base<=10)){feedback="Practice limit reached.";break;}
                SeinHealthController::set_BaseMaxHealth(hp,std::clamp(base+dir*10,10,200));
                SeinHealthController::set_Amount(hp,std::min(life,SeinHealthController::get_MaxHealth(hp)));
                break;
            }
            case MaxEnergy:{
                float base=SeinEnergy::get_BaseMaxEnergy(mp);
                if((dir>0 && base>=20)||(dir<0 && base<=1)){feedback="Practice limit reached.";break;}
                SeinEnergy::set_BaseMaxEnergy(mp,std::clamp(base+dir,1.f,20.f));
                SeinEnergy::set_Current(mp,std::min(energy,SeinEnergy::get_MaxEnergy(mp)));
                break;
            }
            case Edge:{
                int i=stock?0:active.affinity=="ember"?1:active.affinity=="radiant"?2:3;
                change((i+4+dir)%4);break;
            }
            case Element:
                if(!active.equipped("regen")){feedback="Regeneration is not equipped.";break;}
                regen.reset();queuedCast=false;
                regen.kind=Regen::Element((int(regen.kind)+dir+Regen::Count)%Regen::Count);
                modloader::info("Genesis",std::string("Selected regeneration ")+regen.name());
                feedback=std::string(regen.name())+" selected. Use Regenerate or H.";break;
            case Cast:
                if(active.equipped("regen")){
                    regen.reset();queuedCast=!queuedCast;
                    feedback=queuedCast?"Cast queued. Radiant will fully charge.":"Cast cancelled.";
                }break;
            case Unlock: grantOnResume=!grantOnResume;feedback=grantOnResume?"All skills will unlock on resume.":"Unlock cancelled.";break;
            case Choose:target=1-target;break;
            case Strike:strike();break;
            case Freeze:frozen=!frozen;break;
            case Orb:toggle_orb();break;
            case Capture:toggle_capture();break;
            case Photo:screenshot();feedback="Menu screenshot requested.";break;
        }
        modloader::info("Genesis",std::format("Debug row {} HP {:.1f}/{:.1f} energy {:.1f}/{:.1f}",row,SeinHealthController::get_Amount(hp),SeinHealthController::get_MaxHealth(hp),SeinEnergy::get_Current(mp),SeinEnergy::get_MaxEnergy(mp)));
    }
    void menu_update(){
        bool toggle=U::Input::GetKeyDown_1(Key::F6)||U::Input::GetKeyDown_1(Key::JoystickButton9);
        if(!book()){
            if(open) leave_debug();
            return;
        }
        if(!open){if(toggle) enter_debug(0);return;}
        unsigned k=pending;pending=0;
        if(toggle || (k&(Back|Prev|Next))){
            leave_debug();
            if(!toggle && !(k&Back) && enteredFrom && tabs && il2cpp::unity::is_valid(tabs)){
                if((k&Next) && enteredFrom>0) next::MenuTabManager::OpenNextTab(tabs);
                if((k&Prev) && enteredFrom<0) next::MenuTabManager::OpenPreviousTab(tabs);
            }
            return;
        }
        if(k&Up) cursor=(cursor+Rows-1)%Rows;
        else if(k&Down) cursor=(cursor+1)%Rows;
        else if((k&Accept)||((k&(Left|Right)) && ((cursor>=Life&&cursor<=MaxEnergy)||cursor==Edge||cursor==Element||cursor==Choose)))
            debug_action(cursor,(k&Left)?-1:1);
    }
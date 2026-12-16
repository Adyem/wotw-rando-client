    using ScreenId=app::MenuScreenManager_Screens__Enum;
    bool at_twillen();
    void clear_shop();
    bool book(){
        if(!enabled || !inWorld) return false;
        auto* m=app::classes::Game::UI::get_Menu();
        if(at_twillen())return true;
        if(!m || !m->fields.m_isPaused) return false;
        auto s=m->fields.CurrentScreen;
        return s==ScreenId::Inventory || s==ScreenId::WorldMap || s==ScreenId::Shards || s==ScreenId::Spells;
    }
    enum Row {Preset,Life,Energy,MaxLife,MaxEnergy,Restore,GrantLight,Edge,SpikeRow,SentryRow,HammerRow,ArcRow,Element,Cast,Unlock,Choose,Strike,Freeze,Orb,Capture,Photo,TalentMode,Rows};
    genesis::LightGrant lightGrant;
    int cursor=0;
    bool tabShot=false, queuedCast=false,grantOnResume=false;
    float suppressUntil=0,repeatAt=0;
    unsigned previous=0;
    enum Button:unsigned { Up=1,Down=2,Left=4,Right=8,Accept=16,Back=32,Prev=64,Next=128,Toggle=256 };
    unsigned pending=0;
    app::MenuTabManager* tabs=nullptr;
    int enteredFrom=0;
    void enter_debug(int from){
        talentPage=false;open=true; enteredFrom=from; pending=0; previous=~0u;
        repeatAt=U::Time::get_unscaledTime()+.32f;
        feedback="Select a value or run a test.";
        modloader::info("Genesis","Debugger tab opened");
    }
    void leave_debug(){
        lightGrant.editing=false;clear_shop();talentPage=false;open=false;pending=0;
        suppressUntil=U::Time::get_unscaledTime()+.16f;
    }
    IL2CPP_INTERCEPT(void, MenuTabManager, OpenNextTab, app::MenuTabManager* self){
        if(book() && app::classes::Game::UI::get_Menu()->fields.CurrentScreen==ScreenId::Inventory){
            tabs=self; enter_debug(1);return;
        }
        next::MenuTabManager::OpenNextTab(self);
    }
    IL2CPP_INTERCEPT(void, MenuTabManager, OpenPreviousTab, app::MenuTabManager* self){
        if(!talentPage && book() && self->fields.Tabs){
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
    app::CompoundButtonInput *pageLeft=nullptr,*pageRight=nullptr;
    IL2CPP_INTERCEPT(bool, SmartInput::CompoundButtonInput, GetValue, app::CompoundButtonInput* input){
        return (!isolate || (input && (input==pageLeft || input==pageRight))) && next::SmartInput::CompoundButtonInput::GetValue(input);
    }
    IL2CPP_INTERCEPT(float, SmartInput::CompoundAxisInput, GetValue, app::CompoundAxisInput* input){
        return isolate?0.f:next::SmartInput::CompoundAxisInput::GetValue(input);
    }
    IL2CPP_INTERCEPT(void, PlayerInput, FixedUpdate, app::PlayerInput* self){
        if(!enabled || (!inWorld && !campaignOpen && U::Time::get_unscaledTime()>=suppressUntil)) return next::PlayerInput::FixedUpdate(self);
        if(review::running || (worldCheck && review::playing() && review::attackUntil>0)){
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
        if(open || campaignOpen){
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
            if(held(f.MenuPageLeft)||U::Input::GetKey(Key::Q)) keys|=Prev;
            if(held(f.MenuPageRight)||U::Input::GetKey(Key::E)) keys|=Next;
            // Keep letter bindings (especially Q and E) out of keyboard text entry.
            if(campaignOpen && seedEditor.open){
                keys=0;
                if(y>.58f||U::Input::GetKey(Key::UpArrow))keys|=Up;
                if(y<-.58f||U::Input::GetKey(Key::DownArrow))keys|=Down;
                if(x<-.58f||U::Input::GetKey(Key::LeftArrow))keys|=Left;
                if(x>.58f||U::Input::GetKey(Key::RightArrow))keys|=Right;
                if(U::Input::GetKey(Key::JoystickButton0))keys|=Accept;
                if(U::Input::GetKey(Key::JoystickButton1)||U::Input::GetKey(Key::Escape))keys|=Back;
                if(U::Input::GetKey(Key::JoystickButton4)||U::Input::GetKey(Key::Backspace))keys|=Prev;
                if(U::Input::GetKey(Key::JoystickButton5)||U::Input::GetKey(Key::Return))keys|=Next;
            }
            pending|=keys&~previous;
            if(keys!=previous) repeatAt=now+.36f;
            else if(now>repeatAt){pending|=keys&(Up|Down|Left|Right);repeatAt=now+.13f;}
            previous=keys;
        }
        // Keep native tab navigation alive while blocking shard selection underneath.
        if(open && talentPage && !campaignOpen){
            pageLeft=self->fields.MenuPageLeft;
            pageRight=self->fields.MenuPageRight;
        }
        isolate=campaignOpen || open || now<suppressUntil;
        next::PlayerInput::FixedUpdate(self);
        pageLeft=pageRight=nullptr;
        isolate=false;
    }
    #include "Campaign.inl"
    #include "Shop.inl"
    void clear_shop(){shopPage=shopConfirm=false;}
    bool add_debug_light(const genesis::LightGrant& grant){
        using namespace app::classes;
        auto* inv=currency_inventory();
        if(!inv || Grdk::Wrapper::get_InitializedOk()){feedback="Local practice only.";return false;}
        int balance=inv->fields.m_experience;
        if(!grant.canAdd(balance)){
            feedback=grant.amount()?"Spirit Light limit reached.":"Choose an amount above zero.";
            return false;
        }
        inv->fields.m_experience=balance+grant.amount();
        Moon::uberSerializationWisp::PlayerUberStateInventory::RunSetDirtyCallback(inv);
        feedback=std::format("Added {} Spirit Light. Balance  {}",grant.amount(),light_balance());
        return true;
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
            case Edge: case SpikeRow: case SentryRow: case HammerRow: case ArcRow:{
                if(!forge.enabled){feedback="Elemental weapons are off for this save.";return;}
                auto w=Weapon(row-Edge);
                int count=genesis::variants(int(w))+1;
                int nextIndex=(arsenal.slot[int(w)]+count+dir)%count;
                if(w==Weapon::Edge) change(nextIndex);
                else arsenal.select(w,nextIndex);
                feedback=arsenal.get(w).detail;
                break;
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
            case TalentMode:{
                talents.enabled=!talents.enabled;
                if(!save_talents()){talents.enabled=!talents.enabled;feedback="Save the local game first.";break;}
                feedback=talents.enabled?"Open Shards to spend talent points.":"Classic shards restored.";
                break;
            }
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
        bool store=at_twillen();
        bool inventory=app::classes::Game::UI::get_Menu()->fields.CurrentScreen==ScreenId::Inventory;
        bool forgeKey=U::Input::GetKeyDown_1(Key::F7)||U::Input::GetKeyDown_1(Key::JoystickButton8);
        if(shopPage){shop_update();return;}
        if(store && talents.enabled && !worldClient){enter_shop(true);return;}
        if((store || inventory) && (forge.enabled || (store && talents.enabled)) && forgeKey && !open){enter_shop(store);return;}
        if(store)return;
        bool onShards=talents.enabled && app::classes::Game::UI::get_Menu()->fields.CurrentScreen==ScreenId::Shards;
        if(!open && onShards && !toggle){
            enter_debug(0);talentPage=true;branchFocus=treeSelector.top=false;feedback.clear();return;
        }
        if(!open){if(toggle) enter_debug(0);return;}
        if(talentPage){
            if(!onShards){leave_debug();return;}
            if(toggle){enter_debug(0);return;}
            unsigned keys=pending;pending=0;
            if(keys&Back){
                leave_debug();
                auto* menu=app::classes::Game::UI::get_Menu();
                app::classes::MenuScreenManager::HideMenuScreen(menu,false,true);
                return;
            }
            if(U::Input::GetKeyDown_1(Key::JoystickButton3)||U::Input::GetKeyDown_1(Key::Tab)){
                auto old=talents;
                if(U::Time::get_time()<combatUntil)feedback="Finish combat to switch builds.";
                else if(!talents.nextBuild())feedback="Complete a shrine to unlock a build.";
                else if(!save_talents()){talents=old;feedback="Unable to save build.";}
                else feedback=std::format("Using build {}.",talents.profile+1);
                return;
            }
            if(keys&(Prev|Next))return;
            if(branchFocus){
                if(keys&(Left|Right)){
                    talentTree=treeSelector.move(talentTree,(keys&Left)?-1:1);
                    talentNode=0;
                }
                if(keys&Up)treeSelector.top=true;
                if(keys&(Accept|Down)){
                    branchFocus=treeSelector.top && talentTree!=7;
                    treeSelector.top=false;talentNode=0;feedback.clear();
                }
                return;
            }
            if(keys&(Up|Down|Left|Right))feedback.clear();
            int y=talentNode/4,x=talentNode%4;
            if((keys&Up) && y==0){branchFocus=true;treeSelector.top=talentTree==7;feedback.clear();return;}
            if(talentTree!=7){
                if(keys&Up)y=(y+3)%4;
                if(keys&Down)y=(y+1)%4;
            }
            int cols=y==3?3:4;
            if(keys&Left)x=(x+cols-1)%cols;
            if(keys&Right)x=(x+1)%cols;
            talentNode=y*4+std::min(x,cols-1);
            if(keys&Accept){
                auto old=talents;
                if(!talents.toggle(talentTree,talentNode))feedback=talents.hint(talentTree,talentNode);
                else if(!save_talents()){talents=old;feedback="Could not save this allocation.";}
                else feedback="Allocation saved.";
            }
            return;
        }
        unsigned k=pending;pending=0;
        if(lightGrant.editing && !toggle && !(k&(Prev|Next))){
            if(k&Back){lightGrant.editing=false;feedback="Grant cancelled.";}
            else if(k&(Left|Right))lightGrant.move(k&Left?-1:1);
            else if(k&(Up|Down))lightGrant.change(k&Up?1:-1);
            else if((k&Accept) && add_debug_light(lightGrant))lightGrant.editing=false;
            return;
        }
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
        else if(cursor==GrantLight){
            if(k&(Left|Right)){lightGrant.move(k&Left?-1:1);feedback.clear();}
            else if(k&Accept){
                if(lightGrant.isCustom()){lightGrant.editing=true;feedback="Choose the amount to add.";}
                else add_debug_light(lightGrant);
            }
        }
        else if((k&Accept)||((k&(Left|Right)) && ((cursor>=Life&&cursor<=MaxEnergy)||(cursor>=Edge&&cursor<=Element)||cursor==Choose)))
            debug_action(cursor,(k&Left)?-1:1);
    }
    void check_store(){
        static int step=0;
        static float due=0;
        static int before=0;
        auto now=U::Time::get_unscaledTime();
        if(now<due || step==4)return;
        auto* menu=app::classes::Game::UI::get_Menu();
        if(step==0 && talentPage){
            due=now+.9f;step=1;return;
        }
        if(step==1){
            auto* inv=currency_inventory();
            if(!inv)return;
            // Exercise the same wallet path as the debugger in the disposable shop test.
            before=light_balance();
            if(!add_debug_light(genesis::LightGrant{}) || light_balance()!=before+1000){
                std::ofstream(modloader::base_path()/"shop-result.txt")<<"grant failed";step=4;return;
            }
            before=light_balance();
            leave_debug();
            app::classes::MenuScreenManager::ChangeScreen(menu,ScreenId::ShardsShop);
            step=2;due=now+.9f;return;
        }
        if(step==2 && shopPage && merchant){
            shop_action();shop_action();screenshot();
            due=now+.8f;step=3;return;
        }
        if(step==3 && shopPage && merchant){
            shopTab=1;shopRow=1;shop_action();shop_action();screenshot();
            bool ok=talents.upgrades==1 && talents.budget()==5 && talents.unspent()==3 && forge.unlocked(0,1) && arsenal.slot[0]==1 &&
                light_balance()==before-Forge::lesson(0)-Forge::price(1);
            modloader::info("Genesis",std::format("shop {} balance {} lessons {} mask {} {}",ok,light_balance(),talents.upgrades,forge.owned,feedback));
            std::ofstream(modloader::base_path()/"shop-result.txt")<<(ok?"pass":"fail");
            step=4;
        }
    }

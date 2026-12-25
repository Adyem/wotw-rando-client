    using ScreenId=app::MenuScreenManager_Screens__Enum;
    bool at_twillen();
    void clear_shop();
    void enter_affinities(int from);
    void enter_wheel(int from);
    extern bool wheelPage;
    genesis::WheelPicker picker;
    bool book(){
        if(!enabled || !inWorld) return false;
        auto* m=app::classes::Game::UI::get_Menu();
        if(at_twillen())return true;
        if(!m || !m->fields.m_isPaused) return false;
        auto s=m->fields.CurrentScreen;
        return s==ScreenId::Inventory || s==ScreenId::WorldMap || s==ScreenId::Shards || s==ScreenId::Spells;
    }
    enum Row {Preset,Life,Energy,MaxLife,MaxEnergy,Restore,GrantLight,Edge,SpikeRow,SentryRow,HammerRow,ArcRow,BurstRow,StarRow,BlazeRow,Element,Cast,Unlock,PracticeEnemy,Choose,Strike,Freeze,Orb,Capture,Photo,TalentMode,SkullRow,StoryTorch,ShieldRow,Rows};
    int debugSkull=-1;
    genesis::LightGrant lightGrant;
    int cursor=0;
    bool tabShot=false, storyTorchQueued=false,queuedCast=false,grantOnResume=false;
    float suppressUntil=0,repeatAt=0;
    unsigned previous=0;
    enum Button:unsigned { Up=1,Down=2,Left=4,Right=8,Accept=16,Back=32,Prev=64,Next=128,Toggle=256 };
    unsigned pending=0;
    void skull_pointer(int& row,const Skull& mods,float now){
        // Use the same centered 1030 x 680 canvas in setup and the debugger.
        static int heldRow=-1;
        static float due=0;
        static unsigned heldArrow=0;
        bool click=U::Input::GetMouseButton(0);
        float scroll=U::Input::get_mouseScrollDelta().y;
        if(!click){heldRow=-1;heldArrow=0;}
        if(!click && !scroll)return;
        float w=float(U::Screen::get_width()),h=float(U::Screen::get_height());
        float scale=std::min(w/1030.f,h/680.f);
        if(scale<=0)return;
        auto point=U::Input::get_mousePosition();
        float x=(point.x-w*.5f)/scale+515.f,y=(h*.5f-point.y)/scale+340.f;
        int i=Skull::pointerRow(x,y);
        if(click){
            // Mouse 1 may also be bound to the game's menu confirm action.
            if(U::Input::GetMouseButtonDown(0)){
                heldRow=i;heldArrow=0;
                if(i>=0){
                    row=i;
                    int dir=mods.pointerDirection(i,x);
                    heldArrow=dir<0?Left:dir>0?Right:Accept;
                    pending|=heldArrow;
                    due=now+.36f;
                }
            }
            if(i>=0 && i==row && i==heldRow && now>=due){
                int dir=mods.pointerDirection(i,x);
                if((heldArrow==Left && dir<0) || (heldArrow==Right && dir>0)){
                    pending|=heldArrow;due=now+.13f;
                }
            }
        }else if(i>=0 && Skull::adjustable(i) && mods.has(Skull::Id(i))){
            row=i;pending|=scroll>0?Right:Left;
        }
    }
    enum class Cue { Navigate,Confirm,Cancel,Invalid,Increase,Decrease,Equip,Remove };
    void menu_sound(Cue cue){
        using namespace app::classes;
        app::UISoundSettingsAsset* sounds=nullptr;
        if(campaignOpen){
            auto* title=types::TitleScreenManager::get_class()->static_fields->s_instance;
            if(title && il2cpp::unity::is_valid(title))sounds=title->fields.UiSoundSettingsAsset;
        }else{
            auto* menu=Game::UI::get_Menu();
            if(menu && il2cpp::unity::is_valid(menu))sounds=menu->fields.Sounds;
        }
        if(!sounds || !il2cpp::unity::is_valid(sounds))return;
        auto& f=sounds->fields;
        auto* event=f.Navigate;
        switch(cue){
            case Cue::Navigate:break;
            case Cue::Confirm:event=f.ConfirmItem;break;
            case Cue::Cancel:event=f.CancelItem;break;
            case Cue::Invalid:event=f.InvalidItem;break;
            case Cue::Increase:event=f.Increment;break;
            case Cue::Decrease:event=f.Decrement;break;
            case Cue::Equip:event=f.SpiritShardEquipped;break;
            case Cue::Remove:event=f.SpiritShardUnequipped;break;
        }
        if(!event)event=f.Navigate;
        if(event)UISoundSettingsAsset::PlaySoundEvent(sounds,event);
    }
    void sound_input(unsigned keys,bool adjust=false){
        if(keys&Back)menu_sound(Cue::Cancel);
        else if(keys&Accept)menu_sound(Cue::Confirm);
        else if(adjust && (keys&(Left|Right)))menu_sound(keys&Left?Cue::Decrease:Cue::Increase);
        else if(keys&(Up|Down|Left|Right|Prev|Next))menu_sound(Cue::Navigate);
    }
    using genesis::BookTab;
    int enteredFrom=0;
    void enter_debug(int from){
        debugSkull=-1;
        talentPage=false;open=true; enteredFrom=from; pending=0; previous=~0u;
        repeatAt=U::Time::get_unscaledTime()+.32f;
        feedback="Select a value or run a test.";
        modloader::info("Genesis","Debugger tab opened");
    }
    void leave_debug(){
        debugSkull=-1;
        wheelPage=false;lightGrant.editing=false;clear_shop();talentPage=false;open=false;pending=0;
        suppressUntil=U::Time::get_unscaledTime()+.16f;
    }
    // The randomizer can step between native screens without calling OpenNextTab.
    // Capture only the two edges where Genesis inserts pages, once per press.
    bool bumperHeld=false;
    void return_to_book(ScreenId page){
        leave_debug();
        auto* menu=app::classes::Game::UI::get_Menu();
        if(menu && menu->fields.CurrentScreen!=page)app::classes::MenuScreenManager::ChangeScreen(menu,page);
    }
    void cycle_page(BookTab page,bool right){
        auto next=genesis::adjacentTab(page,right,forge.enabled || talents.enabled);
        if(page==BookTab::Inventory || page==BookTab::Map)enteredFrom=right?1:-1;
        wheelPage=false;
        if(page==BookTab::Affinities)clear_shop();
        lightGrant.editing=false;
        switch(next){
            case BookTab::Wheel:enter_wheel(enteredFrom);break;
            case BookTab::Affinities:enter_affinities(enteredFrom);break;
            case BookTab::Debug:enter_debug(enteredFrom);break;
            case BookTab::Inventory:return_to_book(ScreenId::Inventory);break;
            case BookTab::Map:return_to_book(ScreenId::WorldMap);break;
            default:break;
        }
    }
    IL2CPP_INTERCEPT(void, MenuTabManager, OpenNextTab, app::MenuTabManager* self){
        if(open && !talentPage)return;
        if(book() && app::classes::Game::UI::get_Menu()->fields.CurrentScreen==ScreenId::Inventory){
            menu_sound(Cue::Navigate);
            cycle_page(BookTab::Inventory,true);
            return;
        }
        next::MenuTabManager::OpenNextTab(self);
    }
    IL2CPP_INTERCEPT(void, MenuTabManager, OpenPreviousTab, app::MenuTabManager* self){
        if(open && !talentPage)return;
        if(book() && self->fields.Tabs){
            auto i=app::classes::MenuTabManager::GetPreviousPageIndex(self);
            auto& list=self->fields.Tabs->fields;
            if(i>=0 && i<list._size && list._items && list._items->vector[i] &&
                list._items->vector[i]->fields.Screen==ScreenId::Inventory){
                menu_sound(Cue::Navigate);
                cycle_page(BookTab::Map,false);return;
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
            if(review::wheelCheck || review::shieldCheck){static bool heldWheel=false;drive(Cmd::OpenWeaponWheel,review::wheelHeld,heldWheel);}
            drive(Cmd::Jump,t<review::jumpUntil,jumping);
            drive(SpellInventory::BindingToButton(Slot::ButtonX),t<review::attackUntil,swinging);
            drive(SpellInventory::BindingToButton(Slot::ButtonY),t<review::healUntil,healing);
            if(review::encounterCheck){
                static bool interacting=false;
                drive(Cmd::Interact,t<review::interactUntil,interacting);
            }
            return;
        }
        float now=U::Time::get_unscaledTime();
        if(open && !book()) leave_debug();
        auto& f=self->fields;
        auto held=[](auto* b){return b && next::SmartInput::CompoundButtonInput::GetValue(b);};
        const bool leftPage=held(f.MenuPageLeft)||U::Input::GetKey(Key::Q)||U::Input::GetKey(Key::JoystickButton4);
        const bool rightPage=held(f.MenuPageRight)||U::Input::GetKey(Key::E)||U::Input::GetKey(Key::JoystickButton5);
        const bool fresh=!bumperHeld && leftPage!=rightPage;
        bumperHeld=leftPage || rightPage;
        if(fresh && !open && !campaignOpen && now>=suppressUntil && book() && !at_twillen()){
            auto screen=app::classes::Game::UI::get_Menu()->fields.CurrentScreen;
            if(rightPage && screen==ScreenId::Inventory){menu_sound(Cue::Navigate);cycle_page(BookTab::Inventory,true);}
            else if(leftPage && screen==ScreenId::WorldMap){menu_sound(Cue::Navigate);cycle_page(BookTab::Map,false);}
        }
        if(open || campaignOpen){
            auto axis=[](auto* b){return b?next::SmartInput::CompoundAxisInput::GetValue(b):0.f;};
            float sx=axis(f.HorizontalAnalogLeft),sy=axis(f.VerticalAnalogLeft);
            float x=sx+axis(f.HorizontalDigiPad),y=sy+axis(f.VerticalDigiPad);
            unsigned keys=0;
            if(held(f.MenuUp)||y>.58f||U::Input::GetKey(Key::UpArrow)) keys|=Up;
            else if(held(f.MenuDown)||y<-.58f||U::Input::GetKey(Key::DownArrow)) keys|=Down;
            if(held(f.MenuLeft)||x<-.58f||U::Input::GetKey(Key::LeftArrow)) keys|=Left;
            else if(held(f.MenuRight)||x>.58f||U::Input::GetKey(Key::RightArrow)) keys|=Right;
            if(wheelPage && open && !campaignOpen){
                if(picker.aim(forge.wheel,sx,sy)){feedback.clear();menu_sound(Cue::Navigate);}
                if(picker.placing || picker.waitForCenter){
                    // Ignore menu button repeats generated by the analog stick.
                    keys=0;
                    float dx=axis(f.HorizontalDigiPad),dy=axis(f.VerticalDigiPad);
                    if(dx<-.58f || U::Input::GetKey(Key::LeftArrow))keys|=Left;
                    else if(dx>.58f || U::Input::GetKey(Key::RightArrow))keys|=Right;
                    else if(dy>.58f || U::Input::GetKey(Key::UpArrow))keys|=Up;
                    else if(dy<-.58f || U::Input::GetKey(Key::DownArrow))keys|=Down;
                }
                if(U::Input::GetKey(Key::U))keys|=Accept;
            }
            if(held(f.MenuSelect)||U::Input::GetKey(Key::Return)) keys|=Accept;
            if(held(f.MenuBack)||held(f.MenuClose)||U::Input::GetKey(Key::Escape)) keys|=Back;
            if(leftPage)keys|=Prev;
            if(rightPage)keys|=Next;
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
            if(campaignOpen?campaign.skullCursor>=0:debugSkull>=0){
                if(U::Input::GetKey(Key::Space))keys|=Accept;
                if(U::Input::GetMouseButton(0))keys&=~Accept;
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
    #include "SetupPanel.inl"
    #include "Campaign.inl"
    #include "WheelRuntime.inl"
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
    bool combat_restricted(int row){
        return combat.locked() && ((row>=Edge && row<=Element) || row==TalentMode || row==Unlock || row==StoryTorch || row==ShieldRow);
    }
    void debug_action(int row,int dir,bool confirm=false){
        if(combat_restricted(row)){feedback=combatMessage;return;}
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
                regen.reset();reset_regen_input();queuedCast=false;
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
            case Edge: case SpikeRow: case SentryRow: case HammerRow: case ArcRow: case BurstRow: case StarRow: case BlazeRow:{
                if(!forge.enabled){feedback="Elemental weapons are off for this save.";return;}
                auto w=Weapon(row-Edge);
                int count=genesis::debugVariants+1;
                int nextIndex=(arsenal.slot[int(w)]+count+dir)%count;
                if(w==Weapon::Edge) change(nextIndex);
                else arsenal.selectDebug(w,nextIndex);
                feedback=arsenal.get(w).detail;
                break;
            }
            case Element:
                if(!active.equipped("regen")){feedback="Regeneration is not equipped.";break;}
                regen.reset();reset_regen_input();queuedCast=false;
                regen.kind=Regen::Element((int(regen.kind)+dir+Regen::Count)%Regen::Count);
                modloader::info("Genesis",std::string("Selected regeneration ")+regen.name());
                feedback=std::string(regen.name())+" selected. Use Regenerate or H.";break;
            case Cast:
                if(hollow()){feedback="Hollow disables Regenerate.";break;}
                if(active.equipped("regen")){
                    regen.reset();reset_regen_input();queuedCast=!queuedCast;
                    feedback=queuedCast?"Cast queued. Radiant will fully charge.":"Cast cancelled.";
                }break;
            case ShieldRow:{
                if(!forge.enabled){feedback="Elemental abilities are off.";break;}
                if(confirm){testBarrier=true;feedback="Test Shield on resume.";break;}
                arsenal.selectDebug(Weapon::Shield,(arsenal.slot[int(Weapon::Shield)]+7+dir)%7);
                feedback="A to test on resume. This does not unlock Shield.";break;
            }
            case StoryTorch: storyTorchQueued=!storyTorchQueued;feedback=storyTorchQueued?"Toggle original Torch on resume.":"Toggle cancelled.";break;
            case Unlock: grantOnResume=!grantOnResume;feedback=grantOnResume?"All skills will unlock on resume.":"Unlock cancelled.";break;
            case PracticeEnemy:
                if(trainingEnemy.get() || trainingEnemy.queued){trainingEnemy.dismiss();feedback="Practice enemy removed.";}
                else{trainingEnemy.queued=true;feedback="Practice enemy queued. Close the menu.";}
                break;
            case Choose:target=1-target;break;
            case Strike:strike();break;
            case Freeze:frozen=!frozen;break;
            case Orb:toggle_orb();break;
            case Capture:toggle_capture();break;
            case SkullRow:debugSkull=0;feedback.clear();break;
            case TalentMode:{
                if(worldClient || forge.randomized){feedback="Talent mode is fixed by this seed.";break;}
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
        if(wheelPage){wheel_update();return;}
        if(shopPage){shop_update();return;}
        if(store && talents.enabled && !worldClient){enter_shop(true);return;}
        if(inventory && (forge.enabled || talents.enabled) && forgeKey && !open){enter_affinities(1);return;}
        if(store && (forge.enabled || talents.enabled) && forgeKey && !open){enter_shop(true);return;}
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
            if(keys&(Prev|Next))return;
            if(branchFocus || !(keys&Accept))sound_input(keys);
            if(branchFocus){
                if(keys&(Left|Right)){
                    talentTree=treeSelector.move(talentTree,(keys&Left)?-1:1);
                    talentNode=genesis::firstNode(talentTree);
                }
                if(keys&Up)treeSelector.top=true;
                if(keys&(Accept|Down)){
                    branchFocus=treeSelector.top && talentTree!=7;
                    treeSelector.top=false;talentNode=genesis::firstNode(talentTree);feedback.clear();
                }
                return;
            }
            if(keys&(Up|Down|Left|Right))feedback.clear();
            int first=genesis::firstNode(talentTree)/4;
            int y=talentNode/4-first,x=talentNode%4;
            if((keys&Up) && y==0){branchFocus=true;treeSelector.top=talentTree==7;feedback.clear();return;}
            const int rows=talentTree==7?2:4-first;
            if(keys&Up)y=(y+rows-1)%rows;
            if(keys&Down)y=(y+1)%rows;
            y+=first;
            int cols=y==3?3:4;
            if(keys&Left)x=(x+cols-1)%cols;
            if(keys&Right)x=(x+1)%cols;
            talentNode=y*4+std::min(x,cols-1);
            if(keys&Accept){
                if(combat.locked()){feedback=combatMessage;menu_sound(Cue::Invalid);return;}
                using Edit=genesis::Talents::Edit;
                auto result=talents.editChoice(talentTree,talentNode,light_balance(),
                    [](int fee){return fee?buy(fee,true):save_talents();});
                switch(result){
                    case Edit::Denied:feedback=talents.hint(talentTree,talentNode);break;
                    case Edit::Insufficient:feedback="Need 50 Spirit Light to refund.";break;
                    case Edit::Failed:feedback=talents.has(talentTree,talentNode)?"Refund failed. No Spirit Light spent.":"Unable to save allocation.";break;
                    case Edit::Learned:feedback="Allocation saved.";break;
                    case Edit::Refunded:feedback="Point returned. Paid 50 Spirit Light.";break;
                }
                menu_sound(result==Edit::Learned?Cue::Equip:result==Edit::Refunded?Cue::Remove:Cue::Invalid);
            }
            return;
        }
        unsigned k=pending;pending=0;
        if(debugSkull<0 && combat_restricted(cursor) && (k&(Accept|Left|Right)))menu_sound(Cue::Invalid);
        else if(!(k&Next) || enteredFrom<=0)sound_input(k,true);
        if(debugSkull>=0 && !toggle && !(k&(Prev|Next))){
            if(k&Back){debugSkull=-1;feedback.clear();}
            else if(k&(Up|Down)){
                debugSkull=Skull::move(debugSkull,k&Down?1:-1);
                feedback.clear();
            }else if(k&(Accept|Left|Right)){
                auto before=talents.skulls;
                if(k&Accept)talents.skulls.toggle(debugSkull);
                else if(!talents.skulls.adjust(debugSkull,k&Left?-1:1))return;
                if(!save_talents()){
                    talents.skulls=before;
                    feedback="Could not save. No change made.";
                }else{
                    feedback="Skulls saved for this world.";
                    lastElement.clear();
                    if(!talents.skulls.has(Skull::Volatile))explosions.clear();
                    if(debugSkull==Skull::Titan || debugSkull==Skull::Colossus)feedback="Health changes apply to new spawns.";
                    if(talents.skulls.has(genesis::Skulls::Hollow)){
                        regen.reset();reset_regen_input();queuedCast=false;
                    }
                }
            }
            return;
        }
        debugSkull=-1;
        if(lightGrant.editing && !toggle && !(k&(Prev|Next))){
            if(k&Back){lightGrant.editing=false;feedback="Grant cancelled.";}
            else if(k&(Left|Right))lightGrant.move(k&Left?-1:1);
            else if(k&(Up|Down))lightGrant.change(k&Up?1:-1);
            else if((k&Accept) && add_debug_light(lightGrant))lightGrant.editing=false;
            return;
        }
        if(toggle || (k&Back)){leave_debug();return;}
        if(k&(Prev|Next)){cycle_page(BookTab::Debug,bool(k&Next));return;}
        if(k&Up) cursor=(cursor+Rows-1)%Rows;
        else if(k&Down) cursor=(cursor+1)%Rows;
        else if(cursor==GrantLight){
            if(k&(Left|Right)){lightGrant.move(k&Left?-1:1);feedback.clear();}
            else if(k&Accept){
                if(lightGrant.isCustom()){lightGrant.editing=true;feedback="Choose the amount to add.";}
                else add_debug_light(lightGrant);
            }
        }
        else if((k&Accept)||((k&(Left|Right)) && ((cursor>=Life&&cursor<=MaxEnergy)||(cursor>=Edge&&cursor<=Element)||cursor==Choose||cursor==ShieldRow)))
            debug_action(cursor,(k&Left)?-1:1,(k&Accept)!=0);
    }
    // Continue the disposable allocation run with weapon affinities disabled.
    // The branch selector remembers Launch from the preceding navigation pass.
    void check_mastery(float now){
        using namespace app::classes;
        static unsigned step=0;
        static float due=0;
        if(now<due)return;
        const auto result=modloader::base_path()/"allocation-result.txt";
        const auto fail=[&]{std::ofstream(result)<<std::format("mastery step {}",step);};
        if(std::filesystem::exists(result))return;
        auto capture=[](const char* name){
            U::ScreenCapture::CaptureScreenshot_1(il2cpp::string_new((modloader::base_path()/name).wstring()));
        };
        auto* menu=Game::UI::get_Menu();
        if(step==0){
            forge.enabled=false;
            change(0);
            if(!save_talents()){fail();return;}
        }
        constexpr unsigned path[]={Up,Up,Right,Right,Down,Down,Accept,Down,Left,Accept,Down,Right,Accept};
        if(step<std::size(path)){
            if(!open || !talentPage || forge.enabled){fail();return;}
            if(step==9){
                if(talentTree!=6 || talentNode!=7 || talents.spent(6)!=1){fail();return;}
                capture("Tailwind.png");
            }
            pending=path[step];
        }else if(step==std::size(path)){
            if(talentTree!=6 || talentNode!=8 || !talents.has(6,7) || !talents.has(6,8) ||
               talents.unspent()!=0 || talents.choice(6,7)!=genesis::Talents::Choice::Dependent){fail();return;}
            capture("Mastery.png");
        }else if(step==std::size(path)+1){
            leave_debug();
            MenuScreenManager::ChangeScreen(menu,ScreenId::Inventory);
        }else if(step==std::size(path)+2){
            if(menu->fields.CurrentScreen!=ScreenId::Inventory)return;
            auto* managers=U::Object::FindObjectsOfType_1(il2cpp::get_runtime_type(types::MenuTabManager::get_class()));
            if(!managers || !managers->max_length)return;
            MenuTabManager::OpenNextTab(reinterpret_cast<app::MenuTabManager*>(managers->vector[0]));
            if(!wheelPage){fail();return;}
            pending=Next;wheel_update();
        }else{
            if(!open || !shopPage || merchant || shopTab!=recoveryTab || forge.enabled){fail();return;}
            if(step==std::size(path)+3)pending=Down;
            else if(step==std::size(path)+4)pending=Right;
            else if(step==std::size(path)+5)pending=Accept;
            else{
                if(regen.kind!=Regen::Base || forge.recovery!=regen.kind || talents.unspent()!=0){fail();return;}
                capture("UtilityOnly.png");
                std::ofstream(result)<<"pass";
                return;
            }
        }
        ++step;due=now+.34f;
    }
    void check_store(){
        static int step=0;
        static float due=0;
        static int before=0;
        auto now=U::Time::get_unscaledTime();
        if(now<due || step==4)return;
        auto* menu=app::classes::Game::UI::get_Menu();
        if(step==0 && talentPage){
            static int trial=0,points=0;
            if(trial==0){
                points=talents.unspent();combat.engage();pending=Accept;
                ++trial;due=now+.4f;return;
            }
            if(trial==1){
                if(!combat.locked() || points!=talents.unspent() || feedback!=combatMessage){
                    std::ofstream(modloader::base_path()/"shop-result.txt")<<"combat talent lock failed";step=4;return;
                }
                U::ScreenCapture::CaptureScreenshot_1(il2cpp::string_new((modloader::base_path()/"CombatTalents.png").wstring()));
                ++trial;due=now+.4f;return;
            }
            combat={};feedback.clear();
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
            if(!ok){std::ofstream(modloader::base_path()/"shop-result.txt")<<"purchase failed";step=4;return;}
            before=light_balance();step=21;due=now+.8f;return;
        }
        if(step>=21){
            auto fail=[&](const char* reason){
                std::ofstream(modloader::base_path()/"shop-result.txt")<<reason;step=4;
            };
            if(!shopPage || !merchant || !at_twillen()){fail("lost merchant");return;}
            auto capture=[](const char* name){
                U::ScreenCapture::CaptureScreenshot_1(il2cpp::string_new((modloader::base_path()/name).wstring()));
            };
            if(step==21){
                shopTab=0;shopRow=0;shop_action();shop_action();
                if(shopConfirm || feedback!="Already learned." || light_balance()!=before){fail("duplicate lesson");return;}
                shopTab=1;shopRow=5;
                for(int ore=1;ore<=7;++ore)talents.discoveries.insert(std::format("practice-ore-{}",ore));
                shop_action();
                if(shopConfirm || feedback!="Find more Gorlek Ore first." || forge.unlocked(0,5) ||
                   light_balance()!=before){fail("ore gate");return;}
                capture("OreGate.png");
            }else if(step==22){
                talents.discoveries.insert("practice-ore-8");
                shop_action();
                if(!shopConfirm || forge.unlocked(0,5) || light_balance()!=before){fail("preview charged");return;}
                capture("TempestPreview.png");
            }else if(step==23){
                pending=Back;shop_update();
                if(shopConfirm || !shopPage || forge.unlocked(0,5) || light_balance()!=before){fail("cancel charged");return;}
                shop_action();shop_action();
                if(forge.owned!=(Forge::bit(0,1)|Forge::bit(0,5)) || arsenal.slot[0]!=5 ||
                   light_balance()!=before-550){fail("out-of-order purchase");return;}
                before=light_balance();
                capture("TempestBought.png");
            }else if(step==24){
                // Force the normal progress loader to recover the paid unlocks from disk.
                const auto file=talentFile;
                load_talents(false);
                load_talents(true);
                if(file.empty() || talentFile!=file || !talents.enabled || talents.upgrades!=1 ||
                   !talents.has(0,4) || talents.unspent()!=3 || talents.discoveries.size()!=8 ||
                   forge.owned!=(Forge::bit(0,1)|Forge::bit(0,5)) || forge.equipped[0]!=5 ||
                   light_balance()!=before){fail("shop progress reload");return;}
            }else if(step==25 || step==26){
                auto* player=regen_player();
                if(!player || !player->fields.PlayerAbilities){fail("missing buyer");return;}
                const bool star=step==25;
                if(star){
                    if(!add_debug_light(genesis::LightGrant{}) || light_balance()!=before+1000){fail("variant funds");return;}
                    before=light_balance();
                }
                auto ability=star?app::AbilityType__Enum::ChakramSpell:app::AbilityType__Enum::Blaze;
                app::classes::PlayerAbilities::SetAbility(player->fields.PlayerAbilities,ability,true);
                int w=int(star?Weapon::Star:Weapon::Blaze);
                shopTab=w+1;shopRow=star?3:4;
                shop_action();
                if(!shopConfirm || light_balance()!=before){fail("variant preview");return;}
                shop_action();
                if(!forge.unlocked(w,shopRow) || arsenal.slot[w]!=shopRow ||
                   light_balance()!=before-Forge::price(shopRow)){fail("variant purchase");return;}
                before=light_balance();
                capture(star?"VoltBought.png":"EclipseBought.png");
            }else{
                load_talents(false);load_talents(true);
                if(forge.equipped[6]!=3 || forge.equipped[7]!=4 || !forge.unlocked(6,3) ||
                   !forge.unlocked(7,4) || light_balance()!=before){fail("variant reload");return;}
                shopTab=1;shopRow=1;shop_action();
                if(shopConfirm || arsenal.slot[0]!=1 || light_balance()!=before){fail("free re-equip");return;}
                step=5;due=now+.5f;return;
            }
            ++step;due=now+.6f;return;
        }
        if(step==5){
            // Reproduce finding a shuffled affinity before its base skill in this disposable copy.
            auto* p=regen_player();
            if(!p || !p->fields.PlayerAbilities)return;
            app::classes::PlayerAbilities::SetAbility(p->fields.PlayerAbilities,app::AbilityType__Enum::SpiritSpearSpell,false);
            forge.grant(int(Weapon::Spike),2);
            leave_debug();
            app::classes::MenuScreenManager::ChangeScreen(menu,ScreenId::Inventory);
            step=6;due=now+.85f;return;
        }
        if(step==6 && menu->fields.CurrentScreen==ScreenId::Inventory){
            auto* managers=U::Object::FindObjectsOfType_1(il2cpp::get_runtime_type(app::classes::types::MenuTabManager::get_class()));
            if(!managers || !managers->max_length)return;
            app::classes::MenuTabManager::OpenNextTab(reinterpret_cast<app::MenuTabManager*>(managers->vector[0]));
            if(!wheelPage){std::ofstream(modloader::base_path()/"shop-result.txt")<<"wheel tab missing";step=4;return;}
            pending=Next;wheel_update();
            step=7;due=now+.5f;return;
        }
        if(step>=7){
            bool grid=open && shopPage && !merchant;
            bool ok=light_balance()==before;
            unsigned button=0;
            switch(step){
                case 7:
                    ok&=grid && shopTab==1 && shopRow==1;
                    U::ScreenCapture::CaptureScreenshot_1(il2cpp::string_new((modloader::base_path()/"Affinities.png").wstring()));
                    button=Right;break;
                case 8:ok&=grid && shopRow==2 && arsenal.slot[0]==1;button=Accept;break;
                case 9:ok&=grid && !forge.unlocked(0,2) && arsenal.slot[0]==1;button=Down;break;
                case 10:ok&=grid && shopTab!=2 && forge.unlocked(1,2) && !affinity_visible(1);
                    button=Up;break;
                case 11:
                    ok&=grid && shopTab==1 && !owns_weapon(1) && arsenal.slot[1]==0 && forge.equipped[1]==0;
                    U::ScreenCapture::CaptureScreenshot_1(il2cpp::string_new((modloader::base_path()/"LockedWeapon.png").wstring()));
                    button=Left;++step;break;
                case 13:ok&=grid && shopRow==1;button=Left;break;
                case 14:{
                    static int trial=0;
                    ok&=grid && shopRow==0 && arsenal.slot[0]==1 && forge.equipped[0]==1;
                    if(trial==0){combat.engage();button=Accept;--step;}
                    else if(trial==1){
                        ok&=combat.locked() && feedback==combatMessage;
                        U::ScreenCapture::CaptureScreenshot_1(il2cpp::string_new((modloader::base_path()/"CombatAffinities.png").wstring()));
                        button=Up;--step;
                    }else if(trial==2){ok&=shopTab==recoveryTab;button=Accept;--step;}
                    else if(trial==3){ok&=regen.kind==Regen::Base && feedback==combatMessage;button=Down;--step;}
                    else{combat={};feedback.clear();button=Accept;}
                    ++trial;break;
                }
                case 15:ok&=grid && arsenal.slot[0]==0 && forge.equipped[0]==0;button=Right;break;
                case 16:ok&=grid && arsenal.slot[0]==0;button=Accept;break;
                case 17:{
                    static int pick=0;
                    ok&=grid && arsenal.slot[0]==1 && forge.equipped[0]==1;
                    if(pick==0){forge.grantRecovery(Regen::Frost);ok&=shopTab==1 && shopRow==1;button=Up;}
                    else if(pick<=3){
                        ok&=shopTab==recoveryTab && shopRow==pick && regen.kind==Regen::Base && forge.recovery==Regen::Base;
                        button=pick==3?Accept:Right;
                    }else{
                        ok&=shopTab==recoveryTab && regen.kind==Regen::Frost && forge.recovery==Regen::Frost;
                        U::ScreenCapture::CaptureScreenshot_1(il2cpp::string_new((modloader::base_path()/"Recovery.png").wstring()));
                        button=Next;
                    }
                    if(++pick<=4)--step;
                    break;
                }
                case 18:ok&=open && !shopPage && !talentPage;button=Prev;break;
                case 19:ok&=grid;button=Prev;break;
                case 20:ok&=open && wheelPage;button=Prev;break;
                case 21:
                    ok&=!open && menu->fields.CurrentScreen==ScreenId::Inventory && paidShopSave==talentFile;
                    // Exclude the synthetic shuffled Spike reward from the saved purchases.
                    forge.owned&=~Forge::bit(int(Weapon::Spike),2);
                    if(ok && save_talents()){
                        std::ofstream(modloader::base_path()/"shop-wallet.txt")<<before;
                        app::classes::MenuScreenManager::HideMenuScreen(menu,false,true);
                    }else ok=false;
                    break;
            }
            if(!ok || !button){
                std::ofstream(modloader::base_path()/"shop-result.txt")<<(ok?"pass":std::format("affinities step {}",step));
                step=4;return;
            }
            pending=button;++step;due=now+.29f;
        }
    }

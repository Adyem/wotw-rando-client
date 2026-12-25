    namespace review {
    void test_wheel(app::GameController* game){
        if(iconCheck){test_icons(game);return;}
        if(originalCheck || permanentCheck){torch_baseline(game);return;}
        using namespace app::classes;
        auto* p=regen_player();
        if(!p || !p->fields.PlayerSpells){finish("lost practice player");return;}
        auto* spells=p->fields.PlayerSpells;
        auto* menu=Game::UI::get_Menu();
        static float due=0;
        static int step=0,balance=0;
        float now=U::Time::get_unscaledTime();
        static bool early=false;
        if(early && due-now<.31f){
            early=false;
            U::ScreenCapture::CaptureScreenshot_1(il2cpp::string_new((modloader::base_path()/std::format("Swing-{}.png",index)).wstring()));
        }
        static int resting=-1;
        if(resting>=0 && now>=due-1.f){
            U::ScreenCapture::CaptureScreenshot_1(il2cpp::string_new((modloader::base_path()/std::format("Held-{}.png",resting)).wstring()));
            resting=-1;
        }
        if(now<due)return;
        if(step==16 && !trainingEnemy.started){
            static float deadline=now+16;
            if(now>deadline){finish("target not ready");return;}
            if(!trainingEnemy.get() && trainingEnemy.ready()){
                auto at=home;at.x+=1.23f;at.y+=.25f;
                trainingEnemy.spawn(at);
            }
            due=now+.25f;return;
        }
        auto shot=[](std::string file){
            U::ScreenCapture::CaptureScreenshot_1(il2cpp::string_new((modloader::base_path()/(file+".png")).wstring()));
        };
        auto fail=[&](std::string why){note(why+" "+feedback);finish("wheel check failed");};
        note(std::format("wheel step {}",step));
        due=now+.65f;
        switch(step++){
        case 0:
            load_talents(true);
            if(talentFile.empty()){fail("missing progress");return;}
            forge=Forge{};talents.enabled=true;combat={};
            grant_practice_skills(game);
            if(std::filesystem::exists(modloader::base_path()/"refund.flag")){
                auto* inv=currency_inventory();
                if(!inv){fail("missing inventory");return;}
                talents=genesis::Talents{};talents.enabled=true;talents.pickups={28,43};talents.selected[0]=80;
                Moon::uberSerializationWisp::PlayerUberStateInventory::set_Experience(inv,806);
                if(!save_talents()){fail("setup save");return;}
                MenuScreenManager::ShowMenuScreen(menu,ScreenId::Shards,true,false,true);
                step=110;due=now+1;return;
            }
            if(!add_debug_light(genesis::LightGrant{})){fail("wallet");return;}
            balance=light_balance();
            MenuScreenManager::ShowMenuScreen(menu,ScreenId::ShardsShop,true,false,true);due=now+1;return;
        case 110:
            menu_update();talentTree=0;talentNode=6;
            if(!talentPage || light_balance()!=806 || talents.unspent()!=0){fail("refund setup");return;}
            return;
        case 111:shot("BeforeRefund");return;
        case 112:
            pending=Accept;menu_update();
            if(light_balance()!=756 || talents.has(0,6) || talents.unspent()!=1){fail("refund debit");return;}
            return;
        case 113:shot("AfterRefund");return;
        case 114:
            pending=Accept;menu_update();
            if(light_balance()!=756 || !talents.has(0,6) || talents.unspent()!=0){fail("relearn");return;}
            talents.shrines.insert("seed-0");combat.engage();pending=Accept;menu_update();
            if(light_balance()!=756 || !talents.has(0,6) || talents.unspent()!=1 || feedback!=combatMessage){fail("combat lock");return;}
            return;
        case 115:shot("CombatPoint");return;
        case 116:finish("refund passed");return;
        case 1:
            if(!at_twillen()){fail("no workshop");return;}
            enter_shop(true);shopTab=int(Weapon::Torch)+1;shopRow=0;
            if(!shop_action() || !shopConfirm || forge.torch){fail("preview");return;}
            return;
        case 2:
            shot("TorchOffer");return;
        case 3:
            if(!shop_action() || !forge.torch || light_balance()!=balance-100){fail("torch payment");return;}
            shopRow=1;
            if(!shop_action() || !shop_action() || !forge.unlocked(8,1) || light_balance()!=balance-250){fail("ember payment");return;}
            leave_debug();MenuScreenManager::HideMenuScreen(menu,true,false);due=now+1;return;
        case 4:
            PlayerAbilities::SetAbility(p->fields.PlayerAbilities,SkillId::Torch,true);
            if(!PlayerAbilities::HasAbility(p->fields.PlayerAbilities,SkillId::Torch)){fail("torch grant");return;}
            PlayerAbilities::SetAbility(p->fields.PlayerAbilities,SkillId::Torch,false);
            if(PlayerAbilities::HasAbility(p->fields.PlayerAbilities,SkillId::Torch)){fail("story removal");return;}
            if(!forge.torch || !wheel_owned(12)){fail("lost independent torch");return;}
            note("story torch removed, Genesis ownership unchanged");
            MenuScreenManager::ShowMenuScreen(menu,ScreenId::Inventory,true,false,true);due=now+1;return;
        case 5:
            if(!book()){fail("inventory did not open");return;}
            {
                static int phase=0;
                if(phase==0){
                    enter_wheel(1);picker.skill=Wheel::launch;
                    PlayerAbilities::SetAbility(p->fields.PlayerAbilities,SkillId::ChargeJump,false);
                    pending=Accept;wheel_update();
                    if(picker.placing || wheel_place(Wheel::launch,Wheel::torch)){fail("slot not reserved");return;}
                    feedback.clear();++phase;--step;return;
                }
                if(phase==1){shot("WheelReserved");++phase;--step;return;}
                auto press=[](unsigned button){pending=button;wheel_update();};
                auto aim=[](float x,float y){picker.aim(forge.wheel,x,y);};
                switch(phase++){
                case 2:
                    PlayerAbilities::SetAbility(p->fields.PlayerAbilities,SkillId::ChargeJump,true);
                    press(Down);
                    if(picker.skill!=Wheel::torch || picker.placing){fail("browse");return;}
                    break;
                case 3:shot("WheelList");break;
                case 4:
                    press(Accept);aim(1,0);
                    if(!picker.placing || picker.slot!=3){fail("right aim");return;}
                    break;
                case 5:shot("WheelAim");break;
                case 6:
                    press(Back);aim(0,0);
                    if(picker.placing || forge.wheel.position(Wheel::torch)>=0){fail("cancel");return;}
                    press(Up);press(Accept);aim(0,1);
                    if(!picker.placing || picker.slot!=0){fail("launch aim");return;}
                    break;
                case 7:shot("WheelLaunch");break;
                case 8:
                    press(Accept);aim(0,0);
                    if(forge.wheel.position(Wheel::launch)!=0 || wheel_place(0,0)){fail("launch pin");return;}
                    press(Down);press(Accept);aim(-1,0);aim(0,1);
                    if(picker.slot!=9){fail("reserved aim");return;}
                    break;
                default:
                    aim(.866f,.5f);
                    if(!picker.placing || picker.slot!=2){fail("torch aim");return;}
                    return;
                }
                --step;return;
            }
        case 6:shot("WheelPicker");return;
        case 7:
            pending=Accept;wheel_update();
            if(forge.wheel.position(12)!=2 || affinity_visible(1) || !affinity_visible(8)){fail("replace spike");return;}
            return;
        case 8:shot("WheelEquipped");return;
        case 9:
            if(std::filesystem::exists(modloader::base_path()/"picker.flag")){
                leave_debug();MenuScreenManager::HideMenuScreen(menu,true,false);
                step=90;due=now+1;return;
            }
            pending=Next;wheel_update();shopTab=int(Weapon::Torch)+1;shopRow=1;return;
        case 10:shot("WheelAffinities");return;
        case 11:
            leave_debug();MenuScreenManager::HideMenuScreen(menu,true,false);due=now+1;return;
        case 12:{
            note(std::format("paused {},screen {}",menu->fields.m_isPaused,int(menu->fields.CurrentScreen)));
            auto* list=EquipmentWheel::GetWheelItems();
            if(!list){fail("native item list");return;}
            for(int i=0;i<list->fields._size;i++){
                auto* item=list->fields._items->vector[i];if(!item)continue;
                auto typ=item->fields.m_type;
                note(std::format("native item {},pos {},allowed {}",int(typ),EquipmentRadialSelection::GetWheelIndex(typ),EquipmentWheel::IsAllowedOnWheel(typ)));
            }
            wheelHeld=true;due=now+1;return;
        }
        case 13:{
            auto* wheel=types::EquipmentWheel::get_class()->static_fields->Instance;
            if(!il2cpp::unity::is_valid(wheel)){fail("missing radial");return;}
            EquipmentWheel::ForceOverrideRadialSelection(wheel,{.8660254f,.5f});
            shot("NativeWheel");return;
        }
        case 14:{
            auto* wheel=types::EquipmentWheel::get_class()->static_fields->Instance;
            auto* nav=wheel && wheel->fields.RadialSelection?wheel->fields.RadialSelection->fields.m_navigationManager:nullptr;
            if(nav)for(int i=0;i<CleverMenuItemSelectionManager::get_MenuItemsCount(nav);i++){
                CleverMenuItemSelectionManager::SetCurrentItem(nav,i,true);
                auto* item=EquipmentWheel::get_SelectedSpell(wheel);
                if(item)note(std::format("radial {} type {}",i,int(item->fields.m_type)));
                if(item && item->fields.m_type==Gear::Weapon_Torch)break;
            }
            auto* selected=wheel?EquipmentWheel::get_SelectedSpell(wheel):nullptr;
            note(std::format("radial selected {}",selected?int(selected->fields.m_type):-1));
            if(selected && selected->fields.m_type==Gear::Weapon_Torch)EquipmentWheel::OnPressButton(wheel,Slot(0));
            shot("TorchSelected");wheelHeld=false;return;
        }
        case 15:
            if(forge.torchButton!=0){note("binding fallback");wheelPassed=false;}
            if((forge.torchButton!=0 && !assign_torch(0)) || forge.torchButton!=0 || PlayerAbilities::HasAbility(p->fields.PlayerAbilities,SkillId::Torch)){fail("independent torch binding");return;}
            if(auto* target=trainingEnemy.get()){
                U::GameObject::SetActive(il2cpp::unity::get_game_object(target),true);
                Moon::Entity::ActivateDamageReceivers(reinterpret_cast<app::Entity*>(target));
            }
            testWeapon=Weapon::Torch;index=0;return;
        // Open once to warm the native item cache, then reproduce 04 -> 03 -> 11.
        case 90: case 94: case 98:
            wheelHeld=true;due=now+1;return;
        case 91: case 95: case 99:{
            auto* wheel=types::EquipmentWheel::get_class()->static_fields->Instance;
            auto* radial=wheel?wheel->fields.RadialSelection:nullptr;
            if(!radial || !radial->fields.m_isActive){fail("gameplay wheel absent");return;}
            int slot=step==92?3:step==96?2:10;
            const auto dir=Wheel::direction(slot);
            EquipmentWheel::ForceOverrideRadialSelection(wheel,{dir.x,dir.y});
            return;
        }
        case 92: case 96: case 100:{
            auto* wheel=types::EquipmentWheel::get_class()->static_fields->Instance;
            auto* radial=wheel?wheel->fields.RadialSelection:nullptr;
            auto* cache=radial?radial->fields.m_itemsCache:nullptr;
            if(!cache || !cache->fields.entries){fail("no wheel cache");return;}
            auto center=U::Transform::get_position(U::Component::get_transform(reinterpret_cast<app::Component_1*>(radial)));
            int expected=step==93?3:step==97?2:10;
            shot(std::format("SmashSlot{}",expected+1));
            bool found=false;
            for(int i=0;i<cache->fields.count;++i){
                auto& entry=cache->fields.entries->vector[i];
                if(entry.hashCode<0 || !entry.value || entry.key!=Gear::Weapon_Hammer)continue;
                auto* item=entry.value->fields.SpellUIItem;
                if(!il2cpp::unity::is_valid(item) || !U::GameObject::get_activeInHierarchy(il2cpp::unity::get_game_object(item)))continue;
                auto pos=U::Transform::get_position(U::Component::get_transform(reinterpret_cast<app::Component_1*>(item)));
                int actual=(int(std::round(std::atan2(pos.x-center.x,pos.y-center.y)*6/3.14159265f))+12)%12;
                auto* selected=EquipmentWheel::get_SelectedSpell(wheel);
                note(std::format("Smash expected {} actual {} selected {}",expected,actual,selected?int(selected->fields.m_type):-1));
                found=actual==expected && forge.wheel.position(wheel_id(Gear::Weapon_Hammer))==expected;
            }
            if(!found){wheelHeld=false;fail("Smash location");}
            return;
        }
        case 93: case 97: case 101:
            wheelHeld=false;
            if(step==102){finish("picker passed");return;}
            if(!wheel_place(step==94?2:10,wheel_id(Gear::Weapon_Hammer)))fail("move Smash");
            return;
        case 26:{
            static bool holstered=false,requested=false;
            if(!holstered){trainingEnemy.anchor={home.x+1.23f,home.y+.25f,home.z};holstered=true;put_away_torch();--step;due=now+1.f;return;}
            if(!requested){requested=true;toggle_practice_torch();--step;due=now+1.6f;return;}
        }
            note(std::format("original held {},wheel {}",holding_story_torch(),has_wheel_torch()));
            if(!holding_story_torch()){fail("original not held");return;}
            shot("OriginalTorch");
            attackUntil=U::Time::get_time()+.15f;due=now+.16f;return;
        case 27:shot("OriginalSwing");due=now+.9f;return;
        case 28:
            if(holding_story_torch())toggle_practice_torch();else wheelPassed=false;
            due=now+.85f;return;
        case 29:
            note(std::format("restored {},original {}",has_wheel_torch(),holding_story_torch()));
            if(!wheelPassed || !has_wheel_torch()){finish("torch comparison failed");return;}
            permanentCheck=true;return;
        default:{
            if(step%2==1){
                auto* enemy=trainingEnemy.get();if(!enemy){fail("target");return;}
                effects.forget(enemy);seals.erase(enemy);debugApplied=false;hits=fieldsSeen=layers=0;
                arsenal.select(testWeapon,index);
                trainingEnemy.anchor={home.x+1.23f,home.y+.25f,home.z};
                SeinCharacter::set_Position(p,home);SeinCharacter::set_FaceLeft(p,false);
                attackUntil=U::Time::get_time()+.15f;early=true;due=now+.48f;
            }else{
                shot(std::format("Torch-{}",index));
                note(std::format("torch {},hits {},applied {},layers {}",index,hits,debugApplied,layers));
                if(!using_permanent_torch() || PlayerAbilities::HasAbility(p->fields.PlayerAbilities,SkillId::Torch))wheelPassed=false;
                if(using_permanent_torch() && !index)inspect_stick(permanentStick);
                if(hits!=1 || !layers || (index && !debugApplied))wheelPassed=false;
                trainingEnemy.anchor={home.x+3.45f,home.y+.55f,home.z};
                resting=index;
                if(++index==5){
                    due=now+2.25f;return;
                }
                due=now+2.25f;
            }
        }}
    }
    }

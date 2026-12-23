namespace review {
    void test_icons(app::GameController* game){
        using namespace app::classes;
        auto* p=regen_player();
        if(!p || !p->fields.PlayerSpells){finish("icon inventory missing");return;}
        auto* spells=p->fields.PlayerSpells;
        auto* menu=Game::UI::get_Menu();
        static float due=0;
        static int step=0;
        float now=U::Time::get_unscaledTime();
        if(now<due)return;
        due=now+.9f;
        auto shot=[](const char* name){
            auto* ui=types::UI::get_class()->static_fields->SeinUI;
            auto* cache=ui?ui->fields.m_cachedAbilityIconRenderer:nullptr;
            note(std::format("Icons {} renderers {} hud {} torch {} shield {}",name,iconInstances.size(),cache?cache->max_length:0,has_wheel_torch(),has_wheel_shield()));
            if(std::string_view(name).ends_with("Wheel") && !custom_wheel_complete(types::EquipmentWheel::get_class()->static_fields->Instance)){
                note("missing custom wheel entries");wheelPassed=false;
            }
            U::ScreenCapture::CaptureScreenshot_1(il2cpp::string_new((modloader::base_path()/std::format("Icons-{}.png",name)).wstring()));
        };
        auto equip=[](bool base){
            for(int w=0;w<Forge::weaponCount;w++){
                constexpr int choices[]={2,2,1,1,1,3,2,4,1,4};
                int v=base?0:choices[w];
                if(v)forge.grant(w,v);
                forge.equipped[w]=v;arsenal.select(Weapon(w),v);
            }
            if(!base)forge.grantRecovery(Regen::Wind);
            forge.recovery=regen.kind=base?Regen::Base:Regen::Wind;
        };
        note(std::format("icon step {}",step));
        switch(step++){
            case 0:
                load_talents(true);
                if(talentFile.empty()){finish("icon profile unavailable");return;}
                forge=Forge{};combat={};grant_practice_skills(game);
                forge.torch=forge.shield=true;
                if(!forge.placeAbility(7,Wheel::torch,true) || !forge.placeAbility(9,Wheel::shield,true)){finish("icon placement failed");return;}
                equip(true);return;
            case 1:
                SpellInventory::UpdateBinding_2(spells,Slot::ButtonB,Gear::Weapon_Bow);
                return;
            case 2:shot("Base");return;
            case 3:wheelHeld=true;return;
            case 4:shot("BaseWheel");return;
            case 5:wheelHeld=false;equip(false);return;
            case 6:shot("Elements");return;
            case 7:wheelHeld=true;return;
            case 8:shot("ElementsWheel");return;
            case 9:wheelHeld=false;return;
            case 10:
                SpellInventory::UpdateBinding_2(spells,Slot::ButtonX,Gear::Weapon_Hammer);
                SpellInventory::UpdateBinding_2(spells,Slot::ButtonB,Gear::Weapon_Sword);
                return;
            case 11:shot("Rebound");return;
            case 12:
                if(!assign_custom(int(Slot::ButtonY),true) || !assign_torch(int(Slot::ButtonB))){finish("custom binding failed");return;}
                return;
            case 13:shot("Custom");return;
            case 14:MenuScreenManager::ShowMenuScreen(menu,ScreenId::Inventory,true,false,true);return;
            case 15:
                if(!book()){finish("inventory unavailable");return;}
                enter_wheel(1);picker.skill=0;return;
            case 16:shot("Picker");return;
            case 17:pending=Next;wheel_update();shopTab=1;shopRow=1;return;
            case 18:
                if(active_icon(0)!=Affinity::Radiant){finish("preview changed active element");return;}
                shot("Affinities");return;
            case 19:leave_debug();MenuScreenManager::HideMenuScreen(menu,true,false);return;
            case 20:equip(true);return;
            case 21:shot("Restored");return;
            case 22:wheelHeld=true;return;
            case 23:shot("RestoredWheel");return;
            default:wheelHeld=false;wheelTesting=false;finish(wheelPassed?"icons ready":"icons incomplete");return;
        }
    }
}

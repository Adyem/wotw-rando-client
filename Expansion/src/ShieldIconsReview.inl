    namespace review {
    void test_shield_icons(app::GameController* game){
        using namespace app::classes;
        static int step=0;
        static float due=0;
        float now=U::Time::get_unscaledTime();
        if(now<due)return;
        auto* menu=Game::UI::get_Menu();
        auto shot=[](const char* name){
            U::ScreenCapture::CaptureScreenshot_1(il2cpp::string_new((modloader::base_path()/name).wstring()));
        };
        due=now+.9f;
        switch(step++){
        case 0:
            combat={};
            forge.grant(int(Weapon::Shield),1);
            forge.equipped[int(Weapon::Shield)]=1;
            arsenal.select(Weapon::Shield,1);
            wheelHeld=true;return;
        case 1:shot("Shield-Radial.png");return;
        case 2:
            wheelHeld=false;
            return;
        case 3:
            MenuScreenManager::ShowMenuScreen(menu,ScreenId::Inventory,true,false,true);return;
        case 4:
            if(!book()){finish("shield inventory missing");return;}
            enter_wheel(1);wheelSlot=2;wheelPick=Wheel::shield;wheelFocus=WheelFocus::Pick;return;
        case 5:shot("Shield-Picker.png");return;
        case 6:
            pending=Next;wheel_update();shopTab=int(Weapon::Shield)+1;shopRow=1;return;
        case 7:shot("Shield-Affinities.png");return;
        case 8:leave_debug();MenuScreenManager::HideMenuScreen(menu,true,false);return;
        default:wheelTesting=false;finish("shield ready");return;
        }
    }
    }

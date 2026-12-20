    // Keep reports local to the current map visit. No purchase actions or seed lookups.
    struct SeekerPanel {
        std::string title;
        std::vector<std::pair<std::string,std::string>> lines;
    };
    struct SeekerState {
        std::vector<SeekerPanel> pages;
        int page=-1;
        bool onMap=false;
        float due=0,still=0;
        app::Vector3 origin{};
        genesis::FieldSurvey survey;
        std::vector<app::Bounds> walls;
    } seekerState;
    void append_report(std::string title,const std::string& name,const std::string& value){
        auto& pages=seekerState.pages;
        if(pages.empty() || pages.back().title!=title || pages.back().lines.size()>=10)
            pages.push_back({title,{}});
        pages.back().lines.emplace_back(name,value);
    }
    void append_offer(const char* vendor,const char* text,int price){
        std::string title=text;
        std::erase_if(title,[](char c){return c=='$' || c=='#' || c=='*' || c=='\r' || c=='\n';});
        append_report(vendor,title,std::format("{} Light",price));
    }
    int field_state(int groupId,int stateId){
        using namespace app::classes;
        app::UberID group{},id{};
        group.klass=id.klass=types::UberID::get_class();
        group.fields.m_id=groupId;id.fields.m_id=stateId;
        auto* raw=Moon::UberStateCollection::GetState(&group,&id);
        if(!raw)return -1;
        auto* type=reinterpret_cast<void*>(raw->klass);
        if(type==types::SerializedBooleanUberState::get_class())
            return Moon::SerializedBooleanUberState::get_Value(reinterpret_cast<app::SerializedBooleanUberState*>(raw));
        if(type==types::SerializedIntUberState::get_class())
            return Moon::SerializedIntUberState::get_Value(reinterpret_cast<app::SerializedIntUberState*>(raw));
        if(type==types::SerializedByteUberState::get_class())
            return Moon::SerializedByteUberState::get_Value(reinterpret_cast<app::SerializedByteUberState*>(raw));
        return -1;
    }
    void scan_pickups(app::Vector3 pos){
        static const auto list=genesis::readFieldPickups(modloader::base_path());
        seekerState.survey.scan(list,pos.x,pos.y,talents.oreRange(),field_state);
    }
    void make_reports(app::SeinCharacter* p){
        using namespace app::classes;
        auto& pages=seekerState.pages;
        pages.clear();
        if(talents.has(7,4)){
            scan_pickups(SeinCharacter::get_Position(p));
            for(auto& [zone,count]:seekerState.survey.remaining)
                append_report("Archivist",zone,std::format("{} left",count));
            if(pages.empty())append_report("Archivist","Pickup data unavailable","");
        }
        if(!talents.has(7,6))return;
        if(worldClient)genesis::readShopOffers(append_offer);
        else{
            using A=app::AbilityType__Enum;
            const std::pair<A,const char*> abilities[]={{A::WaterBreath,"Water Breath"},{A::Hammer,"Spirit Smash"},
                {A::SpiritSpearSpell,"Spike"},{A::TurretSpell,"Sentry"},{A::Blaze,"Blaze"},{A::ChakramSpell,"Spirit Star"}};
            for(auto [ability,name]:abilities)
                if(p->fields.PlayerAbilities && !PlayerAbilities::HasAbility(p->fields.PlayerAbilities,ability))
                    append_report("Opher",name,"Unlearned");
            if(forge.enabled && !forge.torch)append_offer("Twillen","Torch",Forge::torchPrice);
            if(forge.enabled && !forge.shield)append_offer("Twillen","Shield",Forge::torchPrice);
        }
        for(int i=0;i<8;i++)if(!talents.trained(i))
            append_offer("Twillen lessons",genesis::lessons[i].name,Forge::lesson(i));
        if(pages.empty() || pages.back().title=="Archivist")append_report("Merchants","No visible offers","");
    }
    void update_seeker(){
        using namespace app::classes;
        auto& s=seekerState;
        if(!inWorld || !talents.enabled || !talents.selected[7] || talentFile.empty()){
            if(s.onMap || s.due || s.still)s={};
            return;
        }
        auto* p=regen_player();
        if(!p || !il2cpp::unity::is_valid(p) || !Moon::UberStateCollection::get_Instance()){s={};return;}
        auto* menu=Game::UI::get_Menu();
        bool map=!open && menu && menu->fields.m_isPaused && menu->fields.CurrentScreen==ScreenId::WorldMap;
        if(map && (talents.has(7,4) || talents.has(7,6))){
            if(!s.onMap){s={};s.onMap=true;}
            if(U::Input::GetKeyDown_1(Key::F7) || U::Input::GetKeyDown_1(Key::JoystickButton8)){
                if(s.page<0)make_reports(p);
                if(++s.page>=int(s.pages.size()))s.page=-1;
                menu_sound(Cue::Navigate);
            }
            return;
        }
        if(s.onMap)s={};
        if(open || (menu && menu->fields.m_isPaused) || combat.danger() || !SeinCharacter::get_IsAlive(p)){
            if(s.due || s.still)s={};
            return;
        }
        const bool echo=talents.has(7,7),eye=talents.has(7,5);
        if(!echo && !eye && !talents.has(7,2))return;
        auto pos=SeinCharacter::get_Position(p);
        if(std::hypot(pos.x-s.origin.x,pos.y-s.origin.y)>.15f){s.still=0;s.origin=pos;}
        else s.still+=U::Time::get_deltaTime();
        const float now=U::Time::get_time();
        if(now<s.due)return;
        s.due=now+.45f;
        if(talents.has(7,2) || (echo && s.still>=.8f))scan_pickups(pos);
        s.walls.clear();
        if(!eye)return;
        auto* list=U::Object::FindObjectsOfType_1(il2cpp::get_runtime_type(types::BreakableWallLogic::get_class()));
        if(!list)return;
        for(size_t i=0;i<list->max_length;i++){
            auto* wall=reinterpret_cast<app::BreakableWallLogic*>(list->vector[i]);
            if(!wall || !il2cpp::unity::is_valid(wall))continue;
            auto* collider=wall->fields.m_collider;
            if(!collider || !il2cpp::unity::is_valid(collider) || !U::Collider::get_enabled(collider))continue;
            auto b=U::Collider::get_bounds(collider);
            if(std::hypot(pos.x-b.m_Center.x,pos.y-b.m_Center.y)<=12)s.walls.push_back(b);
        }
    }
    void draw_seeker(float width,float height){
        auto& s=seekerState;
        if(s.onMap){
            auto* style=U::GUISkin::get_label(U::GUI::get_skin());
            int oldSize=U::GUIStyle::get_fontSize(style);
            float scale=std::min(width/1280.f,height/720.f);
            auto old=U::GUI::get_matrix(),m=old;
            m.m00=m.m11=scale;m.m03=width-426*scale;m.m13=height*.19f;
            U::GUI::set_matrix(m);U::GUIStyle::set_fontSize(style,16);
            const bool show=s.page>=0 && s.page<int(s.pages.size());
            rect(0,0,390,show?110+31*s.pages[s.page].lines.size():40,{.01f,.045f,.09f,.84f});
            label(17,7,show?"LS / F7   Next report or close":"LS / F7   Seeker reports",cyan);
            if(show){
                auto& page=s.pages[s.page];
                label(17,45,std::format("{}    /    {} of {}",page.title,s.page+1,s.pages.size()),white);
                float y=83;
                for(auto& [name,cost]:page.lines){
                    U::GUI::set_color(white);
                    U::GUI::Label_1({17,y,259,26},il2cpp::string_new(name));
                    label(284,y,cost,cyan);y+=31;
                }
            }
            U::GUIStyle::set_fontSize(style,oldSize);U::GUI::set_matrix(old);return;
        }
        if(!s.due || book() || combat.danger())return;
        auto* p=regen_player();if(!p)return;
        auto* current=app::classes::types::UI_Cameras::get_class()->static_fields->Current;
        auto* camera=current && il2cpp::unity::is_valid(current)?app::classes::GameplayCamera::get_Camera(current):nullptr;
        if(!camera)return;
        auto pos=app::classes::SeinCharacter::get_Position(p);
        auto project=[&](app::Vector3 point){point.z=pos.z;return U::Camera::WorldToScreenPoint_2(camera,point);};
        float pulse=.68f+.22f*std::sin(U::Time::get_time()*4),k=height/1080.f;
        if(talents.has(7,2))for(auto& ore:s.survey.ore){
            auto q=project({ore.x,ore.y,pos.z});
            glow(q.x,height-q.y,79*k,79*k,{1,.69f,.18f,1},pulse);
        }
        if(talents.has(7,5))for(auto& wall:s.walls){
            auto q=project(wall.m_Center);
            auto corner=wall.m_Center;corner.x+=wall.m_Extents.x;corner.y+=wall.m_Extents.y;
            auto r=project(corner);
            glow(q.x,height-q.y,std::clamp(std::abs(q.x-r.x)*2.5f,30*k,255*k),
                std::clamp(std::abs(q.y-r.y)*2.5f,30*k,255*k),cyan,pulse*.61f);
        }
        if(talents.has(7,7) && s.still>=1 && s.survey.nearest<1e19f){
            auto from=project(pos);
            auto to=project({pos.x+s.survey.dx,pos.y+s.survey.dy,pos.z});
            float a=std::atan2(from.y-to.y,to.x-from.x);
            for(int i=0;i<5;i++){
                float r=(64+9*i+5*pulse)*k,d=(8+3*i)*k;
                glow(from.x+r*std::cos(a),height-from.y+r*std::sin(a),d,d,cyan,pulse);
            }
        }
    }

    void draw_debug(float width,float height){
        if(!book()) return;
        auto oldMatrix=U::GUI::get_matrix();
        float scale=std::min(width/1030.f,height/680.f);
        auto matrix=oldMatrix;
        matrix.m00=matrix.m11=scale;matrix.m03=(width-1030*scale)*.5f;matrix.m13=(height-680*scale)*.5f;
        U::GUI::set_matrix(matrix);
        auto* style=U::GUISkin::get_label(U::GUI::get_skin());
        int oldSize=U::GUIStyle::get_fontSize(style);
        U::GUIStyle::set_fontSize(style,14);
        constexpr Color cyan{.31f,.91f,1,1},dim{.58f,.78f,.89f,1},jade{.53f,1,.65f,1},gold{1,.8f,.39f,1};
        if(!open){
            rect(781,50,222,31,{.012f,.06f,.11f,.88f});
            rect(781,50,2,31,cyan);
            label(795,54,"RS   /   F6      D E B U G G E R",cyan);
        } else {
            auto* p=regen_player();
            rect(-width/scale,-height/scale,3*width/scale,3*height/scale,{.007f,.019f,.05f,.985f});
            glow(503,168,1220,740,{.03f,.23f,.33f,1},.54f);
            label(58,21,"G E N E S I S     /     PRACTICE",cyan);
            label(495,21,"MAP           SHARDS           INVENTORY",dim);
            label(844,21,"DEBUGGER",white);
            rect(837,49,94,2,cyan);
            rect(58,57,913,1,{.26f,.58f,.71f,.55f});
            U::GUIStyle::set_fontSize(style,20);
            label(58,69,"Practice controls");
            U::GUIStyle::set_fontSize(style,14);
            label(597,73,"LIVE VALUES     /     LOCAL SLOT",cyan);
            float life=0,cap=0,mp=0,limit=0;
            if(p){
                auto* hp=p->fields.Mortality->fields.Health;
                life=app::classes::SeinHealthController::get_Amount(hp);
                cap=app::classes::SeinHealthController::get_MaxHealth(hp);
                mp=app::classes::SeinEnergy::get_Current(p->fields.Energy);
                limit=app::classes::SeinEnergy::get_MaxEnergy(p->fields.Energy);
            }
            const char* names[]={"Regeneration test","Current health","Current energy","Maximum health","Maximum energy","Refill both","Sword affinity","Regeneration","Cast on resume","Grant all skills","Training target","Test strike","Training timers","Practice orb","Capture next swing","Save screenshot"};
            std::string values[Rows]={"25% HP / full energy",std::format("{:.1f}",life),std::format("{:.1f}",mp),std::format("{:.0f}",cap),std::format("{:.1f}",limit),"Full",name(),regen.name(),queuedCast?"Queued":"Off",grantOnResume?"Queued":"On resume",target?"B":"A","Strike",frozen?"Paused":"Running",placed?"Placed":"Off",captureSwing?"Armed":"Off","Save"};
            for(int i=0;i<Rows;i++){
                float y=108+29*i+7*(i>=6)+7*(i>=10);
                bool focus=cursor==i;
                rect(58,y,495,28,focus?Color{.065f,.32f,.42f,1}:Color{.025f,.096f,.16f,.66f});
                if(focus) rect(58,y,3,28,cyan);
                label(75,y+2,names[i],focus?white:dim);
                auto col=i==Edge?tone():i==Element?regen_color():focus?white:cyan;
                label(355,y+2,values[i],col);
                if(focus && ((i>=Life&&i<=MaxEnergy)||i==Edge||i==Element||i==Choose)){
                    label(333,y+2,"<",white); label(531,y+2,">",white);
                }
            }
            auto bar=[&](float y,const char* text,float value,float max,Color c){
                label(597,y,text,c);
                label(829,y,std::format("{:.1f}  /  {:.1f}",value,max));
                rect(599,y+27,353,6,{.08f,.18f,.22f,1});
                if(max>0 && value>0) rect(599,y+27,353*std::clamp(value/max,0.f,1.f),6,c);
            };
            bar(109,"HEALTH",life,cap,jade);bar(160,"ENERGY",mp,limit,cyan);
            label(597,218,name(),tone());
            label(597,244,stock?"Original Spirit Edge":active.affinity=="ember"?"Frenzy    +25% dealt and taken":active.affinity=="radiant"?"Seal    x4 after three seconds":"Veil    -25% dealt and taken",dim);
            sparks(911,247,elapsed,35,34);
            burst(911,247,elapsed-contact,tone(),.48f);
            label(597,281,std::format("{} regeneration    /    {}",regen.name(),regen.phase==Regen::Idle?"Ready":regen.phase==Regen::Casting?"Charging":regen.phase==Regen::Aura?"Active":"Releasing"),regen_color());
            const char* tips[]={"Heal 8% per second for five seconds.","Hold Regenerate for 1 to 4 seconds.","Absorb up to 10% of maximum health.","Keep hitting enemies to recover energy.","Cast 30% faster.","Restore one energy over five seconds."};
            label(597,306,tips[regen.kind],dim);
            label(597,330,std::format("Time  {:.1f} s      Barrier  {:.1f}",regen.age,regen.shield),dim);
            label(597,368,"TRAINING TARGETS",cyan);
            for(int i=0;i<2;i++){
                auto m=practice.multiplier(i);
                auto status=m==4?std::string("Seal ready"):m>1?std::string("Frenzy"):m<1?std::string("Veil"):std::string("Unmarked");
                if(!stock && active.affinity=="radiant" && targets[i].stamp>=0 && m!=4)
                    status=std::format("Seal in {:.1f}s",std::max(0.f,3-elapsed+targets[i].stamp));
                label(597,397+26*i,std::format("{}    {}    /    {} hits    /    {:g} dmg",i?"B":"A",status,targets[i].hits,targets[i].damage),i==target?white:dim);
            }
            label(597,469,active.recovery&&!stock?"LOADOUT    /    Quick recovery":"LOADOUT    /    Base recovery",cyan);
            label(597,496,std::format("{}    /    {}    /    {}    /    {}",active.slots[0],active.slots[1],active.slots[2],active.slots[3]));
            label(597,535,regen_binding_hint(p),gold);
            label(597,562,lastCast,dim);
            rect(58,601,913,1,{.26f,.58f,.71f,.55f});
            label(58,611,feedback,gold);
            label(58,642,"D-pad   Move / change       A   Apply       B   Back",white);
            label(598,642,"Arrows   Adjust      Enter   Apply      Esc   Back",dim);
            if(!tabShot){screenshot();tabShot=true;}
        }
        U::GUIStyle::set_fontSize(style,oldSize);
        U::GUI::set_matrix(oldMatrix);
    }

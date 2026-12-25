            moonwell(width,height,scale,true);
            auto textAt=[&](float x,float y,const std::string& str,int size,Color c){
                U::GUIStyle::set_fontSize(style,size);label(x,y,str,c);
            };
            auto icon=[&](int id,float x,float y,float size,Color c){
                U::GUI::set_color(icon_tint(id,c));U::GUI::DrawTexture_1({x-size/2,y-size/2,size,size},wheel_glyph(id));
            };
            const bool picking=!picker.placing;
            const int id=picker.skill;
            const int source=forge.wheel.position(id);
            const int target=forge.wheel.slots[picker.slot];
            const bool available=wheel_owned(id);
            auto& skill=wheelSkills[id];
            textAt(52,32,"LB    Inventory",15,dim);
            textAt(411,30,"A B I L I T Y    W H E E L",18,white);
            textAt(837,32,forge.enabled || talents.enabled?"Affinities    RB":"Debugger    RB",15,dim);
            filament(50,74,930,cyan);
            int total=0;
            icon(Wheel::skills,213,330,348,{.22f,.72f,.88f,.37f});
            for(int i=0;i<Wheel::count;i++){
                const auto dir=Wheel::direction(i);
                float x=213+161*dir.x,y=330-161*dir.y;
                int equipped=forge.wheel.slots[i];
                bool chosen=!picking && i==picker.slot,owned=wheel_owned(equipped);
                bool reserved=equipped==Wheel::launch && (!owned || id!=Wheel::launch);
                bool origin=available && i==source;
                total+=owned;
                Color tone=reserved?Color{.46f,.48f,.5f,.8f}:chosen?gold:origin?jade:cyan;
                glow(x,y,108,108,fighting?warning:tone,chosen?.72f:origin?.4f:.16f);
                icon(Wheel::skills,x,y,chosen?76:65,tone);
                if(chosen){
                    icon(Wheel::skills,x,y,86,gold);
                    leaf(213+112*dir.x,330-112*dir.y,gold,.68f);
                }
                if(owned)icon(equipped,x,y,chosen?44:36,reserved?tone:white);
                else textAt(x-5,y-10,reserved?"-":"+",17,tone);
            }
            if(picking){
                textAt(179,291,std::format("{} / 12",total),21,white);
                textAt(173,323,"EQUIPPED",15,dim);
                if(available)textAt(174,358,source<0?"Off wheel":std::format("Slot {:02}",source+1),16,jade);
            }else{
                textAt(177,263,"PLACING",15,gold);
                icon(id,213,314,52,white);
                textAt(173,353,std::format("Slot {:02}",picker.slot+1),21,gold);
                textAt(177,382,source==picker.slot?"Current":!wheel_owned(target)?"Empty":source<0?"Replace":"Swap",15,white);
            }
            textAt(445,111,picking?"Choose ability":"Choose slot",19,gold);
            int first=std::clamp(id-3,0,Wheel::skills-7);
            for(int i=first;i<first+7;i++){
                float y=170+49*(i-first);
                bool focus=id==i,owned=wheel_owned(i);
                Color tint=focus?gold:owned?white:unknown;
                if(focus){
                    if(picking)selection(432,y-8,215,41);
                    else {glow(536,y+9,301,63,gold,.19f);filament(433,y+32,221,gold);}
                }
                if(owned)icon(i,447,y+12,23,tint);
                textAt(470,y,owned?wheelSkills[i].name:i==Wheel::launch?"Reserved":"Unknown",16,tint);
                int slot=forge.wheel.position(i);
                textAt(611,y,!owned?"Lock":slot<0?"—":std::format("{:02}",slot+1),13,owned?dim:unknown);
            }
            textAt(459,522,std::format("Ability {} of {}",id+1,Wheel::skills),14,dim);
            if(!wheel_owned(id)){
                textAt(760,200,id==Wheel::launch?"Reserved":"Unknown",21,dim);
                textAt(714,249,id==Wheel::launch?"This slot unlocks automatically.":"Discover this ability to see details.",14,dim);
            }else{
            glow(830,177,245,239,id==12?gold:cyan,.25f);
            icon(id,830,174,103,id==12?gold:cyan);
            textAt(762,249,skill.name,21,white);
            textAt(716,284,skill.hint,15,dim);
            filament(699,321,277,cyan);
            textAt(712,332,"Elemental variants",17,white);
            int w=skill.weapon;
            if(w==Forge::weaponCount){
                constexpr const char* tips[]={"Heal over time","Charge a heal","Heal and guard","Attack to recover","Free energy"};
                for(int i=0;i<5;i++){
                    bool owned=forge.ownsRecovery(Regen::Element(i));
                    textAt(710,373+32*i,Regen::nameOf(Regen::Element(i)),14,owned?cyan:dim);
                    textAt(800,373+32*i,owned?tips[i]:"Locked",14,owned?white:dim);
                }
            }else if(w>=0 && forge.enabled){
                constexpr const char* names[]={"Base","Ember","Light","Umbral","Lightning","Frost","Wind"};
                constexpr const char* tips[]={"","Inflict Frenzy","Seal for 3s","Weaken foes","Build Tempo","Plant ice","Gust on miss"};
                constexpr Color hues[]={white,{1,.46f,.19f,1},gold,{.77f,.52f,1,1},{.2f,.45f,1,1},{.64f,.96f,1,1},jade};
                for(int i=1;i<=genesis::variants(w);i++){
                    int e=int(genesis::weapons[w][i].element);
                    bool owned=forge.unlocked(w,i);
                    float y=341+32*i;
                    leaf(702,y+13,hues[e],.49f);
                    textAt(717,y,names[e],14,owned?hues[e]:dim);
                    constexpr const char* wards[]={"","Frenzy ring","Hold to charge","Weaken foes","Gain energy","Ice burst","Push away"};
                    textAt(795,y,w==int(Weapon::Shield)?wards[e]:w==2 && e==4?"Keep Tempo":tips[e],14,owned?white:dim);
                    if(!owned)textAt(931,y,"Locked",12,unknown);
                }
            }else textAt(712,373,w<0?"No elemental variants.":"Disabled for this world.",14,dim);
            }
            filament(50,560,930,dim);
            std::string hint;
            if(fighting)hint="Leave combat to change equipped skills.";
            else if(!feedback.empty())hint=feedback;
            else if(!available)hint=id==Wheel::launch?"Reserved for a future ability.":"Unlock this ability first.";
            else if(picking)hint=id==Wheel::launch?"Select Launch to move its reserved slot.":"Choose an ability, then place it on the wheel.";
            else if(picker.slot==source)hint=std::format("{} is here. Aim at another slot to move it.",skill.name);
            else if(!wheel_owned(target))hint=std::format("Place {} in empty slot {:02}.",skill.name,picker.slot+1);
            else if(source>=0)hint=std::format("Swap {} with {}.",skill.name,wheelSkills[target].name);
            else hint=std::format("Replace {} with {}. Both stay unlocked.",wheelSkills[target].name,skill.name);
            textAt(57,573,hint,15,fighting?warning:gold);
            textAt(57,618,picking?"Up / Down    Browse":"Left stick    Aim     D-pad    Step",15,white);
            textAt(335,618,picking?"A / U / Enter    Choose":"A / U / Enter    Place",15,fighting || !available?unknown:white);
            textAt(599,618,picking?"B / Esc    Back":"B / Esc    Cancel",15,white);
            textAt(857,618,"LB / RB   Tabs",14,dim);

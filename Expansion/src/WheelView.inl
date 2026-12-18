            moonwell(width,height,scale,true);
            auto textAt=[&](float x,float y,const std::string& str,int size,Color c){
                U::GUIStyle::set_fontSize(style,size);label(x,y,str,c);
            };
            auto icon=[&](int id,float x,float y,float size,Color c){
                U::GUI::set_color(icon_tint(id,c));U::GUI::DrawTexture_1({x-size/2,y-size/2,size,size},wheel_glyph(id));
            };
            const bool picking=wheelFocus==WheelFocus::Pick,moving=wheelFocus==WheelFocus::Move;
            int id=picking?wheelPick:forge.wheel.slots[moving?wheelFrom:wheelSlot];
            auto& skill=wheelSkills[id];
            textAt(52,32,"LB    Inventory",15,dim);
            textAt(411,30,"A B I L I T Y    W H E E L",18,white);
            textAt(837,32,forge.enabled || talents.enabled?"Affinities    RB":"Debugger    RB",15,dim);
            filament(50,74,930,cyan);
            int total=0;
            icon(Wheel::skills,213,330,348,{.22f,.72f,.88f,.37f});
            for(int i=0;i<12;i++){
                float angle=i*.523598776f;
                float x=213+161*std::sin(angle),y=330-161*std::cos(angle);
                int equipped=forge.wheel.slots[i];
                bool chosen=i==wheelSlot,owned=wheel_owned(equipped);
                total+=owned;
                Color tone=!owned && equipped==Wheel::launch?Color{.55f,.55f,.55f,.8f}:chosen?gold:moving && i==wheelFrom?jade:owned?cyan:unknown;
                glow(x,y,108,108,fighting?warning:tone,chosen?.68f:.2f);
                icon(Wheel::skills,x,y,chosen?76:65,tone);
                if(owned)icon(equipped,x,y,chosen?44:36,chosen?gold:white);
                else textAt(x-5,y-10,equipped==Wheel::launch?"-":"?",17,tone);
            }
            textAt(179,291,std::format("{} / 12",total),21,white);
            textAt(173,323,"EQUIPPED",15,dim);
            textAt(182,358,std::format("Slot {:02}",wheelSlot+1),16,gold);
            textAt(445,111,picking?"Choose ability":moving?"Move to slot":"Abilities",19,picking?gold:white);
            int first=std::clamp(id-3,0,Wheel::skills-7);
            for(int i=first;i<first+7;i++){
                float y=170+49*(i-first);
                bool focus=id==i,owned=wheel_owned(i);
                Color tint=focus?gold:owned?white:unknown;
                if(focus){glow(536,y+9,301,63,gold,.19f);filament(433,y+32,221,gold);}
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
                constexpr const char* tips[]={"Heal over time","Charge a heal","Gain a barrier","Attack to recover","Cast faster"};
                for(int i=0;i<5;i++){
                    textAt(710,373+32*i,Regen::nameOf(Regen::Element(i)),14,cyan);
                    textAt(800,373+32*i,tips[i],14,white);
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
            textAt(57,573,fighting?combatMessage:!feedback.empty()?feedback:!wheel_owned(id)?
                (id==Wheel::launch?"Reserved for a future ability.":"Unlock this ability first."):
                id==11?"Launch stays equipped. Swap it with another slot.":moving?"Choose the destination slot.":skill.name,15,fighting?warning:gold);
            textAt(57,618,picking?"D-pad    Browse        A    Equip or swap":moving?"D-pad    Choose slot        A    Swap":"D-pad    Choose slot        A    Browse",15,white);
            textAt(563,618,picking || moving?"B    Cancel":"X    Move slot          B    Back",15,white);
            textAt(857,618,"LB / RB   Tabs",14,dim);

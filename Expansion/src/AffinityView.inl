            moonwell(width,height,scale,true);
            label(57,26,"G E N E S I S     /     A F F I N I T I E S",cyan);
            label(595,26,"LB    Ability Wheel",dim);
            label(838,26,"Debugger    RB",dim);
            filament(57,63,916,cyan);
            label(58,78,"BASE ABILITY",dim);
            label(222,78,"ELEMENTAL VARIANTS",dim);
            if(fighting)label(424,78,"Light grey   Owned       Dark grey   Locked",known);
            label(800,78,"Equipped",fighting?known:jade);
            leaf(784,91,fighting?warning:jade,.62f);
            constexpr Color locked{.54f,.56f,.58f,1},missing{.41f,.43f,.45f,1};
            const int selected=shopTab-1;
            int visibleRow=0;
            for(int w=0;w<=Forge::weaponCount;++w){
                if(!affinity_visible(w))continue;
                const bool recovery=w==Forge::weaponCount;
                float y=106+32*visibleRow++;
                bool base=recovery?owns_regenerate():owns_weapon(w);
                if(base)for(int id=0;id<int(std::size(wheelSkills));++id){
                    if(wheelSkills[id].weapon!=w)continue;
                    U::GUI::set_color(icon_tint(id,white));
                    U::GUI::DrawTexture_1({31,y+6,26,26},wheel_glyph(id));
                    U::GUI::set_color(white);
                    break;
                }
                const int columns=recovery?int(Regen::Count):1+genesis::variants(w);
                for(int i=0;i<columns;++i){
                    float x=63+155*i;
                    bool focus=w==selected && i==shopRow;
                    bool available=base && (recovery?forge.ownsRecovery(Regen::fromColumn(i)):forge.unlocked(w,i));
                    bool equipped=available && i==(recovery?regen.column():arsenal.slot[w]);
                    if(focus)selection(x-3,y+2,141,32);
                    if(fighting && (focus || equipped))emberGlow(x+65,y+21,165);
                    if(equipped){
                        if(!focus || fighting)leaf(x+3,y+21,fighting?warning:jade,.53f);
                        filament(x+14,y+32,103,fighting?warning:jade);
                    }
                    auto name=recovery?(i?Regen::nameOf(Regen::fromColumn(i)):"Regenerate"):genesis::weapons[w][i].name;
                    label(x+12,y+8,name,fighting?(available?known:unknown):!base?missing:!available?locked:equipped?jade:focus?white:cyan);
                }
            }
            if(!forge.enabled && shopTab){
                label(59,184,"REGENERATE",dim);
                label(244,184,"BASE EFFECT",dim);
                label(692,184,"AVAILABILITY",dim);
                filament(57,207,916,dim);
                for(int column=0;column<Regen::Count;++column){
                    const auto mode=Regen::fromColumn(column);
                    const float y=221+40*column;
                    const bool focus=shopRow==column;
                    if(focus)selection(57,y-5,916,36);
                    label(72,y,Regen::nameOf(mode),column?dim:focus?white:cyan);
                    const char* effect=mode==Regen::Base?"Heal using the original Regenerate spell.":
                        Regen::description(mode);
                    label(244,y,effect,focus?white:dim);
                    label(692,y,column?"Disabled":"Available",column?dim:white);
                }
            }
            filament(57,474,916,dim);
            if(!shopTab){label(59,492,"Equip a weapon or Regenerate on the ability wheel.",dim);}
            else if(shopTab==recoveryTab){
                auto mode=Regen::fromColumn(shopRow);
                const bool available=owns_regenerate() && forge.ownsRecovery(mode);
                U::GUIStyle::set_fontSize(style,20);
                label(59,492,std::format("{} Regenerate",Regen::nameOf(mode)),white);
                U::GUIStyle::set_fontSize(style,14);
                label(59,527,!available?"Locked":mode==regen.kind?"Equipped   /   Ground cast only":fighting?"Owned   /   Ground cast only":"Available   /   Ground cast only",fighting?(available?known:unknown):available?jade:gold);
                label(443,491,Regen::description(mode),cyan);
                if(mode!=Regen::Lightning && mode!=Regen::Wind)label(443,519,"Normal Regenerate energy cost.",dim);
                if(mode==Regen::Lightning)label(443,519,talents.has(5,10) && talent_bound(5)?
                    "Normal cost. Gain 0.08 energy on attack or 0.3 on hit (Conductor).":
                    "Normal cost. Gain 0.08 energy on attack or 0.2 on hit.",dim);
                label(59,562,fighting?"Leave combat to switch elemental variants.":!feedback.empty()?feedback:!available?recovery_hint():
                    hollow()?"The Hollow skull blocks casting.":"Switching modes ends your current aura.",fighting?warning:gold);
            }else{
                auto& item=genesis::weapons[selected][shopRow];
                bool base=owns_weapon(selected),owned=forge.unlocked(selected,shopRow);
                U::GUIStyle::set_fontSize(style,20);
                label(59,492,item.name,white);
                U::GUIStyle::set_fontSize(style,14);
                label(59,527,!base?"Base ability required":!owned?"Locked":arsenal.slot[selected]==shopRow?"Equipped":fighting?"Owned":"Available",fighting?(base && owned?known:unknown):base && owned?jade:gold);
                variant_details(selected,item,443,491);
                if(fighting)label(59,562,"Leave combat to switch elemental variants.",warning);
                else if(!feedback.empty())label(59,562,feedback,gold);
                else if(!base)label(59,562,"Unlock this ability to equip its variants.",gold);
                else if(!owned)label(59,562,forge.randomized?"Find this variant in the world.":"Visit Twillen to unlock this variant.",gold);
            }
            filament(57,604,916,dim);
            label(59,620,fighting?"D-pad   Inspect":"D-pad   Move         A   Equip",white);
            label(605,620,"LB / RB   Screens           B   Back",white);

            moonwell(width,height,scale,true);
            label(57,26,"G E N E S I S     /     A F F I N I T I E S",cyan);
            label(595,26,"LB    Inventory",dim);
            label(838,26,"Debugger    RB",dim);
            filament(57,63,916,cyan);
            label(58,78,"BASE WEAPON",dim);
            label(222,78,"ELEMENTAL VARIANTS",dim);
            label(800,78,"Equipped",jade);
            leaf(784,91,jade,.62f);
            constexpr Color locked{.54f,.56f,.58f,1},missing{.41f,.43f,.45f,1};
            const int selected=shopTab-1;
            for(int w=0;w<Forge::weaponCount;++w){
                float y=119+58*w;
                bool base=owns_weapon(w);
                for(int i=0;i<=genesis::variants(w);++i){
                    float x=63+155*i;
                    bool focus=w==selected && i==shopRow;
                    bool available=base && forge.unlocked(w,i);
                    bool equipped=available && i==arsenal.slot[w];
                    if(focus)selection(x-3,y,141,43);
                    if(equipped){
                        if(!focus)leaf(x+3,y+21,jade,.53f);
                        filament(x+14,y+38,103,jade);
                    }
                    label(x+12,y+8,genesis::weapons[w][i].name,!base?missing:!available?locked:equipped?jade:focus?white:cyan);
                }
            }
            filament(57,474,916,dim);
            auto& item=genesis::weapons[selected][shopRow];
            bool base=owns_weapon(selected),owned=forge.unlocked(selected,shopRow);
            U::GUIStyle::set_fontSize(style,20);
            label(59,492,item.name,white);
            U::GUIStyle::set_fontSize(style,14);
            label(59,527,!base?"Base ability required":!owned?"Locked":arsenal.slot[selected]==shopRow?"Equipped":"Available",base && owned?jade:gold);
            variant_details(selected,item,443,491);
            if(!feedback.empty())label(59,562,feedback,gold);
            else if(!base)label(59,562,"Unlock this ability to equip its variants.",gold);
            else if(!owned)label(59,562,forge.randomized?"Find this variant in the world.":"Visit Twillen to unlock this variant.",gold);
            filament(57,604,916,dim);
            label(59,620,"D-pad   Move         A   Equip",white);
            label(605,620,"LB / RB   Screens           B   Back",white);

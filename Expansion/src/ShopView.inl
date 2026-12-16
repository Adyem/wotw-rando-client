            moonwell(width,height,scale,true);
            label(57,26,merchant?"T W I L L E N     /     WORKSHOP":"G E N E S I S     /     AFFINITIES",cyan);
            label(649,26,std::format("{} Spirit Light      /      {} ore finds",light_balance(),talents.discoveries.size()),gold);
            int first=merchant && talents.enabled?0:1;
            for(int i=first;i<=(forge.enabled?5:0);i++){
                float x=57+(i-first)*154;
                label(x,82,i==0?"Lessons":genesis::treeNames[i-1],i==shopTab?white:dim);
                filament(x,110,140,i==shopTab?cyan:dim);
            }
            int cost=0;
            if(shopTab==0){
                cost=Forge::lesson(shopRow);
                for(int i=0;i<8;i++){
                    float y=133+i*45;
                    if(i==shopRow)selection(57,y,444,40);
                    label(72,y+7,genesis::lessons[i].name,i==shopRow?white:dim);
                    label(338,y+7,talents.trained(i)?"Learned":std::format("{} Light",Forge::lesson(i)),talents.trained(i)?jade:gold);
                }
                label(543,158,genesis::treeNames[shopRow],cyan);
                label(543,220,genesis::lessons[shopRow].tip,white);
                label(543,275,"Active while its talent is selected.",dim);
                label(543,333,talents.has(shopRow,talents.lessonNode(shopRow))?"Talent selected":"Talent currently unselected",gold);
                label(543,404,std::format("{} of 22 map points found",talents.budget()),dim);
            }else{
                int w=shopTab-1;
                for(int i=0;i<=genesis::variants(w);i++){
                    float y=132+61*i;
                    bool focus=shopRow==i,owned=forge.unlocked(w,i);
                    if(focus)selection(57,y,442,56);
                    label(75,y+15,genesis::weapons[w][i].name,focus?white:dim);
                    label(341,y+15,arsenal.slot[w]==i?"Equipped":owned?"Owned":
                        !merchant || forge.randomized?"Locked":std::format("{} Light",Forge::price(i)),owned?jade:gold);
                }
                auto& item=genesis::weapons[w][shopRow];
                auto owned=forge.unlocked(w,shopRow);
                cost=owned?0:Forge::price(shopRow);
                label(545,160,forge.randomized?"WORLD DISCOVERY":"VARIANT FORGE",cyan);
                U::GUIStyle::set_fontSize(style,21);
                label(545,204,item.name);
                U::GUIStyle::set_fontSize(style,14);
                if(item.element==Affinity::Radiant){
                    const char* wait=lingering(Weapon(w))?"2.65s":"3s";
                    const char* effect=w==int(Weapon::Hammer)?"2.5x damage and a burst":"4x damage";
                    label(545,248,std::format("{} after {} for {}.",w==int(Weapon::Arc)?"Charge to seal. Hit":"Seal on hit. Hit",wait,effect),dim);
                    label(545,276,"Early hits from any weapon reset the timer.",cyan);
                }else label(545,248,item.detail,dim);
                label(545,312,std::format("Base ability    /    {}",owns_weapon(w)?"Unlocked":"Required"),owns_weapon(w)?jade:gold);
                if(!owned){
                    if(forge.randomized)label(545,350,"Find this affinity in the world.",gold);
                    else{
                        label(545,350,std::format("Ore discoveries    /    {} required",Forge::discoveries(shopRow)),dim);
                        label(545,388,merchant?std::format("Price    /    {} Spirit Light",cost):"Visit Twillen to purchase.",gold);
                    }
                }else label(545,350,"Free to equip",jade);
            }
            filament(58,509,916,dim);
            label(59,537,shopConfirm?std::format("Spend {} Spirit Light?  A confirms.",cost):feedback,shopConfirm?gold:white);
            label(59,605,"LB / RB   Page      D-pad   Choose",cyan);
            label(550,605,"A   Apply       B   Cancel or close",white);
            label(59,638,"Keyboard     Q / E     Arrows     Enter     Escape",dim);

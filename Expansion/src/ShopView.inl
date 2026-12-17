            moonwell(width,height,scale,true);
            label(57,26,merchant?"T W I L L E N     /     WORKSHOP":"G E N E S I S     /     AFFINITIES",cyan);
            label(649,26,std::format("{} Spirit Light      /      {} ore finds",light_balance(),talents.discoveries.size()),gold);
            int first=merchant && talents.enabled?0:1;
            for(int i=first;i<=(forge.enabled?Forge::weaponCount:0);i++){
                float x=57+(i-first)*(first?102:92);
                label(x,82,i==0?"Lessons":genesis::weapons[i-1][0].name,i==shopTab?white:dim);
                filament(x,110,first?96:86,i==shopTab?cyan:dim);
            }
            int cost=0;
            if(shopTab==0){
                cost=Forge::lesson(shopRow);
                for(int i=0;i<8;i++){
                    float y=133+i*45;
                    if(i==shopRow)selection(57,y,444,40);
                    label(72,y+7,genesis::lessons[i].name,fighting?(talents.trained(i)?known:unknown):i==shopRow?white:dim);
                    label(338,y+7,talents.trained(i)?"Learned":std::format("{} Light",Forge::lesson(i)),talents.trained(i)?jade:gold);
                }
                const auto& skill=genesis::node(shopRow,talents.lessonNode(shopRow));
                const std::string tip=skill.tip;
                const auto split=tip.find('\n');
                label(543,146,std::format("{}    /    {}",genesis::treeNames[shopRow],skill.name),cyan);
                label(543,192,"Base talent",dim);
                label(543,220,tip.substr(0,split),white);
                if(split!=std::string::npos)label(543,248,tip.substr(split+1),white);
                label(543,296,"Twillen's bonus",jade);
                label(543,324,genesis::lessons[shopRow].tip,white);
                label(543,382,lesson_status(shopRow),gold);
                label(543,422,shopRow==7?"Seeker uses separate exploration points.":
                    std::format("{} of 22 map points found",talents.budget()),dim);
            }else{
                int w=shopTab-1;
                const bool base=owns_weapon(w);
                const bool offerTorch=w==int(Weapon::Torch) && !base && !forge.randomized;
                for(int i=0;i<=genesis::variants(w);i++){
                    float y=132+61*i;
                    bool focus=shopRow==i,owned=forge.unlocked(w,i);
                    if(focus)selection(57,y,442,56);
                    if(fighting && (focus || arsenal.slot[w]==i))emberGlow(175,y+28,241);
                    label(75,y+15,genesis::weapons[w][i].name,fighting?(base && owned?known:unknown):base && focus?white:dim);
                    label(341,y+15,offerTorch && !i?"100 Light":!base?"Unavailable":arsenal.slot[w]==i?"Equipped":owned?"Owned":
                        !merchant || forge.randomized?"Locked":std::format("{} Light",Forge::price(i)),fighting?(base && owned?known:unknown):!base?dim:owned?jade:gold);
                }
                auto& item=genesis::weapons[w][shopRow];
                auto owned=forge.unlocked(w,shopRow);
                cost=offerTorch && !shopRow?Forge::torchPrice:owned?0:Forge::price(shopRow);
                label(545,160,forge.randomized?"WORLD DISCOVERY":"VARIANT FORGE",cyan);
                U::GUIStyle::set_fontSize(style,21);
                label(545,204,item.name);
                U::GUIStyle::set_fontSize(style,14);
                variant_details(w,item,545,248);
                label(545,312,std::format("Base ability    /    {}",base?"Unlocked":"Required"),base?jade:gold);
                if(!owned){
                    if(forge.randomized)label(545,350,"Find this affinity in the world.",gold);
                    else{
                        int required=Forge::discoveries(shopRow);
                        label(545,350,std::format("Gorlek Ore found    /    {}    ({} required)",talents.discoveries.size(),required),
                            int(talents.discoveries.size())>=required?jade:gold);
                        label(545,388,merchant?std::format("Price    /    {} Spirit Light",cost):"Visit Twillen to purchase.",gold);
                    }
                }else if(offerTorch)label(545,350,"Unlock permanently for 100 Spirit Light.",gold);
                else if(base)label(545,350,"Free to equip",jade);
                else label(545,350,"Unlock the original ability to equip it.",dim);
            }
            filament(58,509,916,dim);
            label(59,537,fighting?combatMessage:shopConfirm?std::format("Spend {} Spirit Light?  A confirms.",cost):feedback,fighting?warning:shopConfirm?gold:white);
            label(59,605,"LB / RB   Page      D-pad   Choose",cyan);
            label(550,605,fighting?"Read only       B   Close":"A   Apply       B   Cancel or close",white);
            label(59,638,fighting?"Keyboard     Q / E     Arrows     Escape":"Keyboard     Q / E     Arrows     Enter     Escape",dim);

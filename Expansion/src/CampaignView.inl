    void draw_campaign(float width,float height){
        auto old=U::GUI::get_matrix();
        float scale=std::min(width/1030.f,height/680.f);
        auto m=old;m.m00=m.m11=scale;m.m03=(width-1030*scale)*.5f;m.m13=(height-680*scale)*.5f;
        U::GUI::set_matrix(m);
        auto* style=U::GUISkin::get_label(U::GUI::get_skin());
        int size=U::GUIStyle::get_fontSize(style);
        constexpr Color cyan{.31f,.91f,1,1},dim{.58f,.78f,.89f,1},gold{1,.8f,.39f,1};
        moonwell(width,height,scale,campaign.skullCursor>=0 || campaign.page || browser.browsing || seedEditor.open);
        auto& c=campaign;
        U::GUIStyle::set_fontSize(style,15);
        U::GUIStyle::set_fontSize(style,18);
        label(83,46,campaign.skullCursor>=0?"Skulls":switchPrompt?"Switch campaigns":"Begin a new journey",white);
        U::GUIStyle::set_fontSize(style,15);
        if(review::requested)label(496,49,"TEST COPY   /   Disposable saves",gold);
        label(820,49,std::format("SAVE   {:02}",campaignSlot+1),gold);
        filament(65,91,900,cyan);leaf(515,91,cyan,.9f);
        if(c.skullCursor>=0){
            draw_skulls(c.skulls,c.skullCursor,false);
        }else if(switchPrompt){
            label(83,159,standardStart?"Start a standard game":"This slot contains a standard save.",gold);
            label(83,212,"Ori must restart to turn off the randomizer.",white);
            label(83,250,"Existing campaigns stay in their own slots.",dim);
            label(83,314,standardStart?"Your choices carry over to the Start button.":"Your standard save will be highlighted.",cyan);
            label(83,426,campaignHint,gold);
            label(83,591,"A   Restart in standard mode       B   Back",white);
        }else if(seedEditor.open){
            auto& e=seedEditor;
            if(auto* ev=U::Event::get_current();ev && U::Event::get_type(ev)==app::EventType__Enum::KeyDown){
                auto ch=U::Event::get_character(ev);
                if(ch>=32 && ch<127)e.type(char(ch));
            }
            label(83,111,setupPanel.naming?"TEMPLATE NAME":"RANDOMIZER SEED",gold);
            label(830,111,std::format("{} / 32",e.draft.size()),dim);
            filament(81,191,871,cyan);
            for(int i=0;i<int(e.draft.size());i++)label(100+25*i,157,e.draft.substr(i,1),e.replace?gold:white);
            if(!e.replace && e.draft.size()<e.limit)rect(100+25*e.draft.size(),182,12,2,cyan);
            label(83,202,e.replace?"Typing replaces the selected text.":!e.valid(e.draft)?"Enter text without spaces at either end.":"Uppercase and lowercase are different.",dim);
            for(int i=0;i<70;i++){
                float x=82+88*(i%10),y=242+44*(i/10);
                glow(x+39,y+18,125,55,cyan,i==e.pos?.65f:.13f);
                if(i==e.pos)filament(x,y+36,78,gold);
                label(x+(i==69?15:32),y+5,i==69?"Space":std::string(1,e.keys[i]),i==e.pos?gold:white);
            }
            label(65,586,"D-pad   Move     A   Add     LB   Delete",cyan);
            label(555,586,"RB / Enter   Done       B / Esc   Cancel",dim);
        }else if(browser.browsing){
            auto& groups=genesis::spawnRegions();
            auto& group=groups[browser.region];
            auto& list=group.locations;
            label(65,111,"STARTING LOCATION",gold);
            label(370,111,"<    "+group.name+"    >",cyan);
            label(815,111,std::format("Region  {} / {}",browser.region+1,groups.size()),dim);
            int first=browser.location/8*8;
            for(int i=first;i<std::min(first+8,int(list.size()));i++){
                float y=155+47*(i-first);
                if(browser.location==i)selection(65,y,900,42);
                std::string name=list[i];
                if(browser.region)name=name.substr(name.find('.')+1);
                if(name=="Random")name="Random teleporter";
                if(name=="FullyRandom")name="Random location";
                label(83,y+8,name,browser.location==i?white:dim);
                if(list[i]==c.spawnName())label(800,y+8,"Selected",gold);
            }
            label(65,584,"Left / right   Region       LB / RB   Page",cyan);
            label(496,584,"A   Choose       B   Cancel",white);
            label(832,584,std::format("{} / {}",browser.location+1,list.size()),gold);
            label(65,619,c.spawnSupport()?"Spawn support enabled. Some starts require different logic.":"If a route fails, try Spawn support on the Presets tab.",dim);
        }else if(setupPanel.mode!=SetupPanel::Closed){
            auto& panel=setupPanel;
            auto wide=[](float x,float y,const std::string& value,Color color){
                U::GUI::set_color(color);
                U::GUI::Label_1({x,y,880,29},il2cpp::string_new(value));
            };
            label(83,111,panel.title,gold);
            int focus=panel.cursor;
            std::string tip=panel.message;
            int first=focus/8*8;
            auto draw=[&](int i,std::string name,std::string value="",bool enabled=true){
                if(i<first || i>=first+8)return;
                float y=151+46*(i-first);
                if(focus==i)selection(65,y,900,42);
                Color muted{.39f,.48f,.57f,1};
                if(value.empty())wide(83,y+8,name,!enabled?muted:focus==i?white:dim);
                else label(83,y+8,name,!enabled?muted:focus==i?white:dim);
                if(!value.empty())label(573,y+8,value.substr(0,38),enabled?cyan:muted);
            };
            auto toggle=[](bool on){return on?"On":"Off";};
            int total=0;
            if(panel.mode==SetupPanel::Feature){
                int h=panel.feature;
                auto fields=panel.fields(h);
                bool on=c.header[h];
                draw(total++,h==SetupPanel::launch?"Use fragments":"Enabled",toggle(on));
                for(int index:fields){
                    auto& p=genesis::parameters[index];
                    auto v=c.values[index];
                    draw(total++,p.label,p.kind==genesis::Kind::Switch?toggle(v):std::format("<   {}{}   >",v,p.kind==genesis::Kind::Chance?"%":""),on);
                }
                if(tip.empty() && h==SetupPanel::launch && on){
                    int placed=c.values[fields[0]],needed=c.values[fields[1]];
                    tip=needed>placed?"Place more fragments or lower the required amount.":
                        std::format("Find {} of {} fragments to unlock Launch. You can leave {} behind.",needed,placed,placed-needed);
                }
                if(tip.empty())tip=genesis::headerInfo[h].hint;
            }else if(panel.mode==SetupPanel::Group){
                for(auto id:panel.rows(panel.group)){
                    if(id<100){
                        auto& entry=genesis::headerInfo[id];
                        if(total==focus)tip=entry.hint;
                        draw(total++,entry.label,std::string(toggle(c.header[id]))+(panel.fields(id).empty()?"":"     >"));
                    }else if(id>=200)draw(total++,genesis::tricks[id-200],toggle(c.trick[id-200]));
                    else{
                        const char* names[]={"Logic difficulty","Starting location","Randomize doors","All wisps","All trees","All quests","Relic count","Relic chance","Disable logic filter"};
                        std::string values[]={genesis::logicNames[c.logic],c.spawnName(),toggle(c.doors),toggle(c.wisps),toggle(c.trees),toggle(c.quests),
                            std::to_string(c.relics),std::to_string(c.relicChance)+"%",toggle(c.disableFilter)};
                        draw(total++,names[id-100],values[id-100]);
                    }
                }
            }else{
                auto list=panel.menu();
                for(auto& text:list){
                    if(panel.mode==SetupPanel::Library && total>=2)draw(total++,text,panel.library.entries.contains(text)?"Personal":"Built-in");
                    else draw(total++,text);
                }
                if(tip.empty() && panel.mode==SetupPanel::Library)tip="Save settings without the seed or progress. An asterisk marks a modified template.";
                if(tip.empty() && panel.mode==SetupPanel::Preview)
                    tip=std::format("{} / {}    {} changes    Your seed stays the same.",genesis::difficulties[panel.preview.difficulty],
                        panel.preview.shuffle?genesis::logicNames[panel.preview.logic]:"Standard",panel.changes.size());
            }
            label(834,111,std::format("{} / {}",focus+1,total),dim);
            wide(83,527,tip,gold);
            wide(65,588,panel.mode==SetupPanel::Library?"A   Choose      Right   Preview / manage      LB / RB   Page      B   Back":
                panel.mode<=SetupPanel::Feature?"D-pad   Adjust      A   Choose      B   Back      Changes take effect immediately":
                "D-pad   Choose      LB / RB   Page      A   Select      B   Back",cyan);
        }else if(c.page){
            const char* tabs[]={"World","Logic tricks","Features","Presets","Groups","Map","Controls"};
            static_assert(std::size(tabs)==genesis::Campaign::pageCount);
            for(int i=0;i<genesis::Campaign::pageCount;i++){
                label(65+130*i,107,tabs[i],i+1==c.page?white:dim);
                filament(65+130*i,138,110,i+1==c.page?cyan:dim);
            }
            const char* world[]={"Logic difficulty","Spawn","Randomize doors","All wisps","All trees","All quests","Relic count","Relic chance","Disable logic filter"};
            int first=c.option/8*8;
            for(int i=first;i<std::min(first+8,c.count());i++){
                float y=155+(c.page==4?42:47)*(i-first);
                if(c.option==i)selection(65,y,900,c.page==4?39.f:42.f);
                if(c.page==4){
                    const char* names[]={"Full Bonus","Glitches","Gorlek","Moki","Quality of Life","Random Spawn","Spawn support","Undo last preset"};
                    const char* hints[]={"Extra jumps, dashes and weapon upgrades","Enable all 31 movement and combat tricks","Advanced routes and Quality of Life","Beginner routes, sword start and no quests","Skip cutscenes, auto-plant and refill at wells","Start at a random teleporter","Open key paths, add teleporters and refills","Restore prior logic, spawn and modifiers"};
                    label(83,y+8,names[i],i==7?gold:white);
                    label(422,y+8,hints[i],dim);
                    continue;
                }
                if(c.page==6 || c.page==7){
                    const auto& p=c.page==6?genesis::mapOptions[i]:genesis::playOptions[i];
                    int value=c.page==6?c.mapValues[i]:c.playValues[i];
                    if(c.page==6 && c.talents && i+1==std::size(genesis::mapOptions)){
                        label(83,y+8,p.name,dim);label(570,y+8,"Requires Secret in Seeker",dim);continue;
                    }
                    bool disabled=c.page==6 && i==2 && c.disableFilter;
                    label(83,y+8,p.name,disabled?dim:white);
                    label(disabled?570:830,y+8,disabled?"Disabled by world logic filter":
                        p.max==1?std::string(value?"On":"Off"):std::format("{}%",value),disabled?dim:cyan);
                    continue;
                }
                if(c.page==5){
                    label(83,y+8,SetupPanel::labels[i],white);
                    label(535,y+8,SetupPanel::summary(c,i),cyan);
                    continue;
                }
                label(83,y+8,c.page==1?world[i]:c.page==2?genesis::tricks[i]:genesis::headerInfo[i].label,white);
                auto toggle=[](bool on){return on?"On":"Off";};
                std::string value;
                if(c.page==1){
                    switch(i){
                        case 0:value=genesis::logicNames[c.logic];break;
                        case 1:value=c.spawnName();label(300,y+8,"A   Browse",gold);break;
                        case 2:value=toggle(c.doors);break;
                        case 3:value=toggle(c.wisps);break;
                        case 4:value=toggle(c.trees);break;
                        case 5:value=toggle(c.quests);break;
                        case 7:value=c.relicChance?std::to_string(c.relicChance)+"%":"Off";break;
                        case 8:value=toggle(c.disableFilter);break;
                        case 6:value=c.relics?std::to_string(c.relics):"Off";break;
                    }
                }else value=toggle(c.page==2?c.trick[i]:c.header[i]);
                if(c.page==3 && !SetupPanel::fields(i).empty())value+="   >";
                label(589,y+8,value,cyan);
            }
            if(c.page==4){
                label(83,507,browser.feedback.empty()?"Presets add to your current settings.":browser.feedback,cyan);
                label(585,507,std::format("{}   /   {}",genesis::logicNames[c.logic],c.spawnName()),gold);
            }
            if(c.page==1 || c.page==3 || c.page==5){
                const char* warning=c.setupWarning();
                if(*warning)label(83,531,warning,gold);
                else if(c.page==3){
                    {
                        const int index=c.option;
                        const std::string_view key=genesis::headers[index];
                        const char* hint=genesis::headerInfo[index].hint;
                        if(c.talents && index==genesis::utilityHeader)hint="Twillen sells 5 of the 27 combat points and Water Breath.";
                        if(c.talents && key=="fragment_overflow")hint="With General Utility's Overflow, life and energy fragments refill both resources.";
                        label(83,531,hint,dim);
                    }
                }
                else if(c.page==1 && c.option==0)
                    label(83,531,"Sets which moves the seed can require to reach items.",dim);
            }
            if(c.page>=6)label(83,531,"These settings apply only to this world.",dim);
            label(65,588,c.page==4 || c.page==5?"LB / RB   Page       A   Choose       B   Return":"LB / RB   Page      D-pad   Adjust      B   Return",cyan);
            label(826,588,std::format("{} / {}",c.option+1,c.count()),gold);
        }else{
            const char* names[]={"Game difficulty","Randomizer","Talent trees","Elemental weapons","Seed","Roll new seed","Randomizer options","Skulls","Combat lock","Start game"};
            std::vector<int> order{0,1,2,3};
            if(c.shuffle)order.insert(order.end(),{4,5,6});
            order.insert(order.end(),{7,8});
            if(c.shuffle)order.insert(order.end(),{10,11,12,13,14});
            order.insert(order.end(),{15,9});
            int current=int(std::find(order.begin(),order.end(),c.row)-order.begin());
            int first=std::clamp(current-7,0,std::max(0,int(order.size())-10));
            for(int index=first;index<std::min(first+10,int(order.size()));++index){
                int i=order[index];
                float y=103+(index-first)*45;
                bool focus=c.row==i;
                if(focus)selection(65,y,473,44);
                label(83,y+10,i>=10?SetupPanel::labels[i-10]:names[i],focus?white:dim);
                if(i>=10){
                    auto info=i==15?setupPanel.templateName(c):SetupPanel::summary(c,i-10);
                    label(297,y+10,info.substr(0,23)+"  >",cyan);
                    continue;
                }
                if(i==7)label(355,y+10,std::format("{} active",c.skulls.count()),gold);
                else if(i==4){
                    if(!c.typedDigits.empty() || !c.textSeed.empty()){
                        const auto& value=c.editing?c.typedDigits:c.textSeed;
                        label(265,y+10,value.size()>15?value.substr(0,14)+"...":value,c.editing?gold:cyan);
                        continue;
                    }
                    if(!c.editing){label(355,y+10,c.seedValue(),white);continue;}
                    auto digits=std::format("{:09}",c.seed);
                    for(int d=0;d<9;d++){
                        label(355+d*17,y+10,digits.substr(d,1),c.editing && d==c.digit?gold:white);
                        if(c.editing && d==c.digit)rect(355+d*17,y+35,10,2,gold);
                    }
                }else label(355,y+10,i==0?genesis::difficulties[c.difficulty]:i==1?(c.shuffle?"On":"Off"):i==2?(c.talents?"On":"Off"):i==3?(c.elements?"On":"Off"):i==8?(c.combatLock?"On":"Off"):">",cyan);
            }
            leaf(560,141,gold);
            label(600,129,std::format("World settings     {} / {}",current+1,order.size()),gold);
            filament(552,162,326,gold);
            label(600,184,c.talents?"22 map points and 5 shrine points.":"Classic Spirit Shards and slots.",white);
            if(c.talents)label(600,219,"Seeker earns separate exploration points.",dim);
            label(600,285,!c.elements?"Original weapons only.":c.shuffle?"Find elemental variants in the world.":"Buy variants at Twillen's workshop.",white);
            label(600,353,c.shuffle?std::format("Logic    /    {}",genesis::logicNames[c.logic]):"Original world layout",cyan);
            label(600,417,sharedWorld()?(c.shuffle?"Start loads the seed here.":genesis::unified()?"Standard world. Randomizer off.":"Standard games restart Ori."):c.shuffle?"Start restarts Ori in randomizer mode.":"Settings apply to this save.",gold);
            if(c.row==8 && campaignHint.empty()){
                label(600,467,"Lock builds and variants in combat.",gold);
                label(600,499,"The ability wheel stays available.",dim);
            }
            else if(c.row==9 && campaignHint.empty() && *c.setupWarning())label(600,467,c.setupWarning(),gold);
            else if(c.row==7 && campaignHint.empty()){
                label(600,467,"Stack optional challenges.",gold);
                label(600,499,"Locked after creation. Debugger only.",dim);
            }
            else if(c.row==0 && campaignHint.empty()){
                label(600,467,"Changes combat and hazard damage.",dim);
                if(c.shuffle)label(600,499,"Hard also affects seed generation.",dim);
            }
            else if(c.editing && c.typedDigits.empty()){
                label(600,467,"Seed to generate",dim);
                label(600,492,c.seedValue(),white);
            }
            else if((!c.textSeed.empty() || !c.typedDigits.empty()) && c.shuffle && campaignHint.empty()){
                const auto& value=c.editing?c.typedDigits:c.textSeed;
                label(600,467,value.substr(0,16),white);
                if(value.size()>16)label(600,492,value.substr(16),white);
            }else label(600,467,campaignHint,dim);
            label(65,591,c.editing?(c.typedDigits.empty()?"D-pad   Edit digits     Type to replace":"Backspace   Delete last digit"):"D-pad   Choose        A   Select",cyan);
            label(605,591,c.editing?"A / Enter   Apply      B / Esc   Cancel":c.row==4?"RB / E   Text seed      B   Back":"B   Back        Enter   Select",dim);
        }
        filament(65,561,900,cyan);leaf(515,561,cyan,.72f);
        U::GUIStyle::set_fontSize(style,size);U::GUI::set_matrix(old);
    }

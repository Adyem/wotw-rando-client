    struct SetupPanel {
        enum Mode {Closed, Group, Feature, Library, Preview, Confirm};
        enum Action {Save, Copy, Rename, Overwrite, Delete};
        Mode mode=Closed;
        Action action=Save;
        int group=-1,feature=-1,cursor=0,parent=0,libraryCursor=0;
        bool naming=false;
        genesis::Campaign preview;
        genesis::templates::Library library;
        std::optional<genesis::Campaign> undo;
        std::string message,title,selected,active,priorName;
        std::vector<std::string> changes;
        genesis::templates::Json activeData,priorData;
        static constexpr const char* labels[]={"Start and logic","Goals","Launch Fragments","Items and upgrades","Travel and shortcuts","Templates"};
        static constexpr int launch=genesis::templates::fragments;
        static constexpr int worldBase=100,trickBase=200;
        // Old templates can express the same goal as a header or a generator
        // goal. Read both, then write just the selected goal when it changes.
        static void mergeGoal(genesis::Campaign& c,int id){
            if(id>=103 && id<=105){
                constexpr int aliases[]={48,43,30};
                bool* goals[]={&c.wisps,&c.trees,&c.quests};
                auto& header=c.header[aliases[id-103]];
                *goals[id-103]|=header;header=false;
            }else if((id==106 || id==107) && c.header[34]){
                for(size_t i=0;i<std::size(genesis::parameters);++i){
                    auto& p=genesis::parameters[i];
                    if(p.header!=34)continue;
                    if(std::string_view(p.key)=="relic_count")c.relics=c.values[i];
                    else c.relicChance=c.values[i];
                }
                if(c.relics)c.relicChance=0;
                c.header[34]=false;
            }
        }
        static genesis::Campaign displayGoals(genesis::Campaign c){
            for(int id:{103,104,105,106})mergeGoal(c,id);
            return c;
        }
        static const std::vector<int>& rows(int id){
            static const auto groups=[]{
                std::array<std::vector<int>,5> g;
                g[0]={100,101,0,39,108};
                for(int i=0;i<int(std::size(genesis::tricks));i++)g[0].push_back(trickBase+i);
                g[1]={103,104,105,106,107,17,21,3,16};
                g[2]={launch};
                g[4]={102,40,41,18,29,1,2,10,19,20,22,23,24,25,26,27,38};
                for(int i=0;i<int(std::size(genesis::headers));i++){
                    if(i==34 || i==48 || i==43 || i==30)continue;
                    bool found=false;
                    for(auto& list:g)if(std::find(list.begin(),list.end(),i)!=list.end())found=true;
                    if(!found)g[3].push_back(i);
                }
                return g;
            }();
            return groups.at(id);
        }
        static std::vector<int> fields(int header){
            std::vector<int> result;
            for(int i=0;i<int(std::size(genesis::parameters));i++)if(genesis::parameters[i].header==header)result.push_back(i);
            return result;
        }
        static std::string summary(const genesis::Campaign& c,int id){
            if(id==0)return std::string(genesis::logicNames[c.logic])+" / "+(c.customSpawn.empty() && c.spawn==0?"Marsh":c.spawnName());
            if(id==2){
                if(!c.header[launch])return "Off";
                auto p=fields(launch);
                return std::format("{} needed / {} placed",c.values[p[1]],c.values[p[0]]);
            }
            int enabled=0;
            for(auto i:rows(id))if(i<worldBase && c.header[i])enabled++;
            if(id==1){
                auto goals=displayGoals(c);
                enabled+=goals.wisps+goals.trees+goals.quests+bool(goals.relics || goals.relicChance);
            }
            if(id==4)enabled+=c.doors;
            return std::format("{} enabled",enabled);
        }
        std::string templateName(const genesis::Campaign& c)const{
            if(active.empty())return "Browse / save";
            if(genesis::templates::encode(c)==activeData)return active.substr(0,19);
            return active.substr(0,10)+" (Modified)";
        }
        void openFeature(int h){
            feature=h;mode=Feature;parent=cursor;cursor=0;
            title=genesis::headerInfo[h].label;
        }
        void open(int id){
            group=id;cursor=0;message.clear();title=labels[id];
            if(id==5){
                mode=Library;
                try{library.load(campaignRoot());}
                catch(const std::runtime_error& e){message=e.what();}
                catch(...){message="Cannot read templates. The original file is protected.";}
            }else if(id==2)openFeature(launch);
            else mode=Group;
        }
        void closeFeature(){
            if(group<0 || group==2)mode=Closed;
            else {mode=Group;cursor=parent;title=labels[group];}
            feature=-1;message.clear();
        }
        bool personal()const{return library.entries.contains(selected);}
        std::vector<std::string> libraryNames()const{
            std::vector<std::string> result{"Save current settings","Undo last template"};
            for(auto name:genesis::templates::names)result.emplace_back(name);
            for(auto& [name,_]:library.entries)result.push_back(name);
            return result;
        }
        void backLibrary(){
            mode=Library;title=labels[5];cursor=std::min(libraryCursor,int(libraryNames().size())-1);
        }
        void beginName(Action next){
            action=next;naming=true;
            int n=1;
            while(library.entries.contains("World "+std::to_string(n)))++n;
            seedEditor.begin(action==Rename?selected:"World "+std::to_string(n));
        }
        void finishName(const std::string& name){
            naming=false;
            try{
                auto data=genesis::templates::encode(action==Save?campaign:preview);
                library.change(action==Rename?selected:"",name,data);
                if(action==Save){active=name;activeData=data;}
                if(action==Rename && active==selected)active=name;
                message="Saved "+name;backLibrary();
            }catch(const std::exception& e){message=e.what();}
        }
        void compare(){
            preview=genesis::templates::decode(genesis::templates::encode(preview));
            auto old=genesis::templates::encode(campaign);
            changes.clear();
            if(campaign.spawnName()!=std::string(preview.spawnName()))changes.push_back("Start    "+std::string(preview.spawnName()));
            genesis::templates::settings(preview,[&](std::string key,const char* label,auto value,int,int hi){
                int before=old.at(key).get<int>();
                if(before==int(value))return;
                auto describe=[&](int v)->std::string{
                    if(key=="difficulty")return genesis::difficulties[v];
                    if(key=="logic")return genesis::logicNames[v];
                    if(key=="skulls")return std::format("{} active",std::popcount(unsigned(v)));
                    if(key.ends_with("Bonus"))return std::format("+{}%",v);
                    if(hi==1)return v?"On":"Off";
                    return std::to_string(v);
                };
                changes.push_back(std::string(label)+"    "+describe(before)+"  >  "+describe(value));
            });
            title=selected;mode=Preview;cursor=0;
        }
        std::vector<std::string> menu()const{
            if(mode==Library)return libraryNames();
            if(mode==Confirm)return {"Cancel",action==Delete?"Delete template":"Replace with current settings"};
            std::vector<std::string> list{"Save as"};
            if(personal())list.insert(list.end(),{"Rename","Overwrite with current settings","Delete"});
            list.insert(list.end(),changes.begin(),changes.end());
            return list;
        }
        void move(unsigned k,int count){
            if(k&Down)cursor=(cursor+1)%count;
            if(k&Up)cursor=(cursor+count-1)%count;
            if(k&Next)cursor=std::min(count-1,cursor+8);
            if(k&Prev)cursor=std::max(0,cursor-8);
        }
        void templatesInput(unsigned k){
            namespace t=genesis::templates;
            auto list=menu();
            move(k,int(list.size()));
            if(k&Back){
                if(mode==Library)mode=Closed;
                else if(mode==Confirm){mode=Preview;title=selected;cursor=0;}
                else backLibrary();
                return;
            }
            if(!(k&Accept) && !(mode==Library && cursor>=2 && (k&Right)))return;
            if(mode==Library){
                libraryCursor=cursor;
                if(cursor==0){beginName(Save);return;}
                if(cursor==1){
                    if(!undo){message="No template to undo.";return;}
                    t::apply(campaign,*undo);undo.reset();active=priorName;activeData=priorData;
                    browser.history.clear();mode=Closed;return;
                }
                selected=list[cursor];
                preview=personal()?t::decode(library.entries.at(selected)):t::starter(cursor-2);
                if(k&Right){compare();return;}
                auto next=t::decode(t::encode(preview));
                undo=campaign;priorName=active;priorData=activeData;
                t::apply(campaign,next);active=selected;activeData=t::encode(campaign);
                browser.history.clear();mode=Closed;return;
            }
            if(mode==Confirm){
                if(cursor==0){mode=Preview;title=selected;return;}
                if(action==Delete){
                    library.change(selected,"");
                    if(active==selected)active.clear();
                    message="Deleted "+selected;
                }else{
                    auto data=t::encode(campaign);
                    library.change(selected,selected,data);active=selected;activeData=data;
                    message="Updated "+selected;
                }
                backLibrary();return;
            }
            if(cursor==0)beginName(Copy);
            else if(personal() && cursor==1)beginName(Rename);
            else if(personal() && (cursor==2 || cursor==3)){
                action=cursor==2?Overwrite:Delete;mode=Confirm;cursor=0;
                title=(action==Delete?"Delete ":"Overwrite ")+selected+"?";
            }
        }
        void input(unsigned k){
            if(!k)return;
            message.clear();
            auto& c=campaign;
            int direction=k&Left?-1:1;
            if(mode>=Library){
                try{templatesInput(k);}
                catch(const nlohmann::json::exception&){message="Incompatible template. No changes applied.";}
                catch(const std::exception& e){message=e.what();}
                return;
            }
            if(mode==Feature){
                auto p=fields(feature);int end=int(p.size())+1;
                if(k&Back){closeFeature();return;}
                move(k,end);
                if(!(k&(Left|Right|Accept)))return;
                if(!cursor){c.header[feature]=!c.header[feature];return;}
                if(!c.header[feature])return;
                int index=p[cursor-1];
                auto& item=genesis::parameters[index];auto& v=c.values[index];
                if(item.kind==genesis::Kind::Switch)v=!v;
                else v=std::clamp(v+direction,feature==launch?1:0,item.kind==genesis::Kind::Chance?100:
                    std::string_view(item.key)=="relic_count"?11:999);
                return;
            }
            auto& items=rows(group);int end=int(items.size());
            if(k&Back){mode=Closed;return;}
            move(k,end);
            if(!(k&(Left|Right|Accept)))return;
            auto id=items[cursor];
            if(id==101 && (k&Accept)){browser.open();return;}
            if(id<worldBase){
                if(!fields(id).empty())openFeature(id);
                else c.header[id]=!c.header[id];
            }else{
                mergeGoal(c,id);
                auto page=c.page,option=c.option;
                c.page=id>=trickBase?2:1;c.option=id%100;
                c.configure(direction);c.page=page;c.option=option;
            }
        }
    };
    SetupPanel setupPanel;
    void reset_setup_panel(){setupPanel=SetupPanel{};}

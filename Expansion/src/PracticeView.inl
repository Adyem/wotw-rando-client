    #include "WheelGlyph.inl"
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
        constexpr Color jade{.53f,1,.65f,1},gold{1,.8f,.39f,1};
        const bool fighting=combat.locked();
        constexpr Color warning{1,.29f,.27f,1},known{.81f,.82f,.83f,1},unknown{.47f,.49f,.52f,1};
        auto emberGlow=[&](float x,float y,float w){
            glow(x,y,w,49,{1,.055f,.025f,1},.19f);
        };
        if(open && wheelPage){
            #include "WheelView.inl"
        }else if(open && debugSkull>=0 && !shopPage && !talentPage){
            moonwell(width,height,scale,true);
            label(65,46,"DEBUGGER    /    SKULLS",gold);
            draw_skulls(talents.skulls,debugSkull,true);
        }else if(shopPage && open && !merchant){
            #include "AffinityView.inl"
        } else if(shopPage && open){
            #include "ShopView.inl"
        } else if(talentPage && open){
            moonwell(width,height,scale,true);
            label(57,27,"G E N E S I S      /      T A L E N T S",cyan);
            bool seeker=talentTree==7;
            const int first=genesis::firstNode(talentTree);
            int group=genesis::group(talentTree);
            label(554,27,seeker?std::format("{} Seeker point{} free    /    {} ore finds",talents.seekerFree(),talents.seekerFree()==1?"":"s",talents.discoveries.size()):
                std::format("{} shared point{} free    /    {} of 5 in this branch",talents.unspent(),talents.unspent()==1?"":"s",talents.spent(talentTree)),gold);
            for(int i=0;i<4;i++){
                float x=57+232*i;
                if(treeSelector.top && i==group)selection(x-10,57,211,29);
                label(x,62,genesis::groups[i],i==group?white:dim);
                label(x+111,62,std::format("{} spent",talents.allocated(i)),i==group?gold:dim);
                filament(x,89,207,i==group?cyan:dim);
            }
            if(!seeker){
                int column=0;
                for(int tree:genesis::branchOrder){
                    if(genesis::group(tree)!=group)continue;
                    float x=57+(group==0?116:155)*column++;
                    if(tree==talentTree && branchFocus && !treeSelector.top)selection(x-8,104,group==0?114:151,27);
                    label(x,106,tree>=12 && tree<=14?"General":genesis::treeNames[tree],tree==talentTree?(branchFocus?gold:white):dim);
                }
            }else label(57,106,"Exploration    /    1 point per 3 unique ore finds",cyan);
            auto selected=genesis::node(talentTree,talentNode,forge.enabled);
            if(talentTree==13 && talentNode==4 && fragment_overflow_enabled())
                selected.tip="At full energy, hits restore 0.3 life.\nLife or energy fragments refill both.";
            if(forge.enabled && genesis::treeWeapon(talentTree)!=Weapon::Count && talentNode==8){
                auto w=genesis::treeWeapon(talentTree);
                switch(arsenal.get(w).element){
                    case Affinity::Wind:selected.tip=w==Weapon::Sentry?"Wind gains 15% base range and 0.2s stun.":"Gusts travel 25% farther. Hits add 0.2s stun.";break;
                    case Affinity::Frost:selected.tip="Ice slows for 2.5 seconds instead of 2.";break;
                    case Affinity::Ember:case Affinity::Umbral:selected.tip="Marks last 5 seconds instead of 4.";break;
                    case Affinity::Storm:selected.tip=w==Weapon::Sentry?"Shots slow tempo decay for 0.4s longer.":"Each tempo window lasts 0.4s longer.";break;
                    case Affinity::Radiant:selected.tip="Seals become ready 0.35s sooner.";break;
                    default:selected.tip="Equip an elemental variant to use this talent.";break;
                }
            }
            U::GUIStyle::set_fontSize(style,13);
            label(57,131,treeSelector.top?"Left / Right   Change tree":branchFocus?"Left / Right   Change branch     Up   Choose tree":
                talentNode<first+4?"Press Up to choose a branch or tree":"Up from the top row   Choose a weapon or tree",
                branchFocus || talentNode<first+4?gold:cyan);
            if(treeSelector.top)label(555,131,seeker?"Down or A   Enter Seeker":"Down or A   Choose a branch",gold);
            else if(branchFocus)label(555,131,std::format("Down or A   Enter {}",genesis::treeNames[talentTree]),gold);
            U::GUIStyle::set_fontSize(style,14);
            const char* tiers[]={"I    RELIABILITY","II   SKILL IDENTITY",forge.enabled?"III  AFFINITY":"III  MASTERY","IV  CAPSTONE"};
            const char* weaponTiers[]={"I    TECHNIQUE","II   MASTERY","III  CAPSTONE"};
            for(int i=first;i<(seeker?int(std::size(genesis::seeker)):15);i++){
                int row=i/4;
                float x=202+194*(i%4)+(row==3?97:0),y=first?176+103*(row-1):156+82*row;
                if(i%4==0)label(57,y+15,seeker?(row?"INSIGHT":"DISCOVERY"):first?weaponTiers[row-1]:tiers[row],dim);
                bool focus=!branchFocus && i==talentNode,bought=talents.has(talentTree,i);
                bool available=talents.choice(talentTree,i)==genesis::Talents::Choice::Buy;
                if(fighting && (bought || focus))emberGlow(x+88,y+26,185);
                Color ink=fighting?(bought?known:available?Color{.65f,.66f,.68f,1}:unknown):bought?gold:focus?white:available?cyan:dim;
                if(focus)selection(x,y,180,54);
                else{
                    glow(x+85,y+28,241,86,bought?gold:cyan,bought?.21f:.08f);
                    filament(x+6,y+49,157,bought?gold:Color{.18f,.42f,.57f,1});
                }
                if(bought)leaf(x+5,y+26,gold,.64f);
                label(x+12,y+14,std::string(bought?"  ":"")+genesis::node(talentTree,i,forge.enabled).name,ink);
            }
            if(seeker){
                label(202,316,"Choose any four. Both rows use Seeker points.",cyan);
                label(202,386,"Map     LS / F7   Browse learned exploration reports",white);
                label(202,350,std::format("{} / 12 discoveries toward 4 points",std::min(size_t(12),talents.discoveries.size())),gold);
            }
            label(59,454,std::format("{} Spirit Light     /     {} of 27 combat points",light_balance(),talents.budget()),gold);
            if(fighting)label(555,454,"Leave combat to spend or refund talent points.",warning);
            if(!fighting && !branchFocus && talentTree<8 && talentNode==talents.lessonNode(talentTree)){
                if(talents.trained(talentTree))
                    label(555,454,genesis::lessons[talentTree].tip,jade);
                else label(555,454,std::format("Twillen offers an upgrade for {} Spirit Light.",Forge::lesson(talentTree)),dim);
            }
            filament(58,488,916,dim);
            if(branchFocus){
                const int branches=genesis::Talents::branchCount(group);
                U::GUIStyle::set_fontSize(style,18);
                label(59,507,treeSelector.top?genesis::groups[group]:genesis::treeNames[talentTree],white);
                U::GUIStyle::set_fontSize(style,14);
                if(seeker){
                    label(59,544,"Earn 1 Seeker point for every 3 Gorlek Ore found.",cyan);
                    label(59,573,"Combat shrines grant combat points only.",cyan);
                }else{
                    label(59,544,treeSelector.top?std::format("{} branches    /    5 points per branch",branches):
                        std::format("{} of {} points spent in this branch",talents.spent(talentTree),genesis::Talents::limit),cyan);
                    label(59,573,"Up to 5 per branch, including 1 capstone.",cyan);
                }
                label(555,510,std::format("{} points spent in {}",talents.allocated(group),genesis::groups[group]),gold);
                label(555,544,seeker?"Seeker uses a separate pool.":"Offense, Utility and Movement share 27 points.",cyan);
                label(555,573,treeSelector.top?"Down or A   Enter this tree":"Up   Change tree     Down   Choose talents",cyan);
            }else{
                U::GUIStyle::set_fontSize(style,18);
                label(59,507,selected.name,white);
                U::GUIStyle::set_fontSize(style,14);
                const std::string tip=selected.tip;
                const auto split=tip.find('\n');
                label(59,544,tip.substr(0,split),cyan);
                if(split!=std::string::npos)label(59,573,tip.substr(split+1),cyan);
                bool owned=talents.has(talentTree,talentNode);
                bool needsElement=forge.enabled && genesis::treeWeapon(talentTree)!=Weapon::Count && talentNode==8 && arsenal.get(genesis::treeWeapon(talentTree)).element==Affinity::Original;
                const bool incompatible=talentTree==5 && !regen.supportsTalent(talentNode);
                const char* status=seeker?(owned?"Exploration bonus active":"Exploration bonus"):
                    talentTree>=12 && talentTree<=14?(owned?"Always active":"General talent"):
                    talentTree>=8 && talentTree<=11?(owned?"Active when you use this move":"Requires the movement skill"):
                    !talent_bound(talentTree)?"Bind this skill to activate talents":
                    incompatible && (talentNode==5 || talentNode==14)?"Radiant has no aura. Switch modes.":
                    incompatible?"Inactive. Change mode in Affinities.":
                    needsElement?"On hotbar    /    Needs an element":
                    owned?"On hotbar    /    Active":"On hotbar    /    Unspent";
                label(555,510,status,gold);
                if(!fighting && talentTree>=8 && talentTree<=11)
                    label(555,454,std::format("First weapon hit within {:.0f}s of {}",talents.motionWindow(talentTree),talentTree==11?"a Grapple fling":genesis::treeNames[talentTree]),jade);
                label(555,544,fighting?(owned?"Learned   /   Read only":"Unspent   /   Read only"):talents.hint(talentTree,talentNode),fighting?warning:cyan);
                if(!fighting && !feedback.empty() && feedback!=talents.hint(talentTree,talentNode))label(555,573,feedback,dim);
            }
            label(59,612,treeSelector.top?"Left / Right   Change tree     Down   Enter":branchFocus?"Left / Right   Change branch     Down   Enter":fighting?"D-pad   Inspect talents":"D-pad   Move     A   Choose or refund",white);
            label(555,612,"LB   Map      RB   Inventory      B   Close",white);
            if(!tabShot){screenshot();tabShot=true;}
        } else if(!open){
            if((forge.enabled || talents.enabled) && (at_twillen() || app::classes::Game::UI::get_Menu()->fields.CurrentScreen==ScreenId::Inventory)){
                rect(781,87,222,31,{.012f,.06f,.11f,.88f});
                label(795,91,at_twillen()?"LS   /   F7      FORGE":"RB    ABILITY WHEEL",gold);
            }
            if(!at_twillen()){
            rect(781,50,222,31,{.012f,.06f,.11f,.88f});
            rect(781,50,2,31,cyan);
            label(795,54,"RS   /   F6      D E B U G G E R",cyan);
            }
        } else {
            auto* p=regen_player();
            moonwell(width,height,scale,true);
            label(58,21,"G E N E S I S     /     PRACTICE",cyan);
            label(400,21,forge.enabled || talents.enabled?"LB    Affinities           Map    RB":"LB    Ability Wheel           Map    RB",dim);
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
            const char* names[]={"Regeneration test","Current health","Current energy","Maximum health","Maximum energy","Refill both","Add Spirit Light","Sword affinity","Spike affinity","Sentry affinity","Hammer affinity","Bow affinity","Light Burst affinity","Spirit Star affinity","Blaze affinity","Regeneration","Cast on resume","Grant all skills","Practice enemy","Training target","Test strike","Training timers","Practice orb","Capture next swing","Save screenshot","Talent mode","Skulls","Original Torch","Shield test"};
            std::string values[Rows]={"25% HP / full energy",std::format("{:.1f}",life),std::format("{:.1f}",mp),std::format("{:.0f}",cap),std::format("{:.1f}",limit),"Full",lightGrant.labels[lightGrant.choice],name(),arsenal.get(Weapon::Spike).name,arsenal.get(Weapon::Sentry).name,arsenal.get(Weapon::Hammer).name,arsenal.get(Weapon::Arc).name,arsenal.get(Weapon::Burst).name,arsenal.get(Weapon::Star).name,arsenal.get(Weapon::Blaze).name,regen.name(),queuedCast?"Queued":"Off",grantOnResume?"Queued":"On resume",trainingEnemy.get()?std::format("Remove ({} hits)",trainingEnemy.hits):trainingEnemy.queued?"Queued":"Place",target?"B":"A","Strike",frozen?"Paused":"Running",placed?"Placed":"Off",captureSwing?"Armed":"Off","Save",talents.enabled?"On":"Off"};
            static_assert(std::size(names)==Rows);
            values[ShieldRow]=arsenal.get(Weapon::Shield).name;
            values[StoryTorch]=storyTorchQueued?"Queued":holding_story_torch()?"Put away":"Pick up";
            values[SkullRow]=std::format("{} active",talents.skulls.count());
            if(worldClient || forge.randomized)values[TalentMode]+=" (seed locked)";
            for(int i=0;i<Rows;i++){
                float y=90+17.f*i+6*(i>=Edge)+6*(i>=Choose);
                bool focus=cursor==i;
                if(focus)selection(58,y,495,18);
                const bool blocked=combat_restricted(i);
                if(blocked && focus)emberGlow(402,y+10,190);
                label(75,y+2,names[i],blocked?known:focus?white:dim);
                auto col=i==Edge?tone():i==Element?regen_color():focus?white:cyan;
                label(355,y+2,values[i],blocked?known:col);
                if(focus && !blocked && ((i>=Life&&i<=MaxEnergy)||(i>=Edge&&i<=Element)||i==GrantLight||i==ShieldRow||i==Choose)){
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
            if(cursor==GrantLight){
                label(597,223,"SPIRIT LIGHT",gold);
                label(597,257,std::format("Balance      {}",light_balance()),white);
                if(lightGrant.isCustom()){
                    label(597,301,"Custom amount",cyan);
                    auto digits=std::format("{:06}",lightGrant.custom);
                    for(int i=0;i<6;i++){
                        float x=600+41*i;
                        bool activeDigit=lightGrant.editing && lightGrant.digit==i;
                        if(activeDigit)selection(x,337,34,32);
                        label(x+12,343,digits.substr(i,1),activeDigit?gold:white);
                    }
                    label(597,405,lightGrant.editing?"Left / right   Choose digit":"A   Edit amount",cyan);
                    if(lightGrant.editing)label(597,435,"Up / down   Change digit",cyan);
                }else{
                    label(597,301,std::format("A   Add {} Spirit Light",lightGrant.amount()),cyan);
                    label(597,343,"Left / right   Choose a preset or Custom",dim);
                }
                if(lightGrant.canAdd(light_balance()))
                    label(597,491,std::format("New balance      {}",light_balance()+lightGrant.amount()),gold);
                label(597,535,"Adds to this save immediately.",dim);
            }else{
            auto focusWeapon=cursor==ShieldRow?Weapon::Shield:cursor>=Edge&&cursor<=BlazeRow?Weapon(cursor-Edge):Weapon::Edge;
            const auto& variant=arsenal.get(focusWeapon);
            if(genesis::debugOnly(int(focusWeapon),arsenal.slot[int(focusWeapon)]))
                label(597,218,std::format("{}     /     Debug only",variant.name),gold);
            else label(597,218,std::format("{}     /     Tempo {} of 4",variant.name,arsenal.tempo),cyan);
            label(597,244,variant.detail,dim);
            sparks(911,247,elapsed,35,34);
            burst(911,247,elapsed-contact,tone(),.48f);
            label(597,281,std::format("{} regeneration    /    {}",regen.name(),regen.phase==Regen::Idle?"Ready":regen.phase==Regen::Casting?"Charging":regen.phase==Regen::Aura?"Active":"Releasing"),regen_color());
            label(597,306,Regen::description(regen.kind),dim);
            label(597,330,std::format("Time  {:.1f} s      Guard  {:.0f}%",regen.age,100*regen.guard),dim);
            label(597,368,"TRAINING TARGETS",cyan);
            for(int i=0;i<2;i++){
                auto m=practice.markFactor(i)*practice.sealFactor(i,Weapon::Edge);
                auto status=m==4?std::string("Seal ready"):m>1?std::string("Frenzy"):m<1?std::string("Veil"):std::string("Unmarked");
                if(!stock && active.affinity=="radiant" && targets[i].stamp>=0 && m!=4)
                    status=std::format("Seal in {:.1f}s",std::max(0.f,3-elapsed+targets[i].stamp));
                label(597,397+26*i,std::format("{}    {}    /    {} hits    /    {:g} dmg",i?"B":"A",status,targets[i].hits,targets[i].damage),i==target?white:dim);
            }
            label(597,469,active.recovery&&!stock?"LOADOUT    /    Quick recovery":"LOADOUT    /    Base recovery",cyan);
            label(597,496,std::format("{}    /    {}    /    {}    /    {}",active.slots[0],active.slots[1],active.slots[2],active.slots[3]));
            label(597,535,hollow()?"Hollow disables Regenerate.":regen_binding_hint(p),gold);
            label(597,562,lastCast,dim);
            }
            rect(58,601,913,1,{.26f,.58f,.71f,.55f});
            label(58,611,fighting?combatMessage:feedback,fighting?warning:gold);
            label(58,642,combat_restricted(cursor)?"D-pad   Inspect       B   Back":lightGrant.editing?"D-pad   Edit digits       A   Add       B   Cancel":"D-pad   Move / change       A   Apply       B   Back",white);
            label(598,642,combat_restricted(cursor)?"Arrows   Inspect       Esc   Back":lightGrant.editing?"Arrows   Edit      Enter   Add      Esc   Cancel":"Arrows   Adjust      Enter   Apply      Esc   Back",dim);
            if(!tabShot){screenshot();tabShot=true;}
        }
        U::GUIStyle::set_fontSize(style,oldSize);
        U::GUI::set_matrix(oldMatrix);
    }

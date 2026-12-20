    genesis::Generator generator;
    int sourceToken=0;
    bool localSeedVerified=false;
    float sourceRequested=0;
    bool queueWorld(int slot){
        try{
            auto base=modloader::base_path(),folder=worldFolder(slot);
            if(slot<0 || slot>9 || savedAt(folder,slot) || savedAt(campaignRoot(),slot) ||
                !std::filesystem::is_regular_file(folder/"world.wotwr"))return false;
            const auto token=int(roll_seed())+1;
            auto write=[&](const char* name,const std::string& value){
                auto path=base/name,temp=path;temp+=".tmp";
                std::ofstream out(temp,std::ios::binary);
                out<<value;out.close();
                if(!out)throw std::runtime_error("Unable to stage seed");
                std::filesystem::rename(temp,path);
            };
            write(".newgameseedsource","file:"+(folder/"world.wotwr").string());
            const auto loaded=genesis::loadLocalSeed(folder/"world.wotwr");
            if(loaded==genesis::SeedLoad::Failed)return false;
            localSeedVerified=loaded==genesis::SeedLoad::Verified;
            if(localSeedVerified)modloader::info("Genesis",std::format("Local seed contents verified for slot {}",slot));
            else write("source-request.txt",std::to_string(token));
            sourceToken=token;sourceRequested=U::Time::get_unscaledTime();
            campaignHint="Loading the new seed...";
            return true;
        }catch(...){return false;}
    }
    void request_world(int slot){
        bool test=setupCheck && review::playing() && std::filesystem::exists(modloader::base_path()/"generate.flag");
        if(!test && (!genesis::steamRelease() && !std::getenv("GENESIS_HANDOFF"))){campaignHint=review::requested?"Test copy. Open Launch.cmd to play.":"Open Launch.cmd to start this world.";return;}
        std::ofstream out(modloader::base_path()/"next-world.txt");
        out<<slot;out.close();
        if(!out){campaignHint="Could not request restart.";return;}
        if(test){
            review::finish("generated");
            if((!genesis::steamRelease() && !std::getenv("GENESIS_HANDOFF"))){campaignOpen=false;return;}
            launchingWorld=true;return;
        }
        launchingWorld=true;
        campaignHint="Switching to the randomized world...";
        U::Application::Quit_2();
    }
    void update_campaign(app::GameController* game){
        using namespace app::classes;
        if(!campaignOpen)return;
        auto& c=campaign;
        if(campaignFresh){pending=0;previous=~0u;campaignFresh=false;}
        if(launchingWorld){
            if(review::requested && std::filesystem::exists(modloader::base_path()/"capture-complete.flag")){
                campaignOpen=false;
                U::Application::Quit_2();
            }
            return;
        }
        if(sourceToken){
            int response=0;
            if(localSeedVerified)response=sourceToken;
            else std::ifstream(modloader::base_path()/"source-ready.txt")>>response;
            if(response!=sourceToken){
                if(U::Time::get_unscaledTime()-sourceRequested<45)return;
                sourceToken=0;campaignHint="No seed confirmation. Try Start again.";return;
            }
            sourceToken=0;localSeedVerified=false;
            if(!setupUI || !il2cpp::unity::is_valid(setupUI) || !setupUI->fields.Active)return;
            auto* slot=SaveSlotsUI::get_CurrentSaveSlot(setupUI);
            if(!slot || slot->fields.SaveSlotIndex!=campaignSlot || SaveSlotUI::get_HasSave(slot) ||
                savedAt(worldFolder(campaignSlot),campaignSlot) || savedAt(campaignRoot(),campaignSlot) ||
                !genesis::applyWorldSettings(modloader::base_path(),worldFolder(campaignSlot))){
                campaignHint="Slot or settings changed. Return to slots.";return;
            }
            worldSlot=campaignSlot;shieldRewards=torchRewards=extendedRewards=!c.legacyRoute;burstRewards=fangReward=true;legacyRewards=false;
            campaignOpen=false;confirmed=true;worldOpened=U::Time::get_unscaledTime();
            if(setupCheck && review::playing()){
                setupCheck=false;worldCheck=true;
                review::note("checking live world in the original process");
            }
            modloader::info("Genesis",std::format("Live seed confirmed for slot {}",worldSlot));
            SaveSlotsUI::EmptySaveSlotSelected(setupUI);
            return;
        }
        if(generator.process){
            auto status=generator.poll();
            if(status.empty())return;
            if(status!="ready"){campaignHint=status;return;}
            auto path=generator.directory/"campaign.json";
            genesis::Json info={{"rewardVersion",c.legacyRoute?4:7},{"slot",campaignSlot},{"seed",genesis::savedSeed(c)},{"difficulty",c.difficulty},{"talents",c.talents},{"elements",c.elements},{"combatLock",c.combatLock}};
            info["clientPreferences"]=genesis::clientPreferences(generator.settings);
            info["skulls"]=c.skulls.mask;
            info["titanBonus"]=c.skulls.titanBonus;
            info["wrathBonus"]=c.skulls.wrathBonus;
            info["colossusBonus"]=c.skulls.colossusBonus;
            info["furyBonus"]=c.skulls.furyBonus;
            std::ofstream meta(path);meta<<info.dump(2);meta.close();
            if(!meta){campaignHint="Could not save campaign.";return;}
            if(sharedWorld()){
                genesis::startingStandard=-1;
                setWorldRules(true);
                if(!queueWorld(campaignSlot))campaignHint="Could not load seed. Check slot.";
            }else request_world(campaignSlot);
            return;
        }
        float now=U::Time::get_unscaledTime();
        auto close=[&](){switchPrompt=campaignOpen=false;previous=pending=0;suppressUntil=now+.25f;};
        if(!setupUI || !il2cpp::unity::is_valid(setupUI) || !setupUI->fields.Active ||
           TitleScreenManager::get_CurrentScreen()!=app::TitleScreenManager_Screen__Enum::SaveSlots){
            close();campaignSlot=-1;return;
        }
        unsigned k=pending;pending=0;
        if(switchPrompt){
            sound_input(k);
            if(k&Back){
                if(standardStart){standardStart=switchPrompt=false;campaignHint.clear();}
                else{close();campaignSlot=worldSlot;}
                return;
            }
            if(!(k&Accept) || launchingWorld)return;
            if((!genesis::steamRelease() && !std::getenv("GENESIS_HANDOFF")) || review::requested){
                campaignHint="Reopen Launch.cmd to change campaigns.";return;
            }
            if(campaignSlot<0 || campaignSlot>9){campaignHint="Unavailable slot.";return;}
            std::ofstream out(modloader::base_path()/"next-world.txt");
            if(standardStart){
                out<<"standard:"<<campaignSlot<<":"<<c.difficulty<<int(c.talents)<<int(c.elements);
                for(int i=0;i<genesis::Skulls::Count;i++)out<<((c.skulls.mask>>i)&1u);
                out<<int(c.combatLock);
                out<<std::format("{:03}{:03}",c.skulls.titanBonus,c.skulls.wrathBonus);
                out<<std::format("{:03}{:03}",c.skulls.colossusBonus,c.skulls.furyBonus);
            }
            else out<<"return:"<<campaignSlot;
            out.close();
            if(!out){campaignHint="Could not request restart.";return;}
            launchingWorld=true;
            campaignHint="Returning to your campaigns...";
            U::Application::Quit_2();
            return;
        }
        if(setupCheck && review::playing()){
            static float start=now;
            static int step=0;
            if(now-start<.45f*step+.55f)return;
            static bool generate=std::filesystem::exists(modloader::base_path()/"generate.flag");
            constexpr unsigned actions[]={Right,Down,Accept,0,0,Down,Down,Down,Accept,Up,Right,Down,Accept,Down,Down,Accept,Right,0,Next,0,Next,Down,Accept,0,Next,0,Next,0,0,Next,Down,Accept,Right,Down,0,Accept,0,Prev,Prev,Down,Down,Accept,0,Down,Down,Down,Down,Accept,0,Down,Accept,0,Accept,0,Back,Back};
            constexpr unsigned launch[]={Down,Accept,Down,Down,Down,Accept,Right,Left,Accept,Down,Down,Accept,Prev,Left,0,Prev,Accept,0,Back,Down,Down,Down,Down,Down,Down,Down,Down,Down,Accept};
            if(standardCheck){
                constexpr unsigned standard[]={Right,Down,Down,Down,Accept,Down,Down,Accept,Down,Down,Accept};
                if(genesis::unified() && step==2 && c.shuffle){k=Accept;start+=.45f;}
                else if(review::skullCheck && step==6 && c.row==7 && (c.skullCursor>=0 || !c.skulls.mask)){
                    static size_t key=0;
                    constexpr unsigned stack[]={Accept,Accept,Right,Down,Accept,Right,Right,Down,Accept,Left,Down,Accept,Left,Left,0,Back};
                    if(key>=std::size(stack)){review::finish("skull picker did not close");return;}
                    if(key==14){
                        if(c.skulls.mask!=3075 || c.skullCursor!=Skull::Fury || c.skulls.titanBonus!=60 || c.skulls.wrathBonus!=70 ||
                           c.skulls.colossusBonus!=40 || c.skulls.furyBonus!=30){review::finish("skull stacking failed");return;}
                        U::ScreenCapture::CaptureScreenshot_1(il2cpp::string_new((modloader::base_path()/"SkullSetup.png").wstring()));
                    }
                    k=stack[key++];start+=.45f;
                }
                else{
                if(step>=int(std::size(standard))){review::finish("standard menu failed");return;}
                if(step==9)U::ScreenCapture::CaptureScreenshot_1(il2cpp::string_new((modloader::base_path()/"Standard.png").wstring()));
                k=standard[step++];
                }
            }else if(generate){
                if(step==0){
                    c.legacyRoute=!review::goalCheck && !review::utilityCheck;
                    c.seed=review::secondSeed?67897:12345;
                    if(review::fragmentCheck){
                        static_assert(std::string_view(genesis::headers[9])=="fragment_overflow");
                        c.header[9]=true;
                    }
                    if(review::secondSeed){c.difficulty=2;c.talents=false;}
                }
                // In the combined client, try Start with conflicting settings
                // and undo both changes through the normal menu input path.
                static const auto editQuests=[]{
                    std::vector<unsigned> buttons{Up,Up,Up,Up,Up,Up,Up,Up,Up,Accept,Up,Up,Up,Up,Accept,Next,Next};
                    const auto header=std::find(std::begin(genesis::headers),std::end(genesis::headers),std::string_view("no_quests"));
                    buttons.insert(buttons.end(),header-std::begin(genesis::headers),Down);
                    buttons.insert(buttons.end(),{Accept,Back,Down,Down,Down,Down,Down,Down,Down,Down,Down});
                    return buttons;
                }();
                static size_t conflictStep=0;
                static size_t goalStep=0;
                static const auto utilityKeys=[]{
                    std::vector<unsigned> buttons{Up,Up,Up,Up,Up,Up,Up,Up,Up,Accept,Next,Next};
                    buttons.insert(buttons.end(),std::size(genesis::headers)-genesis::utilityHeader,Up);
                    buttons.insert(buttons.end(),{Accept,0,Back,Down,Down,Down,Down,Down,Down,Down,Down,Down});
                    return buttons;
                }();
                constexpr unsigned setGoals[]={Up,Up,Up,Up,Up,Up,Up,Up,Up,Accept,Down,Down,Down,Accept,Down,Accept,Down,Accept,Down,Down,Left,Left,0,Back,Down,Down,Down,Down,Down,Down,Down,Down,Down};
                const auto n=editQuests.size();
                if(genesis::unified() && step==28 && conflictStep<2*n+3){
                    const auto action=conflictStep++;
                    if(action==n){
                        if(c.page || c.row!=9 || !c.quests || !*c.setupWarning()){
                            review::finish("conflict setup failed");return;
                        }
                        k=Accept;
                    }else if(action==n+1){
                        if(campaignHint!=c.setupWarning() || generator.process || sourceToken ||
                            std::filesystem::exists(worldFolder(campaignSlot)/"arguments.json") ||
                            genesis::inspectSlot(campaignRoot(),campaignSlot)!=genesis::WorldKind::Empty){
                            review::finish("conflicting start accepted");return;
                        }
                        review::note("conflicting start blocked before generation");
                        U::ScreenCapture::CaptureScreenshot_1(il2cpp::string_new((modloader::base_path()/"Conflict.png").wstring()));
                        k=0;
                    }else if(action==2*n+2){
                        if(c.page || c.row!=9 || c.quests || *c.setupWarning()){
                            review::finish("conflict correction failed");return;
                        }
                        review::note("conflicting settings corrected");
                        k=0;
                    }else k=editQuests[action<n?action:action-n-2];
                    start+=action==n+1?1.2f:.14f;
                }else if(review::utilityCheck && step==28 && goalStep<utilityKeys.size()){
                    k=utilityKeys[goalStep++];
                    if(!k){
                        if(c.page!=3 || c.option!=genesis::utilityHeader || !genesis::talentShop(c) || *c.setupWarning()){
                            review::finish("utility selection failed");return;
                        }
                        U::ScreenCapture::CaptureScreenshot_1(il2cpp::string_new((modloader::base_path()/"UtilityHeader.png").wstring()));
                    }
                    start+=k?.18f:1.f;
                }else if(review::goalCheck && step==28 && goalStep<std::size(setGoals)){
                    k=setGoals[goalStep++];
                    if(!k){
                        if(c.page!=1 || !c.wisps || !c.trees || !c.quests || c.relicChance!=99){
                            review::finish("goal selection failed");return;
                        }
                        U::ScreenCapture::CaptureScreenshot_1(il2cpp::string_new((modloader::base_path()/"Goals.png").wstring()));
                    }
                    start+=k?.18f:1.f;
                }else{
                if(step==26 && review::secondSeed){c.mapValues[0]=0;c.playValues[0]=65;}
                if(step==14 || step==17)U::ScreenCapture::CaptureScreenshot_1(il2cpp::string_new((modloader::base_path()/(step==14?"Controls.png":"Map.png")).wstring()));
                if(step==26)U::ScreenCapture::CaptureScreenshot_1(il2cpp::string_new((modloader::base_path()/"Campaign.png").wstring()));
                if(step>=int(std::size(launch))){review::finish("generation failed");return;}
                // The preloaded client already has Randomizer selected.
                if(step==1 && sharedWorld() && !c.shuffle){review::finish("randomizer default missing");return;}
                k=(step==1 && c.shuffle)?0u:launch[step];
                ++step;
                }
            }else{
            if(step==3 || step==17 || step==19 || step==23 || step==25 || step==28 || step==34 || step==36 || step==42 || step==48 || step==53){
                auto path=modloader::base_path()/(step==34?std::string("SpawnPicker.png"):step==36?std::string("SpawnSelected.png"):step==42?std::string("PresetApplied.png"):step==48?std::string("SpawnSupport.png"):step==53?std::string("PresetUndo.png"):step==3?std::string("Campaign.png"):std::format("Randomizer-{}.png",c.page));
                U::ScreenCapture::CaptureScreenshot_1(il2cpp::string_new(path.wstring()));
            }
            static int featureKey=0;
            constexpr unsigned editStomp[]={Accept,Down,Accept,Back};
            static int extra=0;
            constexpr unsigned clientPages[]={Next,Accept,0,Next,Left,0};
            static size_t groupsKey=0;
            constexpr unsigned grouped[]={Down,Down,Down,Down,Down,Accept,Accept,Down,Right,Right,Down,Right,0,Back,
                Down,Down,Down,Accept,Down,Down,Right,0,Back,Accept,Accept,Down,Accept,0,
                Up,Up,Up,Up,Up,Up,Up,Up};
            if(step==55 && groupsKey<std::size(grouped)){
                k=grouped[groupsKey++];
                if(!k){
                    bool preview=groupsKey==22;
                    if(preview?setupPanel.mode!=SetupPanel::Preview:SetupPanel::summary(c,2)!="4 needed / 7 placed"){
                        review::finish("grouped settings or template undo failed");return;
                    }
                    auto shot=preview?"TemplatePreview.png":groupsKey==13?"LaunchFragments.png":"TemplateUndo.png";
                    U::ScreenCapture::CaptureScreenshot_1(il2cpp::string_new((modloader::base_path()/shot).wstring()));
                }
                start+=k?.22f:.9f;
            }else if(step==23 && featureKey<int(std::size(editStomp))){
                k=editStomp[featureKey++];start+=.25f;
            }else if((step==29 && extra<6) || (step==37 && extra<8)){
                if(extra==2 || extra==5)U::ScreenCapture::CaptureScreenshot_1(il2cpp::string_new((modloader::base_path()/(extra==2?"Map.png":"Controls.png")).wstring()));
                if(step==29 && extra<6){
                    k=clientPages[extra++];start+=.45f;
                }else{
                    k=Prev;extra++;start+=.45f;
                }
            }else{
            static int typing=0;
            constexpr unsigned enterText[]={Next,Accept,Down,Accept,Right,Accept,0,Next,0,Next,Accept,Back};
            if(step==13 && typing<int(std::size(enterText))){
                if(typing==6 || typing==8)U::ScreenCapture::CaptureScreenshot_1(il2cpp::string_new((modloader::base_path()/(typing==6?"SeedEditor.png":"SeedApplied.png")).wstring()));
                k=enterText[typing++];
                start+=.45f;
            }else if(step==13 && c.textSeed!="0AB"){review::finish("text seed failed");return;}
            else if(step==2 && c.shuffle){++step;k=0;}
            else k=step<int(std::size(actions))?actions[step++]:unsigned(Back);
            }
            }
        }
        if((k&Accept) && c.row==9 && !c.page && c.shuffle && *c.setupWarning())menu_sound(Cue::Invalid);
        else sound_input(k,!c.editing && !browser.browsing);
        if(c.skullCursor>=0){
            if(k&Back)c.skullCursor=-1;
            else if(k&(Up|Down))c.skullCursor=genesis::Skulls::move(c.skullCursor,k&Down?1:-1);
            else if(k&Accept)c.skulls.toggle(c.skullCursor);
            else if(k&(Left|Right))c.skulls.adjust(c.skullCursor,k&Left?-1:1);
            return;
        }
        if(browser.browsing){
            if(k&Back){browser.browsing=false;return;}
            const auto& groups=genesis::spawnRegions();
            if(k&(Left|Right)){
                int n=int(groups.size());
                browser.region=(browser.region+(k&Right?1:n-1))%n;
                browser.location=0;
            }
            const auto& list=groups[browser.region].locations;
            int n=int(list.size());
            if(k&(Up|Down))browser.location=(browser.location+(k&Down?1:n-1))%n;
            if(k&Next)browser.location=browser.location+8<n?browser.location+8:0;
            if(k&Prev)browser.location=browser.location>=8?browser.location-8:n-1;
            if(k&Accept){c.selectSpawn(list[browser.location]);browser.browsing=false;}
            return;
        }
        if(setupPanel.mode!=SetupPanel::Closed && !seedEditor.open){setupPanel.input(k);return;}
        if(c.page){
            if(k)browser.feedback.clear();
            if(k&Back){c.page=0;return;}
            if(k&(Prev|Next)){c.turnPage(k&Next?1:-1);}
            if(k&(Up|Down))c.option=(c.option+((k&Down)?1:c.count()-1))%c.count();
            if(c.page==1 && c.option==1 && (k&Accept)){browser.open();return;}
            if(c.page==3 && (k&(Accept|Left|Right)) && !SetupPanel::fields(c.option).empty()){
                setupPanel.group=-1;setupPanel.openFeature(c.option);return;
            }
            if(c.page==5){if(k&Accept)setupPanel.open(c.option);return;}
            if(c.page==4){if(k&Accept)browser.preset();return;}
            if(k&(Accept|Left|Right))c.configure((k&Left)?-1:1);
            return;
        }
        if(seedEditor.open){
            if(k&Back){setupPanel.naming=false;seedEditor={};return;}
            seedEditor.move(int(bool(k&Right))-int(bool(k&Left)),int(bool(k&Down))-int(bool(k&Up)));
            if(k&Prev)seedEditor.erase();
            if(k&Accept)seedEditor.type(seedEditor.keys[seedEditor.pos]);
            if((k&Next) && seedEditor.valid(seedEditor.draft)){
                if(setupPanel.naming)setupPanel.finishName(seedEditor.draft);
                else c.textSeed=seedEditor.draft;
                seedEditor={};
            }
            return;
        }
        if(c.row==4 && !c.editing && ((k&Next) || (!c.textSeed.empty() && (k&Accept)))){
            seedEditor.begin(c.seedValue());return;
        }
        if(c.editing){
            if(c.typedDigits.empty()){
                if(k&Left)c.digit=(c.digit+8)%9;
                if(k&Right)c.digit=(c.digit+1)%9;
                if(k&(Up|Down))c.adjust(k&Up?1:-1);
            }else if(U::Input::GetKeyDown_1(Key::Backspace))c.typedDigits.pop_back();
            for(int i=0;i<10;i++){
                if(U::Input::GetKeyDown_1(Key(int(Key::Alpha0)+i)) || U::Input::GetKeyDown_1(Key(int(Key::Keypad0)+i))){
                    c.typeDigit(i);
                }
            }
            if(k&(Accept|Back))c.finishDigits(!(k&Back));
            return;
        }
        if(k&Back){
            close();campaignSlot=-1;
            if(setupCheck){
                review::note(std::format("setup state shuffle {} map {} camera {} row {} difficulty {} logic {} stomp {} speed {} spawn {} history {} support {} header14 {}",
                    c.shuffle,c.mapValues[0],c.playValues[0],c.row,c.difficulty,c.logic,c.header[1],c.values[0],c.customSpawn,browser.history.size(),c.spawnSupport(),c.header[14]));
                review::finish(c.shuffle && c.mapValues[0]==1 && c.playValues[0]==95 && c.row==6 && c.difficulty==2 && c.logic==1 && c.header[1] && c.values[0]==0 && c.customSpawn=="MarshSpawn.OpherBarrier" && browser.history.empty() && !c.spawnSupport() && !c.header[14]?"setup passed":"setup failed");
            }
            return;
        }
        if(k)campaignHint.clear();
        if(k&(Up|Down))c.move(k&Down?1:-1);
        if(k&(Accept|Left|Right)){
            if(c.row<4 || c.row==8)c.adjust(k&Left?-1:1);
            else if(c.row==4){if(c.textSeed.empty())c.beginDigits();else seedEditor.begin(c.textSeed);}
            else if(c.row==5){c.textSeed.clear();c.seed=roll_seed();}
            else if(c.row==6){c.page=1;c.option=0;}
            else if(c.row==7)c.skullCursor=0;
            else if(c.row>=10)setupPanel.open(c.row-10);
            else if(k&Accept){
                auto* slot=SaveSlotsUI::get_CurrentSaveSlot(setupUI);
                if(!slot || slot->fields.SaveSlotIndex!=campaignSlot || SaveSlotUI::get_HasSave(slot))return;
                if(c.shuffle){
                    if(const char* warning=c.setupWarning();*warning){
                        campaignHint=warning;
                        return;
                    }
                    auto folder=worldFolder(campaignSlot);
                    if(genesis::unified() && genesis::inspectSlot(campaignRoot(),campaignSlot)!=genesis::WorldKind::Empty){
                        campaignHint="Slot changed. Return to your saves.";return;
                    }
                    if(std::filesystem::exists(folder/"SandboxSaves"/std::format("saveFile{}.uberstate",campaignSlot))){
                        request_world(campaignSlot);return;
                    }
                    try{
                        campaignHint=generator.start(c,folder)?"Generating world...":"Check installed randomizer version.";
                    }catch(...){campaignHint="Could not stage generated world.";}
                    return;
                }
                if(sharedWorld() && !genesis::unified()){standardStart=switchPrompt=true;campaignHint="Standard games use the main save list.";return;}
                auto* sequence=U::GameObject::Find(il2cpp::string_new("startGameSequence"));
                auto* action=sequence?il2cpp::unity::get_component<app::ActionSequence>(sequence,types::ActionSequence::get_class()):nullptr;
                if(!action){campaignHint="Start sequence unavailable. Please retry.";return;}
                if(genesis::unified()){
                    if(genesis::inspectSlot(campaignRoot(),campaignSlot)!=genesis::WorldKind::Empty ||
                       !genesis::applyWorldSettings(modloader::base_path(),campaignRoot())){
                        campaignHint="Check slot and standard settings.";return;
                    }
                    setWorldRules(false);
                    worldSlot=genesis::startingStandard=campaignSlot;
                    shieldRewards=torchRewards=extendedRewards=legacyRewards=fangReward=burstRewards=false;
                }
                close();
                SaveSlotsManager::set_CurrentSlotIndex(campaignSlot);
                confirmed=true;
                transitionEnd=now+3;
                GameController::set_GameDifficultyMode(game,app::GameController_GameDifficultyModes__Enum(c.difficulty));
                modloader::info("Genesis",std::format("Starting standard game on {}",genesis::difficulties[c.difficulty]));
                ActionSequence::Perform_1(action);
            }
        }
    }

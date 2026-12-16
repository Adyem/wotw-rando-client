    genesis::Generator generator;
    bool launchingWorld=false;
    void request_world(int slot){
        bool test=setupCheck && review::playing() && std::filesystem::exists(modloader::base_path()/"generate.flag");
        if(!test && !std::getenv("GENESIS_HANDOFF")){campaignHint="Use Practice.cmd to launch this world.";return;}
        std::ofstream out(modloader::base_path()/"next-world.txt");
        out<<slot;out.close();
        if(!out){campaignHint="Could not request restart.";return;}
        if(test){
            review::finish(resumeWorld?"resume requested":"generated");
            if(!std::getenv("GENESIS_HANDOFF")){campaignOpen=false;return;}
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
        if(generator.process){
            auto status=generator.poll();
            if(status.empty())return;
            if(status!="ready"){campaignHint=status;return;}
            auto path=generator.directory/"campaign.json";
            genesis::Json info={{"rewardVersion",3},{"slot",campaignSlot},{"seed",genesis::savedSeed(c)},{"difficulty",c.difficulty},{"talents",c.talents},{"elements",c.elements}};
            std::ofstream meta(path);meta<<info.dump(2);meta.close();
            if(!meta){campaignHint="Could not save campaign.";return;}
            request_world(campaignSlot);return;
        }
        float now=U::Time::get_unscaledTime();
        auto close=[&](){campaignOpen=false;previous=pending=0;suppressUntil=now+.25f;};
        if(!setupUI || !il2cpp::unity::is_valid(setupUI) || !setupUI->fields.Active ||
           TitleScreenManager::get_CurrentScreen()!=app::TitleScreenManager_Screen__Enum::SaveSlots){
            close();campaignSlot=-1;return;
        }
        unsigned k=pending;pending=0;
        if(setupCheck && review::playing()){
            static float start=now;
            static int step=0;
            if(now-start<.45f*step+.55f)return;
            static bool generate=std::filesystem::exists(modloader::base_path()/"generate.flag");
            constexpr unsigned actions[]={Right,Down,Accept,0,0,Down,Down,Down,Accept,Up,Right,Down,Accept,Down,Down,Accept,Right,0,Next,0,Next,Down,Accept,0,Next,0,Next,Accept,0,Next,Down,Accept,Right,Down,0,Accept,0,Prev,Prev,Down,Down,Accept,0,Down,Down,Down,Down,Accept,0,Down,Accept,0,Accept,0,Back,Back};
            constexpr unsigned launch[]={Down,Accept,Down,Down,Down,Accept,Right,Left,Accept,Down,Down,Accept,Prev,Left,0,Prev,Accept,0,Back,Down,0,Accept};
            if(standardCheck){
                constexpr unsigned standard[]={Right,Down,Down,Down,Accept,Down,0,Accept};
                if(step>=int(std::size(standard))){review::finish("standard menu failed");return;}
                if(step==6)U::ScreenCapture::CaptureScreenshot_1(il2cpp::string_new((modloader::base_path()/"Standard.png").wstring()));
                k=standard[step++];
            }else if(generate){
                if(resumeWorld){
                    if(step==0)U::ScreenCapture::CaptureScreenshot_1(il2cpp::string_new((modloader::base_path()/"Resume.png").wstring()));
                    k=step++<3?0u:unsigned(Accept);
                }else{
                if(step==0)c.seed=12345;
                if(step==14 || step==17)U::ScreenCapture::CaptureScreenshot_1(il2cpp::string_new((modloader::base_path()/(step==14?"Controls.png":"Map.png")).wstring()));
                if(step==20)U::ScreenCapture::CaptureScreenshot_1(il2cpp::string_new((modloader::base_path()/"Campaign.png").wstring()));
                if(step>=int(std::size(launch))){review::finish("generation failed");return;}
                k=launch[step++];
                }
            }else{
            if(step==3 || step==17 || step==19 || step==23 || step==25 || step==28 || step==34 || step==36 || step==42 || step==48 || step==53){
                auto path=modloader::base_path()/(step==34?std::string("SpawnPicker.png"):step==36?std::string("SpawnSelected.png"):step==42?std::string("PresetApplied.png"):step==48?std::string("SpawnSupport.png"):step==53?std::string("PresetUndo.png"):step==3?std::string("Campaign.png"):std::format("Randomizer-{}.png",c.page));
                U::ScreenCapture::CaptureScreenshot_1(il2cpp::string_new(path.wstring()));
            }
            static int extra=0;
            constexpr unsigned clientPages[]={Next,Accept,0,Next,Left,0};
            if((step==29 && extra<6) || (step==37 && extra<8)){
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
            else k=step<int(std::size(actions))?actions[step++]:unsigned(Back);
            }
            }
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
        if(c.page){
            if(k)browser.feedback.clear();
            if(k&Back){c.page=0;return;}
            if(k&(Prev|Next)){c.turnPage(k&Next?1:-1);}
            if(k&(Up|Down))c.option=(c.option+((k&Down)?1:c.count()-1))%c.count();
            if(c.page==1 && c.option==1 && (k&Accept)){browser.open();return;}
            if(c.page==4){if(k&Accept)browser.preset();return;}
            if(k&(Accept|Left|Right))c.configure((k&Left)?-1:1);
            return;
        }
        if(seedEditor.open){
            if(k&Back){seedEditor={};return;}
            seedEditor.move(int(bool(k&Right))-int(bool(k&Left)),int(bool(k&Down))-int(bool(k&Up)));
            if(k&Prev)seedEditor.erase();
            if(k&Accept)seedEditor.type(seedEditor.keys[seedEditor.pos]);
            if((k&Next) && seedEditor.valid(seedEditor.draft)){
                c.textSeed=seedEditor.draft;seedEditor={};
            }
            return;
        }
        if(!resumeWorld && c.row==4 && !c.editing && ((k&Next) || (!c.textSeed.empty() && (k&Accept)))){
            seedEditor.begin(c.seedValue());return;
        }
        if(c.editing){
            if(k&Left)c.digit=(c.digit+8)%9;
            if(k&Right)c.digit=(c.digit+1)%9;
            if(k&(Up|Down))c.adjust(k&Up?1:-1);
            for(int i=0;i<10;i++){
                if(U::Input::GetKeyDown_1(Key(int(Key::Alpha0)+i)) || U::Input::GetKeyDown_1(Key(int(Key::Keypad0)+i))){
                    unsigned unit=1;for(int j=c.digit;j<8;j++)unit*=10;
                    c.seed=c.seed-c.seed/unit%10*unit+i*unit;c.digit=(c.digit+1)%9;
                }
            }
            if(k&(Accept|Back))c.editing=false;
            return;
        }
        if(k&Back){
            close();campaignSlot=-1;
            if(setupCheck)review::finish(c.shuffle && c.mapValues[0]==1 && c.playValues[0]==95 && c.row==6 && c.difficulty==2 && c.logic==1 && c.header[1] && c.values[0]==0 && c.customSpawn=="MarshSpawn.OpherBarrier" && browser.history.empty() && !c.spawnSupport() && !c.header[14]?"setup passed":"setup failed");
            return;
        }
        if(resumeWorld){
            if(k&Accept)request_world(campaignSlot);
            return;
        }
        if(k)campaignHint.clear();
        if(k&(Up|Down))c.move(k&Down?1:-1);
        if(k&(Accept|Left|Right)){
            if(c.row<4)c.adjust(k&Left?-1:1);
            else if(c.row==4){if(c.textSeed.empty()){c.editing=true;c.digit=0;}else seedEditor.begin(c.textSeed);}
            else if(c.row==5){c.textSeed.clear();c.seed=roll_seed();}
            else if(c.row==6){c.page=1;c.option=0;}
            else if(k&Accept){
                auto* slot=SaveSlotsUI::get_CurrentSaveSlot(setupUI);
                if(!slot || slot->fields.SaveSlotIndex!=campaignSlot || SaveSlotUI::get_HasSave(slot))return;
                if(c.shuffle){
                    auto folder=modloader::base_path()/"Worlds"/std::to_string(campaignSlot);
                    if(std::filesystem::exists(folder/"SandboxSaves"/std::format("saveFile{}.uberstate",campaignSlot))){
                        request_world(campaignSlot);return;
                    }
                    try{
                        campaignHint=generator.start(c,folder)?"Generating world...":"Check installed randomizer version.";
                    }catch(...){campaignHint="Could not stage generated world.";}
                    return;
                }
                auto* sequence=U::GameObject::Find(il2cpp::string_new("startGameSequence"));
                auto* action=sequence?il2cpp::unity::get_component<app::ActionSequence>(sequence,types::ActionSequence::get_class()):nullptr;
                if(!action){campaignHint="Start sequence unavailable. Please retry.";return;}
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

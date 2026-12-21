    namespace review {
        // Physical anchors are used only by the sacrificial save test.
        struct PointLocation {int group,state; float x,y;};
        constexpr PointLocation shardSites[]={
            {23987,59173,-791.0159f,-4333.0396f}, // MarshSpawn.ResilienceShard
            {23987,50415,-916.65f,-4397.33f}, // MarshSpawn.LifepactShard
            {23987,9864,-499.24f,-4409.98f}, // MarshSpawn.RecklessShard
            {24922,46311,-773.63f,-4526.525f}, // MidnightBurrows.DeflectorShard
            {21786,63545,-239.20001f,-4439.38f}, // HowlsDen.MagnetShard
            {23987,27134,-547.82f,-4528.2896f}, // HowlsDen.StickyShard
            {23987,61017,-311.181f,-4324.4873f}, // WestHollow.QuickshotShard
            {23987,62973,216.17882f,-4306.3125f}, // EastHollow.SplinterShard
            {23987,23015,-324.43f,-4133.08f}, // GladesTown.ArcingShard
            {23987,14014,-247.53546f,-4103.873f}, // GladesTown.BountyShard
            {23987,12104,-798.66003f,-3911.1501f}, // OuterWellspring.UltraGrappleShard
            {23987,53934,-999.22f,-4028.35f}, // OuterWellspring.LifeHarvestShard
            {23987,31426,-1375.77f,-3993.22f}, // InnerWellspring.ThornShard
            {23987,25996,-1284.62f,-4195.23f}, // EastPools.UltraBashShard
            {5377,40328,-1441.3499f,-4128.7153f}, // EastPools.EnergyHarvestShard
            {23987,25183,826.62494f,-3939.051f}, // WoodsMain.OverflowShard
            {23987,36359,-81.15991f,-3999.6997f}, // LowerReach.FractureShard
            {23987,897,-90.165726f,-4095.3179f}, // LowerReach.CatalystShard
            {23987,19630,-400.7699f,-3859.5312f}, // UpperReach.LifeForceShard
            {23987,986,564.18604f,-4569.2515f}, // LowerDepths.SpiritSurgeShard
            {23987,50364,1832.9f,-3933.81f}, // LowerWastes.LastStandShard
            {23987,48605,1778.5f,-3781.6401f}, // UpperWastes.TurmoilShard
        };
        static_assert(std::size(shardSites)==genesis::mapShards.size());
        void visit_point(app::SeinCharacter* p,app::Vector3 where){
            using namespace app::classes;
            auto* loader=types::InstantLoadScenesController::get_class()->static_fields->Instance;
            auto* scenes=loader?InstantLoadScenesController::get_ScenesManager(loader):nullptr;
            if(!scenes || InstantLoadScenesController::get_IsLoading(loader))return;
            scenes->fields.m_currentCameraTargetPosition.x=where.x;
            scenes->fields.m_currentCameraTargetPosition.y=where.y;
            SeinCharacter::set_Position(p,where);
            SeinCharacter::set_Speed(p,{0,0,0});
            InstantLoadScenesController::LoadScenesAtPosition(loader,nullptr,false,false);
        }
        // Seed 12345, Fragment Overflow only. Use actual world pickups and
        // spend the two collected points through the usual allocation rules.
        void test_fragments(app::SeinCharacter* player,float now,app::Vector3 home){
            using namespace app::classes;
            struct Site {float x,y;int point;bool energy;};
            constexpr Site route[]={
                {-569.7f,-4454.1f,-1,false}, // HowlsDen.LeftHC
                {-851.8f,-4403.2f,14,false}, // MarshSpawn.CaveKS
                {-439.5f,-4461.4f,1,false}, // HowlsDen.AboveDoorKS
                {-718.5f,-4277.9f,-1,false}, // MarshSpawn.GrappleHC
                {216.18f,-4306.31f,-1,true}, // EastHollow.SplinterShard
                {-773.63f,-4526.53f,-1,false} // MidnightBurrows.DeflectorShard
            };
            static size_t step=0;
            static float started=-1,lifeCap=0,manaCap=0;
            auto* loader=types::InstantLoadScenesController::get_class()->static_fields->Instance;
            if(!loader || InstantLoadScenesController::get_IsLoading(loader))return;
            if(step==std::size(route)){
                if(now-started>3)finish(talents.unspent()==1?"world ready":"fragment refund mismatch");
                return;
            }
            const auto site=route[step];
            const app::Vector3 target{site.x,site.y,home.z};
            auto* hp=player->fields.Mortality->fields.Health;
            auto* mp=player->fields.Energy;
            if(started<0){
                if(!fragment_overflow_enabled()){finish("fragment header missing");return;}
                if(step==3 && (!talents.toggle(13,0) || !talents.toggle(13,4) || !save_talents())){
                    finish("fragment allocation failed");return;
                }
                if(step==5 && (!talents.toggle(13,4) || !save_talents())){
                    finish("fragment refund failed");return;
                }
                lifeCap=SeinHealthController::get_MaxHealth(hp);
                manaCap=SeinEnergy::get_MaxEnergy(mp);
                SeinHealthController::set_Amount(hp,lifeCap*.5f);
                SeinEnergy::set_Current(mp,0.f);
                started=now;
                visit_point(player,target);
                return;
            }
            const auto elapsed=now-started;
            SeinCharacter::set_Position(player,target);
            SeinCharacter::set_Speed(player,{0,0,0});
            const float hpMax=SeinHealthController::get_MaxHealth(hp),mpMax=SeinEnergy::get_MaxEnergy(mp);
            const bool gained=site.point>=0?world_flag(site.point) && talents.budget()==int(step):
                site.energy?mpMax>manaCap:hpMax>lifeCap;
            if(!gained && elapsed<6)return;
            if(elapsed<1.6f)return;
            const float life=SeinHealthController::get_Amount(hp),mana=SeinEnergy::get_Current(mp);
            const bool both=step==3 || step==4;
            note(std::format("fragment step {} gained {} Overflow {} life {}/{} energy {}/{}",step,gained,talents.has(13,4),life,hpMax,mana,mpMax));
            if(!gained || talents.has(13,4)!=both || (site.point<0 &&
                (std::abs(life-hpMax)>.01f || std::abs(mana-(both?mpMax:0.f))>.01f))){
                finish("fragment refill mismatch");return;
            }
            U::ScreenCapture::CaptureScreenshot_1(il2cpp::string_new((modloader::base_path()/std::format("Fragment-{}.png",step)).wstring()));
            started=-1;
            if(++step==std::size(route)){visit_point(player,home);started=now;}
        }
        // The encounter check waits for native boss and shrine signals.
        void test_encounters(app::SeinCharacter* p){
            using namespace app::classes;
            static int phase=0;
            static float since=0,nextPress=0;
            static bool boss=false,shrine=false;
            float now=U::Time::get_unscaledTime();
            auto* hp=p->fields.Mortality->fields.Health;
            SeinHealthController::set_Amount(hp,SeinHealthController::get_MaxHealth(hp));
            if(phase==2 && now-since<1)return;
            if(phase==0 || phase==2){
                if(phase==0){
                    auto& mods=talents.skulls;
                    mods.mask=(1u<<Skull::Titan)|(1u<<Skull::Wrath)|(1u<<Skull::Colossus)|(1u<<Skull::Fury);
                    mods.titanBonus=60;mods.wrathBonus=70;mods.colossusBonus=40;mods.furyBonus=30;
                }
                visit_point(p,phase==0?app::Vector3{-81,-4243,home.z}:app::Vector3{-382.63f,-4337.32f,home.z});
                ++phase;since=now;bossVisibleAt=-100;
                note(phase==1?"enter beetle arena":"enter combat shrine");
                return;
            }
            if(now-since<2)return;
            if(phase==1){
                if(!boss && now-bossVisibleAt<.2f && combat.locked()){
                    boss=true;
                    U::ScreenCapture::CaptureScreenshot_1(il2cpp::string_new((modloader::base_path()/"BossLock.png").wstring()));
                    note("boss bar and combat lock active");
                }
                if((boss && now-since>12) || now-since>17){phase=2;since=now;}
                return;
            }
            if(phase==3 && !shrine && !ShrineCombat::IsAnyShrineRunning() && now-since<19){
                if(now<nextPress)return;
                nextPress=now+1.5f;
                auto* all=U::Object::FindObjectsOfType_1(il2cpp::get_runtime_type(types::ShrineCombat::get_class()));
                if(all)for(size_t i=0;i<all->max_length;i++){
                    auto* s=reinterpret_cast<app::ShrineCombat*>(all->vector[i]);
                    if(!s || !il2cpp::unity::is_valid(s) || ShrineCombat::get_DistanceToSein(s)>35)continue;
                    auto at=U::Transform::get_position(U::Component::get_transform(reinterpret_cast<app::Component_1*>(s)));
                    note(std::format("shrine at {} {} range {} ready {}",at.x,at.y,ShrineCombat::get_DistanceToSein(s),ShrineCombat::get_CanTriggerShrine(s)));
                    if(!ShrineCombat::get_IsInInteractionRadius(s)){
                        at.y+=.5f;SeinCharacter::set_Position(p,at);SeinCharacter::set_Speed(p,{0,0,0});
                    }else if(ShrineCombat::get_CanTriggerShrine(s)){
                        interactUntil=U::Time::get_time()+.55f;
                    }
                    break;
                }
                return;
            }

            if(phase==3 && !shrine && ShrineCombat::IsAnyShrineRunning() && combat.locked()){
                shrine=true;since=now;interactUntil=-1;
                note("shrine running and combat lock active");
                U::ScreenCapture::CaptureScreenshot_1(il2cpp::string_new((modloader::base_path()/"ShrineLock.png").wstring()));
                return;
            }
            finish(boss && shrine?"encounters ready":"encounters incomplete");
        }
        // Only the separate shrine reward check invokes reward handlers directly.
        void test_shrines(app::SeinCharacter* p){
            using namespace app::classes;
            static constexpr PointLocation sites[]={
                {24922,13993,-328.07f,-4564.52f},{21786,18109,-382.634f,-4337.322f},
                {44310,9902,-635.35f,-4015.19f},{58674,29265,1361.1f,-4063.04f},
                {18793,31937,212.81f,-4510.07f}
            };
            static_assert(std::size(sites)==genesis::shrinePointCount);
            static size_t site=0;
            static float since=-1;
            const auto now=U::Time::get_unscaledTime();
            if(site==std::size(sites)){
                if(talents.unspent()!=5 || talents.seekerFree()!=0){finish("shrine pool mismatch");return;}
                for(int i=0;i<5;++i){
                    if(!talents.toggle(i,4)){finish("shrine allocation failed");return;}
                }
                if(!save_talents()){finish("shrine write failed");return;}
                load_talents(false);load_talents(true);
                if(talents.budget()!=5 || talents.unspent()!=0 || talents.seekerFree()!=0){
                    finish("shrine restore failed");return;
                }
                for(int i=0;i<5;++i)if(!talents.has(i,4)){finish("lost shrine allocation");return;}
                visit_point(p,home);finish("shrines ready");return;
            }
            const auto& spot=sites[site];
            if(since<0){
                visit_point(p,{spot.x+6.f,spot.y,home.z});
                since=U::Time::get_unscaledTime();return;
            }
            if(now-since<1.6f)return;
            auto* shrines=U::Object::FindObjectsOfType_1(il2cpp::get_runtime_type(types::ShrineCombat::get_class()));
            if(shrines)for(size_t i=0;i<shrines->max_length;++i){
                auto* shrine=reinterpret_cast<app::ShrineCombat*>(shrines->vector[i]);
                if(!shrine || !il2cpp::unity::is_valid(shrine->fields.RewardsParent))continue;
                auto* parent=shrine->fields.RewardsParent;
                auto* holder=shrine->fields.m_collectablePlaceholder;
                if(!il2cpp::unity::is_valid(holder))holder=reinterpret_cast<app::CollectablePlaceholder*>(
                    U::GameObject::GetComponentInChildren_1(parent,il2cpp::get_runtime_type(types::CollectablePlaceholder::get_class()),true));
                if(!il2cpp::unity::is_valid(holder))continue;
                auto anchor=U::Transform::get_position(U::Component::get_transform(reinterpret_cast<app::Component_1*>(holder)));
                if(std::hypot(anchor.x-spot.x,anchor.y-spot.y)>35)continue;
                static size_t revealed=std::size(sites);
                if(revealed!=site){
                    revealed=site;
                    note(std::format("reveal shrine {} at {:.1f} {:.1f}",site,anchor.x,anchor.y));
                    U::GameObject::SetActive(parent,true);
                    return;
                }
                auto* instance=holder->fields.m_instance;
                if(!il2cpp::unity::is_valid(instance)){
                    // Some rewards stay hidden until the arena completion timeline.
                    static size_t spawned=std::size(sites);
                    if(now-since>2.2f && spawned!=site && !CollectablePlaceholder::get_Collected(holder) &&
                       il2cpp::unity::is_valid(holder->fields.Prefab)){
                        spawned=site;
                        note(std::format("request native shrine pickup {}",site));
                        CollectablePlaceholder::Instantiate(holder);
                    }
                    continue;
                }
                auto* reward=U::GameObject::GetComponentInChildren_1(instance,
                    il2cpp::get_runtime_type(types::ShardSlotUpgradePickup::get_class()),true);
                if(!reward)continue;
                auto pos=U::Transform::get_position(U::Component::get_transform(reward));
                if(std::hypot(pos.x-spot.x,pos.y-spot.y)>35)continue;
                auto* state=PlayerSpiritShards::get_PlayerUberStateShards(p->fields.PlayerSpiritShards);
                if(!state || !p->fields.PickupHandler || worldClient || !talents.enabled){finish("invalid shrine context");return;}
                const int slots=state->fields.m_shardSlotCount;
                for(int repeat=0;repeat<2;++repeat){
                    SeinPickupProcessor::OnCollectedShardSlotUpgrade(p->fields.PickupHandler,reinterpret_cast<app::ShardSlotUpgradePickup*>(reward));
                    if(talents.shrines.size()!=site+1 || talents.budget()!=int(site+1) || state->fields.m_shardSlotCount!=slots){
                        finish("unexpected shrine reward");return;
                    }
                }
                note(std::format("shrine {}|{} combat points {} native slots {}",spot.group,spot.state,talents.budget(),slots));
                ++site;since=-1;return;
            }
            if(now-since>5){
                note(std::format("site {} loaded shrines {}",site,shrines?shrines->max_length:0));
                if(shrines)for(size_t i=0;i<shrines->max_length;++i){
                    auto* s=reinterpret_cast<app::ShrineCombat*>(shrines->vector[i]);
                    auto* h=s->fields.m_collectablePlaceholder;
                    auto pos=U::Transform::get_position(U::Component::get_transform(reinterpret_cast<app::Component_1*>(s)));
                    note(std::format("shrine at {:.1f} {:.1f} parent {} placeholder {} instance {}",pos.x,pos.y,
                        il2cpp::unity::is_valid(s->fields.RewardsParent),il2cpp::unity::is_valid(h),
                        il2cpp::unity::is_valid(h) && il2cpp::unity::is_valid(h->fields.m_instance)));
                }
                finish("missing shrine pickup");
            }
        }
        void test_pickups(app::SeinCharacter* p){
            using namespace app::classes;
            float now=U::Time::get_unscaledTime();
            static float since=now;
            static unsigned index=0,passed=0;
            if(index>=std::size(shardSites)){
                const auto saved=talentFile;
                load_talents(false);
                load_talents(true);
                const bool restored=talentFile==saved && talents.enabled && !forge.randomized &&
                    talents.unspent()==genesis::mapPointCount && talents.budget()==genesis::mapPointCount &&
                    talents.pickups==std::set<int>(genesis::mapShards.begin(),genesis::mapShards.end());
                visit_point(p,home);
                note(std::format("Physical pickups {} budget {} restored {}",passed,talents.budget(),restored));
                finish(passed==genesis::mapPointCount && restored?"all pickups":"partial pickups");return;
            }
            const auto& site=shardSites[index];
            auto id=genesis::mapShards[index];
            static int visited=-1;
            if(visited!=int(index)){
                visited=int(index);
                visit_point(p,{site.x,site.y,home.z});
                since=U::Time::get_unscaledTime();
                return;
            }
            bool got=talents.pickups.contains(id);
            if(!got && now-since<4){
                SeinCharacter::set_Position(p,{site.x,site.y-std::min(1.5f,now-since),home.z});
                SeinCharacter::set_Speed(p,{0,0,0});
                return;
            }
            if(got && now-since<1.6f)return;
            bool shard=PlayerSpiritShards::HasShard(p->fields.PlayerSpiritShards,app::SpiritShardType__Enum(id));
            const bool equipped=PlayerSpiritShards::IsGlobalShardEquipped_1(p->fields.PlayerSpiritShards,app::SpiritShardType__Enum(id));
            if(got && !shard && !equipped && talents.unspent()==int(index)+1)++passed;
            note(std::format("location {}|{} id {} point {} shard {} equipped {} unspent {}",site.group,site.state,id,got,shard,equipped,talents.unspent()));
            ++index;since=now;
        }
    }
    namespace review {
        void run(app::GameController* game){
            using namespace app::classes;
            if(!playing()) return;
            static const bool bowTalents=bowTargets && std::filesystem::exists(modloader::base_path()/"bow-talents.flag");
            if(U::Input::GetKeyDown_1(Key::Escape) || std::filesystem::exists(modloader::base_path()/"stop.flag")){finish("stopped");return;}
            if(!inWorld || !loaded) return;
            if(shieldCheck && wheelTesting){test_shield_icons(game);return;}
            if(wheelTesting){test_wheel(game);return;}
            auto* p=regen_player();
            static float waiting=-1;
            if((pickupCheck || arsenalCheck || regenCheck) && running && !Grdk::Wrapper::get_InitializedOk() &&
                (!p || GameController::get_IsSuspended(game) || GameController::get_InputLocked(game))){
                float t=U::Time::get_unscaledTime();
                if(waiting<0)waiting=t;
                if(t-waiting>12)finish("scene timeout");
                return;
            }
            waiting=-1;
            if(!p || GameController::get_IsSuspended(game) || GameController::get_InputLocked(game) || Grdk::Wrapper::get_InitializedOk()){
                if(running) finish("lost control");
                return;
            }
            float now=U::Time::get_time();
            auto* hp=p->fields.Mortality->fields.Health;
            auto* mp=p->fields.Energy;
            if(SeinHealthController::get_Amount(hp)<=0){finish("dead");return;}
            static const auto reloadFile=modloader::base_path()/"shop-reload.flag";
            static const bool shopReload=std::filesystem::exists(reloadFile);
            if(!running){
                if(!SeinCharacter::get_IsOnGround(p) || !SeinCharacter::get_CanMove(p)) {readySince=-1;return;}
                if(readySince<0) readySince=now;
                if(now-readySince<1.2f) return;
                static bool preparedInventory=false;
                if(!preparedInventory && !shopReload){
                    home=SeinCharacter::get_Position(p);
                    auto* spells=p->fields.PlayerSpells;
                    auto* abilities=p->fields.PlayerAbilities;
                    if(!spells || !abilities){finish("no inventory");return;}
                    using A=app::AbilityType__Enum;
                    using E=app::EquipmentType__Enum;
                    auto equip=[&](A ability,E item,Slot slot){
                        if(!PlayerAbilities::HasAbility(abilities,ability)){
                            PlayerAbilities::SetAbility(abilities,ability,true);
                            SpellInventory::AddNewSpellToInventory(spells,item,true);
                        }
                        SpellInventory::UpdateBinding_2(spells,slot,item);
                    };
                    if(!PlayerAbilities::HasAbility(abilities,A::DoubleJump))
                        PlayerAbilities::SetAbility(abilities,A::DoubleJump,true);
                    equip(A::Sword,E::Weapon_Sword,Slot::ButtonX);
                    equip(A::MeditateSpell,E::Spell_Meditate,Slot::ButtonY);
                    preparedInventory=true;
                    note("ready");
                }
                if(!std::filesystem::exists(modloader::base_path()/"record.flag")) return;
                if(std::filesystem::exists(modloader::base_path()/"retry.flag")) index=20;
                talentCheck=std::filesystem::exists(modloader::base_path()/"talent.flag");
                if(sentryCheck){
                    index=25;
                    talents.enabled=true;
                    talents.pickups.insert(genesis::mapShards[0]);
                    talents.pickups.insert(genesis::mapShards[1]);
                    if(!talents.toggle(2,5) || !talents.toggle(2,4) || !talents.has(2,4)){
                        finish("Crossfire setup failed");return;
                    }
                }
                else if(burstCheck)index=26;
                else if(radiantCheck){index=2;holdBow=true;}
                else if(bowCheck)index=10;
                else if(spikeTalents)index=15;
                if(meleeTalents){
                    talents.enabled=forge.enabled=true;
                    for(int i=0;i<12;++i)talents.pickups.insert(genesis::mapShards[i]);
                    for(int node:{4,6,10,12})
                        if(!talents.toggle(0,node)){finish("Edge setup failed");return;}
                    for(int node:{7,4,5,10,13})
                        if(!talents.toggle(3,node)){finish("Smash setup failed");return;}
                    for(int node:{0,4,8})
                        if(!talents.toggle(12,node)){finish("melee offense setup failed");return;}
                }
                if(spikeTalents){
                    talents.enabled=forge.enabled=true;
                    for(int i=0;i<6;++i)talents.pickups.insert(genesis::mapShards[i]);
                    for(int node:{7,4,5,10,12})
                        if(!talents.toggle(1,node)){finish("Spike talent setup failed");return;}
                    if(!talents.toggle(12,0)){finish("Focus setup failed");return;}
                }
                if(bowTalents){
                    talents.enabled=true;
                    forge.enabled=true;
                    for(int i=0;i<10;++i)talents.pickups.insert(genesis::mapShards[i]);
                    for(int node:{4,5,6,10,13})
                        if(!talents.toggle(4,node)){finish("bow talent setup failed");return;}
                    for(int node:{0,6,8,9,11})
                        if(!talents.toggle(12,node)){finish("offense talent setup failed");return;}
                }
                running=true;
                origin=U::Time::get_unscaledTime();
                log.open(modloader::base_path()/"timeline.csv");
                if(arsenalCheck){
                    combatLog.open(modloader::base_path()/"combat.csv");
                    if(!combatLog){finish("combat report unavailable");return;}
                    combatLog<<"seconds,take,weapon,variant,charged,practice,skulls,base,effects,skull_factor,talents,launch,modified,sent,received,force_requested,force_sent,stun_sent,life_gained,energy_gained,ori_x,ori_y,enemy_x,enemy_y,native,seal"<<std::endl;
                }
                log<<"seconds,take,event,mode,context,expected,ground,air,hits,marks,ready,cast"<<std::endl;
                note("recording");
                start=now+1.f;
            }
            if(shopReload){
                if(now<start+1.f)return;
                if(issued){
                    if(now<start+3.2f)return;
                    const float cap=SeinHealthController::get_MaxHealth(hp);
                    note(std::format("restored-cast,{},{},{}",regen.name(),regen.shield,cap));
                    const bool shield=cast && !playingRegen && regen.kind==Regen::Frost &&
                        regen.phase==Regen::Aura && std::abs(regen.shield-cap*.1)<.001;
                    finish(shield?"shop restored":"restored cast failed");return;
                }
                int expected=-1;
                std::ifstream(reloadFile)>>expected;
                load_talents(true);
                restore_loadout();
                note(std::format("shop-reload,{},{},{},{},{}",expected,light_balance(),forge.owned,forge.equipped[0],talents.upgrades));
                const bool ok=expected>=0 && light_balance()==expected && !worldClient && !talentFile.empty() &&
                    talents.enabled && talents.upgrades==1 && talents.has(0,4) && talents.unspent()==3 &&
                    talents.discoveries.size()==8 && forge.enabled && forge.equipped[0]==1 && forge.recovery==Regen::Frost &&
                    forge.owned==(Forge::bit(0,1)|Forge::bit(0,5)|Forge::bit(6,3)|Forge::bit(7,4)) &&
                    forge.equipped[6]==3 && forge.equipped[7]==4;
                if(!ok || regen.kind!=Regen::Frost || arsenal.slot[0]!=1){finish("shop reload mismatch");return;}
                healUntil=now+.25f;issued=1;return;
            }
            if(pickupCheck){
                load_talents(true);
                if(talentFile.empty()){finish("no campaign file");return;}
                talents.enabled=true;
                auto* health=p->fields.Mortality->fields.Health;
                SeinHealthController::set_Amount(health,SeinHealthController::get_MaxHealth(health));
                static const bool shrineCheck=std::filesystem::exists(modloader::base_path()/"shrines.flag");
                if(shrineCheck)test_shrines(p);else test_pickups(p);
                return;
            }
            if(encounterCheck){test_encounters(p);return;}
            if(arsenalCheck || regenCheck){
                // Stream a clear firing lane in the disposable run before taking comparisons.
                static auto checkpoint=home;
                static float arrival=-1;
                static bool framed=false;
                static unsigned stage=0;
                constexpr app::Vector2 spots[]={{1509.f,-3987.f},{-490.f,-4245.f},{-959.f,-4406.f},{-799.f,-4310.f}};
                constexpr app::Vector2 hunting[]={
                    {21,-4220},{-155,-4298},{-389,-4503},{-100,-4407},{1642,-3944},
                    {-586,-4090},{-745,-3942},{-940,-4145},{1765,-3921},{-282,-4012},
                    {-667,-4329},{-1236,-3739},{-1316,-3663},{1361,-4064},{567,-4443},
                    {798,-4513},{-439,-4461},{-328,-4565}
                };
                const bool findEnemy=sentryCheck;
                if(findEnemy && stage>=std::size(hunting)){finish("no live target");return;}
                if(!findEnemy && stage>=std::size(spots)){finish("no attack site");return;}
                auto site=sentryCheck?hunting[stage]:spots[radiantCheck?(stage+1)%std::size(spots):stage];
                const bool stationary=bowTargets || spikeTalents || sealCheck || debugVariantsCheck || windCheck || wheelCheck || shieldCheck;
                if((stationary || regenCheck) && stage>0){finish("sand practice area unavailable");return;}
                if(arrival<0){
                    checkpoint={site.x,site.y+1.5f,home.z};
                    visit_point(p,checkpoint);
                    start=now+2.25f;
                    arrival=U::Time::get_unscaledTime();
                    note(std::format("travel,{:.0f},{:.0f}",site.x,site.y));
                    return;
                }
                if(!findEnemy && !framed){
                    float wait=U::Time::get_unscaledTime()-arrival;
                    if(wait>(stationary?16:8)){stage++;arrival=-1;return;}
                    if(wait<2.8f || !SeinCharacter::get_IsOnGround(p) || !SeinCharacter::get_CanMove(p))return;
                    if(stationary && !wheelCheck && !trainingEnemy.ready())return;
                    home=SeinCharacter::get_Position(p);
                    auto mask=SeinAbilityRestrictZone::GetCurrentRestrictMask();
                    note(std::format("restrictions,{}",int(mask)));
                    if(std::hypot(home.x-site.x,home.y-site.y)>12 || SeinAbilityRestrictZone::IsInside_3(app::SeinAbilityRestrictZoneMask__Enum::Attack)){
                        stage++;arrival=-1;return;
                    }
                    note(std::format("framed,{:.1f},{:.1f}",home.x,home.y));
                    U::ScreenCapture::CaptureScreenshot_1(il2cpp::string_new((modloader::base_path()/"Overlook.png").wstring()));
                    start=now+.8f;
                    if(stationary && !wheelCheck){
                        auto at=home;at.x+=shieldCheck?2.1f:sealCheck?1.45f:3.5f;at.y+=.25f;
                        if(!trainingEnemy.spawn(at)){if(wait<12){note("retry target preload");return;}finish("missing practice enemy");return;}
                        start=now+1.6f;
                    }
                    framed=true;
                }
                if(shieldCheck){
                    #include "ShieldReview.inl"
                    return;
                }
                if(regenCheck){
                    const float t=now-start;
                    if(t<0)return;
                    if(t>12){finish("regen timeout");return;}
                    static float completed=-1;
                    if(issued==0){
                        regen.reset();regen.kind=Regen::Element(index%Regen::Count);
                        const float cap=SeinHealthController::get_MaxHealth(hp);
                        const bool full=index>=Regen::Count;
                        SeinHealthController::set_Amount(hp,full?cap:Regen::presetLife(cap));
                        SeinEnergy::set_Current(mp,SeinEnergy::get_MaxEnergy(mp));
                        note(std::format("regen-start,{},{}",regen.name(),full?"full":"low"));
                        issued=1;
                    }
                    if(regen.native()){
                        if(issued==1 && t>.2f){
                            cast=false;healUntil=now+1.55f;issued=2;
                        }else if(issued==2 && now>healUntil+.5f && !playingRegen){
                            if(index<Regen::Count && !cast){finish("missing native heal");return;}
                            note(std::format("regen-end,Base,{}",SeinHealthController::get_Amount(hp)));
                            if(++index==2*Regen::Count){finish("regen ready");return;}
                            issued=0;start=now+.35f;
                        }
                        return;
                    }
                    const bool radiant=regen.kind==Regen::Radiant;
                    if(issued==1 && t>.2f){
                        healUntil=now+(radiant?1.45f:.2f);issued=2;
                    }else if(issued==2 && playingRegen && now>healUntil+.06f &&
                             (regen.phase==Regen::Aura || regen.phase==Regen::Release)){
                        note("recast-press");
                        healUntil=now+(radiant?2.1f:.18f);cast=false;issued=3;
                    }else if(issued==3 && cast && !playingRegen && regen.phase!=Regen::Casting){
                        completed=now;issued=4;
                    }else if(issued==4 && now>completed+.25f){
                        note("fresh-press");
                        healUntil=now+(radiant?1.4f:.18f);cast=false;issued=5;
                    }else if(issued==5 && cast && !playingRegen && regen.phase!=Regen::Casting){
                        note(std::format("regen-end,{},{}",regen.name(),SeinHealthController::get_Amount(hp)));
                        if(++index==2*Regen::Count){finish("regen ready");return;}
                        issued=0;start=now+.35f;
                    }
                    return;
                }
                constexpr Weapon sequence[]={Weapon::Edge,Weapon::Hammer,Weapon::Arc,Weapon::Spike,Weapon::Sentry};
                using A=app::AbilityType__Enum;
                using E=app::EquipmentType__Enum;
                constexpr A skills[]={A::Sword,A::SpiritSpearSpell,A::TurretSpell,A::Hammer,A::Bow,A::Grenade,A::ChakramSpell,A::Blaze};
                constexpr E items[]={E::Weapon_Sword,E::Spell_Spear,E::Spell_Turret,E::Weapon_Hammer,E::Weapon_Bow,E::Spell_StickyMine,E::Spell_Chakram,E::Spell_Blaze};
                static int passed=0;
                if(wheelCheck){
                    for(auto item:{E::Weapon_Sword,E::Spell_Spear,E::Spell_Turret,E::Weapon_Hammer,E::Weapon_Bow,E::Spell_StickyMine,E::Spell_Chakram,E::Spell_Blaze,E::Weapon_Torch,E::Spell_Meditate,E::Spell_Glow,E::Ability_FeatherFlap,E::Spell_ChargeJump})
                        note(std::format("wheel item {},slot {},allowed {}",int(item),EquipmentRadialSelection::GetWheelIndex(item),EquipmentWheel::IsAllowedOnWheel(item)));
                    wheelTesting=true;test_wheel(game);return;
                }
                if(debugVariantsCheck || windCheck){
                    if(pendingHealth>=0 && trainingEnemy.get()){
                        auto* vitals=Moon::Entity::get_Vitals(reinterpret_cast<app::Entity*>(trainingEnemy.get()));
                        const float current=Moon::Vitals::get_Health(vitals);
                        note(std::format("lightning health,{} to {},loss {}",pendingHealth,current,pendingHealth-current));
                        pendingHealth=-1;
                    }
                    static int icePhase=0;
                    if(windCheck && icePhase<3){
                        if(now<start)return;
                        if(!icePhase){
                            auto base=home;base.x-=1.5f;
                            auto air=home;air.x+=1.5f;air.y+=3.f;
                            emit_field(Weapon::Hammer,Affinity::Frost,base);
                            emit_field(Weapon::Hammer,Affinity::Frost,air);
                            start=now+.9f;
                        }else{
                            U::ScreenCapture::CaptureScreenshot_1(il2cpp::string_new((modloader::base_path()/(icePhase==1?"Crystals.png":"IceBurst.png")).wstring()));
                            start=now+(icePhase==1?1.27f:.9f);
                        }
                        ++icePhase;return;
                    }
                    // Keep the automated loadout transient, just like the debugger.
                    const int count=windCheck?20:genesis::debugVariants*int(Weapon::Torch)-(genesis::variantCount-8);
                    if(index>=count){
                        trainingEnemy.dismiss();
                        note(std::format("observed {} of {}",passed,count));
                        finish(passed==count?"arsenal ready":"incomplete arsenal");return;
                    }
                    float elapsed=now-start;
                    if(elapsed<0)return;
                    if(windCheck && gustAt>0 && now-gustAt>.13f){
                        gustAt=-1;
                        U::ScreenCapture::CaptureScreenshot_1(il2cpp::string_new((modloader::base_path()/std::format("Miss-{}.png",index)).wstring()));
                    }
                    // Finish spear throws before Frost Edge can leave a lingering slow on the target.
                    int slot=index<3?(index+1)%3:index,w=0;
                    if(windCheck && index>=16){
                        constexpr int replacements[]={0,4,6,2};w=replacements[index-16];slot=w?1:4;windMiss=false;
                    }else if(windCheck){
                        // Put sentries last to keep autonomous shots out of other comparisons.
                        constexpr int order[]={0,3,7,5,6,4,1,2};
                        w=order[index/2];windMiss=index%2;slot=1;
                        while(slot<=genesis::debugVariants && genesis::weapons[w][slot].element!=Affinity::Wind)++slot;
                    }else{
                    while(slot>=genesis::debugVariants-genesis::variants(w)){
                        slot-=genesis::debugVariants-genesis::variants(w);++w;
                    }
                    slot+=genesis::variants(w)+1;
                    }
                    testWeapon=Weapon(w);
                    const bool dodge=testWeapon==Weapon::Arc || testWeapon==Weapon::Burst || testWeapon==Weapon::Star;
                    if(windMiss && issued && dodge && (testWeapon==Weapon::Arc?bowConfirmed:elapsed>.62f))
                        trainingEnemy.anchor={home.x-5.8f,home.y+2.7f,home.z};
                    static int retry=0;
                    auto firingPoint=home;
                    if(testWeapon==Weapon::Spike && retry<2 && !windMiss)firingPoint.y+=3.f;
                    if(elapsed<2.6f){
                        if(elapsed<.48f)SeinCharacter::set_FaceLeft(p,false);
                        if(testWeapon==Weapon::Spike){
                            SeinCharacter::set_Position(p,firingPoint);SeinCharacter::set_Speed(p,{0,0,0});
                        }
                    }
                    if(!issued){
                        auto* spells=p->fields.PlayerSpells;
                        if(!PlayerAbilities::HasAbility(p->fields.PlayerAbilities,skills[w])){
                            PlayerAbilities::SetAbility(p->fields.PlayerAbilities,skills[w],true);
                            SpellInventory::AddNewSpellToInventory(spells,items[w],true);
                        }
                        SpellInventory::UpdateBinding_2(spells,Slot::ButtonX,items[w]);
                        effects.forget(trainingEnemy.get());seals.erase(trainingEnemy.get());
                        const float range=testWeapon==Weapon::Burst?2.3f:testWeapon==Weapon::Spike && retry==1?8.f:
                            testWeapon==Weapon::Spike || testWeapon==Weapon::Arc || testWeapon==Weapon::Sentry?3.5f:1.45f;
                        trainingEnemy.anchor={home.x+range,firingPoint.y+.25f,home.z};
                        if(windMiss && !dodge)trainingEnemy.anchor={home.x-(testWeapon==Weapon::Blaze?8.6f:5.8f),home.y+2.7f,home.z};
                        if(windMiss && dodge)trainingEnemy.anchor.x=home.x+6.f;
                        bowConfirmed=false;
                        gustHits=0;gustAt=-1;
                        if(testWeapon==Weapon::Spike){
                            auto* target=trainingEnemy.get();
                            if(!target){finish("practice target missing");return;}
                            Moon::Entity::ActivateDamageReceivers(reinterpret_cast<app::Entity*>(target));
                            spikeTarget=trainingEnemy.anchor;spikeTarget.y+=.55f;
                        }
                        SeinCharacter::set_Position(p,firingPoint);SeinCharacter::set_Speed(p,{0,0,0});
                        SeinEnergy::set_Current(mp,SeinEnergy::get_MaxEnergy(mp));
                        if(!w)change(slot);else arsenal.selectDebug(testWeapon,slot);
                        hits=layers=fieldsSeen=ground=0;debugApplied=false;
                        if(windMiss && testWeapon==Weapon::Sentry){
                            note("simulate one lost sentry shot before volley");
                            start_wind(Weapon::Sentry,1,0);
                        }
                        note(std::format("prepare,{}",arsenal.get(testWeapon).name));
                        issued=1;
                    }else if(issued==1 && elapsed>.5f){
                        if(testWeapon==Weapon::Spike){
                            auto* target=trainingEnemy.get();
                            if(!target){finish("practice target missing");return;}
                            auto* go=il2cpp::unity::get_game_object(target);
                            auto* receiver=reinterpret_cast<app::DamageReceiver*>(U::GameObject::GetComponentInChildren_1(
                                go,il2cpp::get_runtime_type(types::DamageReceiver::get_class()),true));
                            auto* col=receiver?Moon::DamageReceiver::get_Collider(receiver):nullptr;
                            if(col && il2cpp::unity::is_valid(col)){
                                auto bounds=U::Collider::get_bounds(col);
                                if(bounds.m_Extents.x>0 && bounds.m_Extents.y>0)spikeTarget=bounds.m_Center;
                                note(std::format("aim at collider,{},{},{},width {},height {}",spikeTarget.x,spikeTarget.y,spikeTarget.z,bounds.m_Extents.x*2,bounds.m_Extents.y*2));
                            }else note("aim at anchor");
                            if(windMiss)spikeTarget={home.x+5,home.y+.25f,home.z};
                        }
                        attackUntil=now+(testWeapon==Weapon::Spike?(retry==1?1.8f:.11f):testWeapon==Weapon::Burst?.065f:.15f);
                        issued=2;
                    }else if(issued==2 && elapsed>(testWeapon==Weapon::Spike?1.27f:testWeapon==Weapon::Sentry?1.5f:.78f)){
                        U::ScreenCapture::CaptureScreenshot_1(il2cpp::string_new((modloader::base_path()/std::format("Debug-{}.png",index)).wstring()));
                        issued=3;
                    }else if(issued==3 && elapsed>4.f){
                        bool ok=arsenal.slot[w]==slot && hits && debugApplied && (w?layers>0:ground>0);
                        if(windCheck && index<16){
                            ok=windMiss?((testWeapon==Weapon::Sentry?hits>0:!hits) && fieldsSeen==1 && gustHits==1):(hits>0 && fieldsSeen==0);
                            note(std::format("wind check,{},direct {},gusts {},gust hits {}",windMiss?"miss":"hit",hits,fieldsSeen,gustHits));
                        }else if(arsenal.get(testWeapon).element==Affinity::Wind && fieldsSeen)ok=false;
                        if(!windCheck && !hits && retry<2){
                            ++retry;
                            note(std::format("miss,{},retry {}",arsenal.get(testWeapon).name,retry));
                            start=now+.25f;issued=0;return;
                        }
                        retry=0;
                        if(ok)++passed;
                        note(std::format("result,{},{},layers {},hits {},effect {},ground {}",arsenal.get(testWeapon).name,ok,layers,hits,debugApplied,ground));
                        ++index;issued=0;start=now+.25f;
                    }
                    return;
                }
                constexpr int meleeEnd=int(std::size(meleeTakes));
                const int meleeCount=meleeTalents?meleeEnd+10:6;
                if(meleeTalents && index>=meleeEnd && index<meleeCount){
                    if(now<start)return;
                    const bool star=index<meleeEnd+5;
                    const int variant=(index-meleeEnd)%5;
                    const int tree=star?15:16;
                    static bool captured=false;
                    const auto ability=star?A::ChakramSpell:A::Blaze;
                    const auto item=star?E::Spell_Chakram:E::Spell_Blaze;
                    if(!issued){
                        talents.selected.fill(0);
                        captured=false;layers=fieldsSeen=0;
                        effects.forget(trainingEnemy.get());seals.erase(trainingEnemy.get());
                        for(int n:{5,4,9})if(!talents.toggle(tree,n)){finish("branch allocation failed");return;}
                        if(!talents.toggle(12,0) || !talents.toggle(13,1)){finish("general setup failed");return;}
                        auto* spells=p->fields.PlayerSpells;
                        if(!PlayerAbilities::HasAbility(p->fields.PlayerAbilities,ability)){
                            PlayerAbilities::SetAbility(p->fields.PlayerAbilities,ability,true);
                            SpellInventory::AddNewSpellToInventory(spells,item,true);
                        }
                        SpellInventory::UpdateBinding_2(spells,Slot::ButtonX,item);
                        SeinCharacter::set_Position(p,home);
                        SeinCharacter::set_Speed(p,{0,0,0});
                        SeinEnergy::set_Current(mp,SeinEnergy::get_MaxEnergy(mp)-1.f);
                        hits=0;testWeapon=star?Weapon::Star:Weapon::Blaze;arsenal.select(testWeapon,variant);issued=1;
                        note(std::format("prepare,{}",arsenal.get(testWeapon).name));
                    }else if(issued==1 && now-start>.5f){
                        attackUntil=now+.16f;issued=2;
                    }else if(issued==2 && !captured && now-start>(star?.70f:.84f)){
                        captured=true;
                        U::ScreenCapture::CaptureScreenshot_1(il2cpp::string_new((modloader::base_path()/std::format("Weapon-{}.png",index)).wstring()));
                    }else if(issued==2 && now-start>4.f){
                        auto element=arsenal.get(testWeapon).element;
                        auto* enemy=trainingEnemy.get();
                        bool applied=element==Affinity::Original?!effects.marked(enemy):
                            element==Affinity::Ember?effects.markFactor(enemy)==1.25:
                            element==Affinity::Umbral?effects.markFactor(enemy)==.75:
                            element==Affinity::Radiant?effects.ready(enemy):
                            element==Affinity::Storm?hits>=2:element==Affinity::Wind?!fieldsSeen:fieldsSeen>0;
                        if(variant && !layers)applied=false;
                        if(hits && applied)++passed;
                        note(std::format("result,{},{},{}",arsenal.get(testWeapon).name,hits>0 && applied,layers));
                        ++index;issued=0;start=now+.2f;
                    }
                    return;
                }
                if(index>=(sealCheck?meleeCount:bowCheck?15:spikeTalents?20:sentryCheck?30:36)){
                    int count=sealCheck?meleeCount:radiantCheck || sentryCheck?5:burstCheck || bowCheck || spikeTalents?10:41;
                    note(std::format("observed {} of {}",passed,count));
                    if(stationary && !wheelCheck){
                        bool valid=trainingEnemy.started && trainingEnemy.get() && trainingEnemy.hits>=count;
                        trainingEnemy.dismiss();
                        if(!valid || trainingEnemy.get() || trainingEnemy.pendingScene){finish("target cleanup failed");return;}
                        note("practice target removed");
                    }
                    finish(passed==count?"arsenal ready":"incomplete arsenal");return;
                }
                if(findEnemy)SeinHealthController::set_Amount(hp,SeinHealthController::get_MaxHealth(hp));
                if(now<start)return;
                // Wait out Frenzy on the practice target. Only the charged
                // Radiant follow-up intentionally uses a previous shot's mark.
                static float healthBefore=0;
                if((sealCheck || spikeTalents) && !issued){
                    auto* target=trainingEnemy.get();
                    if(!target){finish("missing seal target");return;}
                    healthBefore=Moon::Vitals::get_Health(Moon::Entity::get_Vitals(reinterpret_cast<app::Entity*>(target)));
                    if(sealCheck && (meleeTalents?meleeTakes[index].breaks:(index==3 || index==5))!=effects.ready(target)){finish("unexpected seal readiness");return;}
                }
                if(stationary && !sealCheck && !issued && !(index==14 && holdBow)){
                    auto* target=trainingEnemy.get();
                    if(!target){finish("practice target missing");return;}
                    if(effects.sealed(target)){finish("unexpected seal before bow test");return;}
                    if(effects.marked(target)){
                        note("waiting for previous weapon effect to expire");
                        start=now+.25f;return;
                    }
                }
                float t=now-start;
                const bool distant=(bowTalents || spikeTalents) && index%2 && index!=15;
                const bool elevated=distant || spikeTalents;
                if(elevated && t<2.6f){
                    // Clear terrain and avoid Spike's ground jump shifting the measured range.
                    auto raised=home;raised.y+=3.f;
                    trainingEnemy.anchor={raised.x+(distant?8.f:3.5f),raised.y+.25f,raised.z};
                    SeinCharacter::set_Position(p,raised);
                    SeinCharacter::set_Speed(p,{0,0,0});
                }
                if(issued==0){
                    testWeapon=(!sentryCheck && index>=26)?Weapon::Burst:(!sentryCheck && index==25)?Weapon::Edge:sequence[std::min(index/5,4)];
                    if(meleeTalents)testWeapon=meleeTakes[index].weapon;
                    else if(sealCheck)testWeapon=(index==1 || index==3 || index==4)?Weapon::Hammer:Weapon::Edge;
                    int w=int(testWeapon);
                    auto* spells=p->fields.PlayerSpells;
                    auto* abilities=p->fields.PlayerAbilities;
                    if(!PlayerAbilities::HasAbility(abilities,skills[w])){
                        PlayerAbilities::SetAbility(abilities,skills[w],true);
                        SpellInventory::AddNewSpellToInventory(spells,items[w],true);
                    }
                    if(testWeapon==Weapon::Arc && !PlayerAbilities::HasAbility(abilities,A::BowCharge))
                        PlayerAbilities::SetAbility(abilities,A::BowCharge,true);
                    SpellInventory::UpdateBinding_2(spells,Slot::ButtonX,items[w]);
                    if(meleeTalents){
                        auto slot=meleeTakes[index].slot;
                        if(w==0)change(slot);else arsenal.select(testWeapon,slot);
                        SeinHealthController::set_Amount(hp,SeinHealthController::get_MaxHealth(hp)-1.f);
                    }else if(sealCheck){
                        if(w==0)change(index==2?2:0);
                        else arsenal.select(testWeapon,index==4?4:0);
                    }else if(w==0)change(index==25?5:index%5);else arsenal.select(testWeapon,testWeapon==Weapon::Burst?(index-26)/2:sentryCheck && index==26?3:sentryCheck && index==28?1:index%5);
                    if(findEnemy){
                        const float offset=index==26 || index==28?6.25f:3.5f;
                        auto* live=U::Object::FindObjectsOfType_1(il2cpp::get_runtime_type(types::DamageReceiver::get_class()));

                        float nearest=70.f;
                        bool mobile=false;
                        if(live)for(size_t n=0;n<live->max_length;n++){
                            auto* r=reinterpret_cast<app::DamageReceiver*>(live->vector[n]);
                            if(!r || !il2cpp::unity::is_valid(r) || !r->fields.m_enemyEntity)continue;
                            auto* col=Moon::DamageReceiver::get_Collider(r);
                            if(!col || !il2cpp::unity::is_valid(col))continue;
                            auto bounds=U::Collider::get_bounds(col);
                            auto b=bounds.m_Center;
                            float d=std::hypot(b.x-checkpoint.x,b.y-checkpoint.y);
                            app::CharacterPlatformMovement* mover=nullptr;
                            bool walks=Moon::EnemyEntity::TryGetPlatformMovement(r->fields.m_enemyEntity,&mover) && mover;
                            if(d>45 || (mobile && !walks) || (walks==mobile && d>=nearest) || bounds.m_Extents.x<=0 || bounds.m_Extents.x>3 || bounds.m_Extents.y<=0)continue;

                            mobile=walks;
                            note(std::format("candidate,{},{}",il2cpp::unity::get_object_name(r->fields.m_enemyEntity),walks));
                            nearest=d;
                            home={b.x-offset,b.y+.4f,checkpoint.z};
                        }

                        if(nearest==70.f){
                            auto* enemies=U::Object::FindObjectsOfType_1(il2cpp::get_runtime_type(types::EnemyEntity::get_class()));
                            if(enemies)for(size_t n=0;n<enemies->max_length;n++){
                                auto* obj=enemies->vector[n];
                                if(!obj || !il2cpp::unity::is_valid(obj))continue;
                                auto b=U::Transform::get_position(U::Component::get_transform(reinterpret_cast<app::Component_1*>(obj)));
                                float d=std::hypot(b.x-checkpoint.x,b.y-checkpoint.y);
                                if(d>=nearest)continue;
                                nearest=d;
                                home={b.x-offset,b.y+.4f,checkpoint.z};
                            }
                        }
                        if(nearest==70.f || nearest>45.f){
                            note(std::format("skip site,receivers {},nearest {:.1f}",live?live->max_length:0,nearest));
                            arrival=-1;stage++;return;
                        }
                        note(std::format("target,{:.1f},{:.1f}",home.x+offset,home.y-.4f));
                    }
                    auto firingPoint=home;
                    if(bowTalents || spikeTalents){
                        if(elevated)firingPoint.y+=3.f;
                        else trainingEnemy.anchor={home.x+3.5f,home.y+.25f,home.z};
                        if(spikeTalents){spikeTarget=trainingEnemy.anchor;spikeTarget.y+=.55f;}
                        note(std::format("target range,{}",trainingEnemy.anchor.x-firingPoint.x));
                    }
                    SeinCharacter::set_Position(p,firingPoint);
                    SeinCharacter::set_Speed(p,{0,0,0});
                    SeinEnergy::set_Current(mp,SeinEnergy::get_MaxEnergy(mp));
                    hits=fieldsSeen=visuals=layers=shots=0;armedShot=false;burstConfirmed=false;
                    bowConfirmed=false;switchedBow=switchedSpike=impactVariant=-1;
                    if(testWeapon==Weapon::Arc)note(holdBow?"expect,charged":"expect,quick");
                    if(testWeapon==Weapon::Burst)note(index%2?"expect,charged":"expect,quick");
                    note(std::format("prepare,{}",arsenal.get(testWeapon).name));
                    issued=1;
                }
                if(issued==1 && t>.48f){
                    attackUntil=now+(testWeapon==Weapon::Burst?(index%2?1.4f:.065f):testWeapon==Weapon::Spike?.72f:testWeapon==Weapon::Arc?(holdBow?1.32f:.26f):.11f);
                    if(spikeTalents){
                        attackUntil=now+(holdSpike?1.8f:.11f);
                        note(holdSpike?"expect,held":"expect,tap");
                    }
                    note(std::format("press,{}",arsenal.get(testWeapon).name));
                    issued=2;
                }
                if(t>(sealCheck?4.9f:testWeapon==Weapon::Burst?5.f:testWeapon==Weapon::Sentry?4.f:testWeapon==Weapon::Arc?4.7f:testWeapon==Weapon::Spike || testWeapon==Weapon::Hammer?3.6f:2.5f)){
                    bool seen=(index%5 || (!sentryCheck && index==25))?layers>0:visuals>0 || (testWeapon==Weapon::Edge && ground>0);
                    if(testWeapon==Weapon::Arc)seen=seen && bowConfirmed;
                    if(testWeapon==Weapon::Burst)seen=burstConfirmed && (index<28?visuals>0:layers>0) && ((index-26)/2!=2 || fieldsSeen>0);
                    if(findEnemy || stationary){
                        if(stationary && !wheelCheck){
                            if(sealCheck){
                                seen=hits>0 && effects.sealed(trainingEnemy.get())==(meleeTalents?arsenal.get(testWeapon).element==Affinity::Radiant:(index==2 || index==4));
                            }else if(spikeTalents){
                                const bool restored=switchedSpike==(index-15+1)%5 && arsenal.slot[int(Weapon::Spike)]==switchedSpike;
                                note(std::format("spike impact variant,{},selection restored,{}",impactVariant,restored));
                                seen=seen && restored && impactVariant==index-15 && (index==16 || index==17 || !fieldsSeen);
                            }else seen=seen && impactVariant==index-10;
                            if(holdBow){
                                const bool restored=switchedBow==(index-10+1)%5 && arsenal.slot[int(Weapon::Arc)]==switchedBow;
                                note(std::format("post-impact selection,{},{}",switchedBow,restored));
                                seen=seen && restored;
                            }
                            auto* target=trainingEnemy.get();
                            if(!target){finish("practice target missing");return;}
                            if(sealCheck || spikeTalents){
                                const float health=Moon::Vitals::get_Health(Moon::Entity::get_Vitals(reinterpret_cast<app::Entity*>(target)));
                                note(std::format("target health loss,{}",healthBefore-health));
                            }
                            auto at=U::Transform::get_position(U::Component::get_transform(reinterpret_cast<app::Component_1*>(target)));
                            float dx=at.x-trainingEnemy.anchor.x,dy=at.y-trainingEnemy.anchor.y;
                            note(std::format("target displacement,{:.4f},{:.4f}",dx,dy));
                            if(std::hypot(dx,dy)>.05f){finish("practice target moved");return;}
                        }
                        seen=seen && hits>0 && (stationary || (shots>0 && (index!=26 || fieldsSeen>0)));
                        static int misses=0;
                        if(bowTargets && !seen && misses++<2){
                            note("no confirmed hit,realigning");
                            issued=0;start=now+.2f;return;
                        }
                        misses=0;
                        if(!seen && !stationary && stage+1<std::size(hunting)){
                            note("no confirmed shot damage,trying next site");
                            stage++;arrival=-1;issued=0;return;
                        }
                    }
                    if(!sentryCheck && !meleeTalents && (index==6 || index==7 || index==13 || index==16 || index==17))
                        seen=seen && fieldsSeen>0;
                    if(!index && !seen && !sealCheck){
                        note("no baseline swing,relocating");
                        stage++;arrival=-1;issued=0;framed=false;return;
                    }
                    if(seen)++passed;
                    note(std::format("result,{},{},{}",stationary && !sealCheck?genesis::weapons[int(testWeapon)][index%5].name:arsenal.get(testWeapon).name,seen,layers));
                    if(radiantCheck){
                        constexpr int lightTakes[]={2,9,14,32,33,36};
                        static int takeNumber=0;
                        index=lightTakes[++takeNumber];
                    }else if(spikeTalents && !holdSpike){
                        holdSpike=true;
                    }else if(testWeapon==Weapon::Arc && !holdBow){
                        holdBow=true;
                    }else{
                        holdSpike=false;
                        holdBow=false;
                        ++index;
                    }
                    issued=0;start=now+.14f;
                }
                return;
            }
            if(talentCheck){
                float t=now-start;
                if(t<0)return;
                static const bool storeTrial=std::filesystem::exists(modloader::base_path()/"shop.flag");
                static bool captured=false;
                if(storeTrial && index==0)combat.damage(1);
                if(storeTrial && !captured && t>1.5f){
                    captured=true;
                    U::ScreenCapture::CaptureScreenshot_1(il2cpp::string_new((modloader::base_path()/"CombatHud.png").wstring()));
                }
                if(index==0){
                    regen.reset();regen.kind=Regen::Fire;
                    SeinHealthController::set_Amount(hp,Regen::presetLife(SeinHealthController::get_MaxHealth(hp)));
                    index=1;
                }
                if(index==1 && t>.2f){healUntil=now+.25f;index=2;}
                // Press again while the first animation is still active, then
                // once after the second completes to cover both input paths.
                if(index==2 && playingRegen && regen.phase==Regen::Aura){
                    note("recast-press");healUntil=now+.18f;index=3;
                }
                if(index==3 && t>4.2f){healUntil=now+.25f;index=4;}
                if(t>6.5f){
                    auto* menu=Game::UI::get_Menu();
                    if(!menu){finish("menu unavailable");return;}
                    finish("opening-talents");
                    MenuScreenManager::ShowMenuScreen(menu,app::MenuScreenManager_Screens__Enum::Shards,true,false,true);
                }
                return;
            }
            if(index>=int(takes.size())){
                SeinCharacter::set_Position(p,home);
                SeinCharacter::set_Speed(p,{0,0,0});
                finish("complete");return;
            }
            auto take=takes[index];
            static bool prepared=false;
            if(now<start) return;
            if(!prepared){
                if(sample.move || !tints.empty()){
                    if(now-start>3.f) finish("sword busy");
                    return;
                }
                change(take.affinity);
                regen.reset(); stockHeal=take.recovery==-1;
                if(take.recovery>=0) regen.kind=Regen::Element(take.recovery);
                auto anchor=home;
                if(take.enemy){
                    auto* live=U::Object::FindObjectsOfType_1(il2cpp::get_runtime_type(types::DamageReceiver::get_class()));
                    float nearest=70.f;
                    note(std::format("scan,{},{:.1f},{:.1f}",live?live->max_length:0,home.x,home.y));
                    bool found=false;
                    if(live) for(size_t n=0;n<live->max_length;n++){
                        auto* r=reinterpret_cast<app::DamageReceiver*>(live->vector[n]);
                        if(!r || !il2cpp::unity::is_valid(r) || !r->fields.m_enemyEntity) continue;
                        auto* col=Moon::DamageReceiver::get_Collider(r);
                        if(!col || !il2cpp::unity::is_valid(col)) continue;
                        auto bounds=U::Collider::get_bounds(col);
                        auto b=bounds.m_Center;
                        if(bounds.m_Extents.x<=0 || bounds.m_Extents.x>3 || bounds.m_Extents.y<=0) continue;
                        auto d=std::hypot(b.x-home.x,b.y-home.y);
                        if(d>=nearest) continue;
                        nearest=d;found=true;
                        anchor.x=b.x-(1.4f+bounds.m_Extents.x)*SeinCharacter::get_FacingDirection(p);
                        anchor.y=b.y+.35f;
                    }
                    if(!found){
                        auto* entities=U::Object::FindObjectsOfType_1(il2cpp::get_runtime_type(types::EnemyEntity::get_class()));
                        if(entities) for(size_t n=0;n<entities->max_length;n++){
                            auto* obj=entities->vector[n];
                            if(!obj || !il2cpp::unity::is_valid(obj)) continue;
                            auto b=U::Transform::get_position(U::Component::get_transform(reinterpret_cast<app::Component_1*>(obj)));
                            auto d=std::hypot(b.x-home.x,b.y-home.y);
                            note(std::format("candidate,{:.1f},{:.1f}",b.x,b.y));
                            if(d>=nearest) continue;
                            nearest=d;found=true;
                            anchor.x=b.x-1.6f*SeinCharacter::get_FacingDirection(p);
                            anchor.y=b.y+.4f;
                        }
                    }
                    note(std::format("target,{},{:.1f}",found?"live":"absent",nearest));
                }
                SeinCharacter::set_Position(p,anchor);
                SeinCharacter::set_Speed(p,{0,0,0});
                float cap=SeinHealthController::get_MaxHealth(hp);
                SeinHealthController::set_Amount(hp,take.recovery==-2?cap:Regen::presetLife(cap));
                SeinEnergy::set_Current(mp,SeinEnergy::get_MaxEnergy(mp));
                issued=ground=air=hits=marks=0;
                sealReady=cast=false;
                jumpUntil=attackUntil=healUntil=-1;
                start=now;
                prepared=true;
                std::string mode=stockHeal?"Original":take.recovery>=0?regen.name():stock?"Original":active.affinity;
                note(std::format("start,{},{},{}",mode,take.enemy?"enemy":take.recovery!=-2?"regen":take.air?"air":"ground",take.strikes));
            }
            float t=now-start;
            if(take.air && t>=.16f && jumpUntil<0) jumpUntil=now+.26f;
            if(take.air && take.strikes==5 && t>=.52f && jumpUntil<start+.52f){
                jumpUntil=now+.25f;
                note("double-jump-input");
            }
            if(press(take,issued,t)){
                attackUntil=now+.085f;
                ++issued;
            }
            if(take.recovery!=-2 && t>=.27f && healUntil<0) healUntil=now+(take.recovery==1?4.25f:take.recovery==-1?1.55f:2.4f);
            if(t>=duration(take)){
                note(std::format("end,,,,{},{},{},{},{},{}",ground,air,hits,marks,int(sealReady),int(cast)));
                ++index;
                prepared=false;
                start=now+.26f;
            }
        }
    }

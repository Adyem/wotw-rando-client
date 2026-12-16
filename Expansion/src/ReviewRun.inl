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
        // Only the disposable shrine run invokes the reward handler directly.
        // Stream actual reward objects, but do not simulate entire arena waves.
        void test_shrines(app::SeinCharacter* p){
            using namespace app::classes;
            static constexpr PointLocation sites[]={
                {24922,13993,-328.07f,-4564.52f},{21786,18109,-382.634f,-4337.322f},
                {44310,9902,-635.35f,-4015.19f},{58674,29265,1361.1f,-4063.04f},
                {18793,31937,212.81f,-4510.07f}
            };
            static_assert(std::size(sites)==genesis::buildCount);
            static size_t site=0;
            static float since=-1;
            const auto now=U::Time::get_unscaledTime();
            if(site==std::size(sites)){
                // One synthetic shared point and one Seeker point in this copy.
                talents.pickups.insert(genesis::mapShards[0]);
                talents.discoveries.insert({"test-a","test-b","test-c"});
                if(!talents.toggle(7,1)){finish("seeker setup failed");return;}
                for(int i=0;i<6;++i){
                    if(talents.profile!=i || talents.unspent()!=1 || !talents.toggle(i,0) ||
                       !talents.nextBuild() || !save_talents()){finish("build write failed");return;}
                }
                for(int i=0;i<6;++i){
                    load_talents(false);load_talents(true);
                    if(talents.profile!=i || talents.unspent()!=0 || !talents.has(i,0) || !talents.has(7,1) ||
                       talents.seekerFree()!=0 || !talents.nextBuild() || !save_talents()){
                        finish("build restore failed");return;
                    }
                    note(std::format("restored build {} with Magnet",i+1));
                }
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
                    if(talents.shrines.size()!=site+1 || talents.budget()!=0 || state->fields.m_shardSlotCount!=slots){
                        finish("unexpected shrine reward");return;
                    }
                }
                note(std::format("shrine {}|{} builds {} points {} native slots {}",spot.group,spot.state,talents.shrines.size()+1,talents.budget(),slots));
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
                    talents.unspent()==genesis::pointCount && talents.budget()==genesis::pointCount &&
                    talents.pickups==std::set<int>(genesis::mapShards.begin(),genesis::mapShards.end());
                visit_point(p,home);
                note(std::format("Physical pickups {} budget {} restored {}",passed,talents.budget(),restored));
                finish(passed==genesis::pointCount && restored?"all pickups":"partial pickups");return;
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
            if(U::Input::GetKeyDown_1(Key::Escape) || std::filesystem::exists(modloader::base_path()/"stop.flag")){finish("stopped");return;}
            if(!inWorld || !loaded) return;
            auto* p=regen_player();
            static float waiting=-1;
            if((pickupCheck || arsenalCheck) && running && !Grdk::Wrapper::get_InitializedOk() &&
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
            if(!running){
                if(!SeinCharacter::get_IsOnGround(p) || !SeinCharacter::get_CanMove(p)) {readySince=-1;return;}
                if(readySince<0) readySince=now;
                if(now-readySince<1.2f) return;
                static bool preparedInventory=false;
                if(!preparedInventory){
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
                if(sentryCheck)index=25;
                else if(burstCheck)index=26;
                else if(radiantCheck){index=2;holdBow=true;}
                else if(bowCheck)index=bowTargets?11:10;
                running=true;
                origin=U::Time::get_unscaledTime();
                log.open(modloader::base_path()/"timeline.csv");
                if(arsenalCheck){
                    combatLog.open(modloader::base_path()/"combat.csv");
                    if(!combatLog){finish("combat report unavailable");return;}
                    combatLog<<"seconds,take,weapon,variant,charged,practice,skulls,base,effects,skull_factor,talents,launch,modified,sent,received,force_requested,force_sent,stun_sent,life_gained,energy_gained"<<std::endl;
                }
                log<<"seconds,take,event,mode,context,expected,ground,air,hits,marks,ready,cast"<<std::endl;
                note("recording");
                start=now+1.f;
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
            if(arsenalCheck){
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
                if(bowTargets && stage>0){finish("sand practice area unavailable");return;}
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
                    if(wait>8){stage++;arrival=-1;return;}
                    if(wait<2.8f || !SeinCharacter::get_IsOnGround(p) || !SeinCharacter::get_CanMove(p))return;
                    if(bowTargets && !trainingEnemy.ready())return;
                    home=SeinCharacter::get_Position(p);
                    auto mask=SeinAbilityRestrictZone::GetCurrentRestrictMask();
                    note(std::format("restrictions,{}",int(mask)));
                    if(std::hypot(home.x-site.x,home.y-site.y)>12 || SeinAbilityRestrictZone::IsInside_3(app::SeinAbilityRestrictZoneMask__Enum::Attack)){
                        stage++;arrival=-1;return;
                    }
                    note(std::format("framed,{:.1f},{:.1f}",home.x,home.y));
                    U::ScreenCapture::CaptureScreenshot_1(il2cpp::string_new((modloader::base_path()/"Overlook.png").wstring()));
                    start=now+.8f;
                    if(bowTargets){
                        auto at=home;at.x+=3.5f;at.y+=.25f;
                        if(!trainingEnemy.spawn(at)){finish("missing practice enemy");return;}
                        start=now+1.6f;
                    }
                    framed=true;
                }
                constexpr Weapon sequence[]={Weapon::Edge,Weapon::Hammer,Weapon::Arc,Weapon::Spike,Weapon::Sentry};
                using A=app::AbilityType__Enum;
                using E=app::EquipmentType__Enum;
                constexpr A skills[]={A::Sword,A::SpiritSpearSpell,A::TurretSpell,A::Hammer,A::Bow,A::Grenade};
                constexpr E items[]={E::Weapon_Sword,E::Spell_Spear,E::Spell_Turret,E::Weapon_Hammer,E::Weapon_Bow,E::Spell_StickyMine};
                static int passed=0;
                if(index>=(bowCheck?15:sentryCheck?30:36)){
                    int count=bowTargets?8:radiantCheck || sentryCheck?5:burstCheck || bowCheck?10:41;
                    note(std::format("observed {} of {}",passed,count));
                    if(bowTargets){
                        bool valid=trainingEnemy.started && trainingEnemy.get() && trainingEnemy.hits>=count;
                        trainingEnemy.dismiss();
                        if(!valid || trainingEnemy.get() || trainingEnemy.pendingScene){finish("target cleanup failed");return;}
                        note("practice target removed");
                    }
                    finish(passed==count?"arsenal ready":"incomplete arsenal");return;
                }
                if(findEnemy)SeinHealthController::set_Amount(hp,SeinHealthController::get_MaxHealth(hp));
                if(now<start)return;
                float t=now-start;
                if(issued==0){
                    testWeapon=(!sentryCheck && index>=26)?Weapon::Burst:(!sentryCheck && index==25)?Weapon::Edge:sequence[std::min(index/5,4)];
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
                    if(w==0)change(index==25?5:index%5);else arsenal.select(testWeapon,testWeapon==Weapon::Burst?(index-26)/2:sentryCheck && index==26?3:sentryCheck && index==28?1:index%5);
                    if(findEnemy){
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
                            home={b.x-3.5f,b.y+.4f,checkpoint.z};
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
                                home={b.x-3.5f,b.y+.4f,checkpoint.z};
                            }
                        }
                        if(nearest==70.f || nearest>45.f){
                            note(std::format("skip site,receivers {},nearest {:.1f}",live?live->max_length:0,nearest));
                            arrival=-1;stage++;return;
                        }
                        note(std::format("target,{:.1f},{:.1f}",home.x+3.5f,home.y-.4f));
                    }
                    SeinCharacter::set_Position(p,home);
                    SeinCharacter::set_Speed(p,{0,0,0});
                    SeinEnergy::set_Current(mp,SeinEnergy::get_MaxEnergy(mp));
                    hits=fieldsSeen=visuals=layers=shots=0;armedShot=false;burstConfirmed=false;
                    bowConfirmed=false;
                    if(testWeapon==Weapon::Arc)note(holdBow?"expect,charged":"expect,quick");
                    if(testWeapon==Weapon::Burst)note(index%2?"expect,charged":"expect,quick");
                    note(std::format("prepare,{}",arsenal.get(testWeapon).name));
                    issued=1;
                }
                if(issued==1 && t>.48f){
                    attackUntil=now+(testWeapon==Weapon::Burst?(index%2?1.4f:.065f):testWeapon==Weapon::Spike?.72f:testWeapon==Weapon::Arc?(holdBow?1.32f:.26f):.11f);
                    note(std::format("press,{}",arsenal.get(testWeapon).name));
                    issued=2;
                }
                if(t>(testWeapon==Weapon::Burst?5.f:testWeapon==Weapon::Sentry?4.f:testWeapon==Weapon::Arc?4.7f:testWeapon==Weapon::Spike || testWeapon==Weapon::Hammer?3.6f:2.5f)){
                    bool seen=(index%5 || (!sentryCheck && index==25))?layers>0:visuals>0 || (testWeapon==Weapon::Edge && ground>0);
                    if(testWeapon==Weapon::Arc)seen=seen && bowConfirmed;
                    if(testWeapon==Weapon::Burst)seen=burstConfirmed && (index<28?visuals>0:layers>0) && ((index-26)/2!=2 || fieldsSeen>0);
                    if(findEnemy || bowTargets){
                        if(bowTargets){
                            auto* target=trainingEnemy.get();
                            if(!target){finish("practice target missing");return;}
                            auto at=U::Transform::get_position(U::Component::get_transform(reinterpret_cast<app::Component_1*>(target)));
                            float dx=at.x-trainingEnemy.anchor.x,dy=at.y-trainingEnemy.anchor.y;
                            note(std::format("target displacement,{:.4f},{:.4f}",dx,dy));
                            if(std::hypot(dx,dy)>.05f){finish("practice target moved");return;}
                        }
                        seen=seen && hits>0 && (bowTargets || (shots>0 && (index!=26 || fieldsSeen>0)));
                        static int misses=0;
                        if(bowTargets && !seen && misses++<2){
                            note("no confirmed hit,realigning");
                            issued=0;start=now+.2f;return;
                        }
                        misses=0;
                        if(!seen && !bowTargets && stage+1<std::size(hunting)){
                            note("no confirmed shot damage,trying next site");
                            stage++;arrival=-1;issued=0;return;
                        }
                    }
                    if(!sentryCheck && (index==6 || index==7 || index==13 || index==16 || index==17 || index==25))
                        seen=seen && fieldsSeen>0;
                    if(!index && !seen){
                        note("no baseline swing,relocating");
                        stage++;arrival=-1;issued=0;framed=false;return;
                    }
                    if(seen)++passed;
                    note(std::format("result,{},{},{}",arsenal.get(testWeapon).name,seen,layers));
                    if(radiantCheck){
                        constexpr int lightTakes[]={2,9,14,32,33,36};
                        static int takeNumber=0;
                        index=lightTakes[++takeNumber];
                    }else if(testWeapon==Weapon::Arc && !holdBow){
                        holdBow=true;
                    }else{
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

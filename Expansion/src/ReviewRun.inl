    namespace review {
        void run(app::GameController* game){
            using namespace app::classes;
            if(!playing()) return;
            if(U::Input::GetKeyDown_1(Key::Escape) || std::filesystem::exists(modloader::base_path()/"stop.flag")){finish("stopped");return;}
            if(!inWorld || !loaded) return;
            auto* p=regen_player();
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
                if(!std::filesystem::exists(modloader::base_path()/"ready.flag")){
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
                    std::ofstream(modloader::base_path()/"ready.flag")<<"ready";
                    note("ready");
                }
                if(!std::filesystem::exists(modloader::base_path()/"record.flag")) return;
                if(std::filesystem::exists(modloader::base_path()/"retry.flag")) index=20;
                talentCheck=std::filesystem::exists(modloader::base_path()/"talent.flag");
                running=true;
                origin=U::Time::get_unscaledTime();
                log.open(modloader::base_path()/"timeline.csv");
                log<<"seconds,take,event,mode,context,expected,ground,air,hits,marks,ready,cast"<<std::endl;
                note("recording");
                start=now+1.f;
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
                if(index==2 && t>2.2f){healUntil=now+.25f;index=3;}
                if(index==3 && t>4.5f){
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

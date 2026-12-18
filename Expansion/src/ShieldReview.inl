                    if(now<start)return;
                    static float last=0;
                    auto shot=[&](const char* phase){
                        auto file=std::format("Shield-{}-{}.png",index,phase);
                        U::ScreenCapture::CaptureScreenshot_1(il2cpp::string_new((modloader::base_path()/file).wstring()));
                        note(std::format("{},age {:.2f},capacity {:.2f},left {:.2f},slow {}",file,barrier.age,barrier.capacity,barrier.left,slows.size()));
                    };
                    if(!issued){
                        if(index>=7){trainingEnemy.dismiss();wheelTesting=true;test_shield_icons(game);return;}
                        if(index==0){
                            auto* target=trainingEnemy.get();
                            auto* go=il2cpp::unity::get_game_object(target);
                            auto receivers=il2cpp::unity::get_components_in_children<app::DamageReceiver>(go,types::DamageReceiver::get_class());
                            note(std::format("shield target receivers {},alive {}",receivers.size(),target->fields._.VitalState==app::Entity_EntityVitalState__Enum::Alive));
                            for(auto* r:receivers)if(r)note(std::format("shield receiver cached {},resolved {},collider {}",r->fields.m_enemyEntity==target,receiver_enemy(r)==target,Moon::DamageReceiver::get_Collider(r)!=nullptr));
                            forge.shield=true;
                            if(!forge.placeAbility(2,genesis::Wheel::shield,true)){finish("shield placement failed");return;}
                            SpellInventory::UnbindItem(p->fields.PlayerSpells,app::EquipmentType__Enum::Spell_Meditate);
                            forge.shieldButton=int(Slot::ButtonY);
                        }
                        if(!trainingEnemy.get()){finish("missing shield target");return;}
                        arsenal.selectDebug(Weapon::Shield,index);
                        auto kind=arsenal.get(Weapon::Shield).element;
                        if(!barrier.start(kind,1)){finish("shield failed to activate");return;}
                        if(!barrier.charging)barrier_sound(p,BarrierCue::Raise);
                        note(arsenal.get(Weapon::Shield).name);issued=1;last=now;
                    }
                    if(now-last>14){finish("shield timeout");return;}
                    if(barrier.charging){
                        if(issued==1 && barrier.held>1.3f){shot("Charging");issued=2;}
                        return;
                    }
                    auto strike=[&](float amount){
                        auto at=home;at.x+=1.2f;at.y+=1.05f;
                        auto* damage=types::Damage::create();
                        Damage::ctor(damage,amount,{0,0},at,app::DamageType__Enum::Explosion,app::AbilityType__Enum::None,
                            nullptr,Damage::GetNewDamageID(),nullptr,app::SpiritShardType__Enum::None,true,app::DamageWeight__Enum::Light,0.f,false);
                        SeinDamageReciever::OnRecieveDamage(p->fields.Mortality->fields.DamageReciever,damage);
                    };
                    for(int jump=0;jump<2;++jump){
                        static int jumpStage[7][2]{};
                        auto& stage=jumpStage[index][jump];
                        auto capture=[&](const char* phase){shot((std::string(jump?"Double-":"Single-")+phase).c_str());};
                        float jumpTime=barrier.age-(jump==0?.93f:2.32f);
                        float altitude=SeinCharacter::get_Position(p).y-home.y;
                        if(stage==0 && jumpTime>=0){jumpUntil=now+.26f;stage=1;}
                        if(stage==1 && altitude>.6f){capture("Rise");stage=2;}
                        if(stage==2 && jump==1 && jumpTime>.36f){jumpUntil=now+.25f;stage=3;}
                        if(stage==(jump==0?2:3) && jumpTime>(jump==0?.21f:.55f) &&
                           SeinCharacter::get_PhysicsSpeed(p).y<=0 && altitude>.7f){
                            capture("Peak");note(std::format("peak height {:.2f}",altitude));stage=4;
                        }
                        if(stage==4 && SeinCharacter::get_PhysicsSpeed(p).y< -4 && altitude>.3f){
                            capture("Fall");stage=5;
                        }
                        if(stage==5 && SeinCharacter::get_IsOnGround(p)){capture("Landed");stage=6;}
                    }
                    if(issued<=2 && barrier.age>.85f){shot("Active");issued=3;}
                    else if(issued==3 && barrier.age>2.f){
                        strike(3);shot("Hit");issued=4;
                    }else if(issued==4 && barrier.age>3.7f && index!=1){
                        strike(barrier.left);issued=5;
                    }else if((issued==4 || issued==5) && barrier.fade>0 && barrier.fade<.27f){
                        shot("Break");last=now;issued=6;
                    }else if(issued==6 && index==3 && now-last>.78f){shot("Crystals");issued=7;}
                    else if(issued==7 && now-last>2.12f){shot("Slow");issued=8;}
                    else if(issued>=6 && now-last>(index==3?4.3f:1.55f)){
                        ++index;issued=0;start=now+.25f;
                    }

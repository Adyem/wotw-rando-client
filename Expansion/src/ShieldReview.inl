                    if(now<start)return;
                    static float last=0;
                    auto shot=[&](const char* phase){
                        auto file=std::format("Shield-{}-{}.png",index,phase);
                        U::ScreenCapture::CaptureScreenshot_1(il2cpp::string_new((modloader::base_path()/file).wstring()));
                        note(std::format("{},age {:.2f},capacity {:.2f},left {:.2f},slow {}",file,barrier.age,barrier.capacity,barrier.left,slows.size()));
                    };
                    auto* shieldMp=p->fields.Energy;
                    const bool grounded=SeinCharacter::get_IsOnGround(p);
                    const float energy=SeinEnergy::get_Current(shieldMp);
                    static int trial=-3,phase=0;
                    if(!issued){
                        if(index>=7){trainingEnemy.dismiss();wheelTesting=true;test_shield_icons(game);return;}
                        if(index==0 && trial==-3 && phase==0){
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
                        // Exercise the real Y binding before the longer ground and impact takes.
                        if(phase==0){
                            if(SeinEnergy::get_MaxEnergy(shieldMp)<5)SeinEnergy::set_BaseMaxEnergy(shieldMp,5);
                            arsenal.selectDebug(Weapon::Shield,trial<0?1:index);
                            SeinEnergy::set_Current(shieldMp,trial==-3?2.49f:trial==-2?5.f:2.5f);
                            last=now;phase=1;return;
                        }
                        if(now-last>5){finish("shield input timeout");return;}
                        if(phase==1){
                            if(!grounded || now-last<.2f)return;
                            if(trial>=0 && trial<7){jumpUntil=now+.25f;phase=2;return;}
                        }
                        if(phase==2 && (grounded || SeinCharacter::get_Position(p).y-home.y<.65f))return;
                        if(phase<=2){
                            last=now;
                            healUntil=now+(trial==-2?1.8f:trial==-1?1.5f:trial==7 && index==1?3.3f:.15f);
                            phase=3;
                            if(trial==7){issued=9;phase=0;}
                            return;
                        }
                        if(now-last<.12f)return;
                        if(trial==-3){
                            if(barrier.visible() || std::abs(energy-2.49f)>.01f){finish("low energy cast accepted");return;}
                            note("low energy rejected");
                        }else if(trial==-2){
                            if(phase==3){
                                if(!barrier.charging || energy!=5){finish("charge start failed");return;}
                                if(now-last<.6f)return;
                                jumpUntil=now+.25f;phase=4;return;
                            }
                            if(phase==4){
                                if(grounded || barrier.visible())return;
                                shot("Cancel");phase=5;return;
                            }
                            if(!grounded || now<healUntil)return;
                            if(barrier.visible() || energy!=5){finish("charge cancellation failed");return;}
                            note("cancelled Dawn cost zero");
                        }else{
                            if(trial==-1 && now-last<1.65f)return;
                            if(phase==3){
                                note(std::format("cast {},ground {},energy {},left {}",trial,grounded,energy,barrier.left));
                                if(!barrier.active() || energy>.01f || barrier.kind!=arsenal.get(Weapon::Shield).element ||
                                   (trial==-1?std::abs(barrier.left-17.5f)>.6f:grounded || barrier.left!=10)){
                                    finish("shield cast mismatch");return;
                                }
                                shot(trial==-1?"Partial":"AirCast");phase=4;return;
                            }
                            if(!grounded || now-last<.65f)return;
                            if(!barrier.active()){finish("shield lost on landing");return;}
                            barrier={};
                        }
                        if(trial>=0 && trial<6)++index;
                        if(++trial==7)index=0;
                        phase=0;return;
                    }
                    if(issued==9){
                        if(now-last<.12f)return;
                        if(index==1 && barrier.charging && now-last<3.4f){
                            if(barrier.held>1.3f && issued==9){shot("Charging");issued=2;}
                            return;
                        }
                    }
                    if((issued==9 || issued==2) && !barrier.charging){
                        note(std::format("ground {},energy {},left {}",index,energy,barrier.left));
                        if(!grounded || energy>.01f || barrier.left!=(index==1?25:10) ||
                           barrier.kind!=arsenal.get(Weapon::Shield).element){finish("ground shield mismatch");return;}
                        issued=1;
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
                        if(stage==5 && SeinCharacter::get_IsOnGround(p)){if(!barrier.active()){finish("shield lost during jump");return;}capture("Landed");stage=6;}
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

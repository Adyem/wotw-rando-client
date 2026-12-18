    // The guardian has its own target, timers and save identity. Never persist an actor.
    TrainingEnemy frostKeeper;
    genesis::FrostTrial frostTrial;
    #include "KeeperBar.inl"
    std::filesystem::path trialSlot;
    app::Vector3 trialHome{};
    float trialWarmup=0;
    bool trialQueued=false;
    void end_trial(){
        keeperBar.release();
        trialQueued=false;
        trialSlot.clear();
        frostTrial.lose();
        if(auto* enemy=frostKeeper.get()){
            effects.forget(enemy);
            seals.erase(enemy);
            forget_slow(enemy);
        }
        frostKeeper.dismiss();
        trialWarmup=0;
    }
    void tick_trial(app::GameController* game,float dt){
        using namespace app::classes;
        if(!trialQueued && !frostTrial.active())return;
        auto* p=regen_player();
        if(!inWorld || !p || !forge.enabled || forge.randomized || trialSlot!=talentFile ||
           !SeinCharacter::get_IsAlive(p)){end_trial();return;}
        if(GameController::get_InputLocked(game) || SeinCharacter::get_IsSuspended(p))return;
        const auto pos=SeinCharacter::get_Position(p);
        if(trialQueued){
            auto& well=genesis::Glades::wells[0];
            float distance=std::hypot(pos.x-well.x,pos.y-well.y);
            if(distance>180){end_trial();announce("Trial cancelled. Return to Twillen.");return;}
            if(distance>4 || !SeinCharacter::get_IsOnGround(p) || !frostKeeper.ready())return;
            trialHome=pos;
            auto at=pos;at.x+=4;at.y+=.4f;
            if(!frostKeeper.spawn(at) || !frostTrial.start(forge.glades)){
                end_trial();announce("Guardian unavailable. Retry at Twillen.");return;
            }
            trialQueued=false;
            announce("Keeper of Rime    /    Dodge the rising ice");
        }
        if(std::hypot(pos.x-trialHome.x,pos.y-trialHome.y)>16){
            end_trial();announce("Left the trial. Retry at Twillen.");return;
        }
        frostKeeper.tick();
        if(!frostKeeper.get() || (!frostKeeper.started && (trialWarmup+=dt)>5)){
            end_trial();announce("Trial interrupted. Retry at Twillen.");return;
        }
        if(!frostKeeper.started)return;
        if(talents.combatLock)combat.engage();
        auto* hp=Moon::Entity::get_Vitals(reinterpret_cast<app::Entity*>(frostKeeper.get()));
        if(!hp || !il2cpp::unity::is_valid(hp)){end_trial();return;}
        // Read actual post-mitigation damage, including elemental bursts.
        float dealt=100000.f-Moon::Vitals::get_Health(hp);
        if(dealt>0)Moon::Vitals::SetHealthAndDontNotify(hp,100000);
        if(frostTrial.strike(dealt)){
            bool first=!forge.glades.cleared;
            forge.glades.cleared=true;
            end_trial();
            if(!first)announce("Boss Rush complete    /    Keeper of Rime");
            else if(save_collected())announce("Frost Hammer blueprint    /    Return to Twillen");
            return;
        }
        if(!frostTrial.tick(dt,pos.x-trialHome.x,pos.y-trialHome.y))return;
        auto* receiver=p->fields.Mortality?p->fields.Mortality->fields.DamageReciever:nullptr;
        if(!receiver)return;
        auto* damage=types::Damage::create();
        auto source=trialHome;source.x=pos.x;
        Damage::ctor(damage,6.f,{0,0},source,app::DamageType__Enum::Explosion,app::AbilityType__Enum::None,
            nullptr,Damage::GetNewDamageID(),nullptr,app::SpiritShardType__Enum::None,true,app::DamageWeight__Enum::Light,0.f,false);
        SeinDamageReciever::OnRecieveDamage(receiver,damage);
    }

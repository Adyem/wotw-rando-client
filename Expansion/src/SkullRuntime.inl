    using Skull=genesis::Skulls;
    genesis::SkullEncounter skullEncounter;
    using SkullCategory=app::EntityPlaceholderScalingData_EntityCategory__Enum;
    using Trace=genesis::HealthTrace;
    std::unordered_map<app::Vitals*,Trace> healthTraces;
    unsigned nextTraceId=0;
    thread_local app::Vitals* spawningVitals=nullptr;
    thread_local app::Vitals* writingVitals=nullptr;
    Trace::Source health_source(){
        return !talentFile.empty()?Trace::Source::Progress:confirmed?Trace::Source::Campaign:Trace::Source::World;
    }
    const genesis::Skulls& health_mods(){
        return !talentFile.empty()?talents.skulls:confirmed?campaign.skulls:worldDetails.mods;
    }
    Trace& trace_for(app::Vitals* v){
        auto& trace=healthTraces[v];
        if(!trace.id)trace.id=++nextTraceId;
        return trace;
    }
    void health_log(unsigned id,const std::string& message){
        modloader::info("Genesis",std::format("HPTrace id={} frame={} {}",id,
            app::classes::UnityEngine::Time::get_frameCount(),message));
    }
    // Observe the original helper without changing its return value. A spawn
    // without this event is evidence that the helper wasn't observed there.
    IL2CPP_INTERCEPT(float, EntityPlaceholder, ScaleHealthBasedOnGameDifficulty,float health,app::EntityPlaceholderScalingData_EntityCategory__Enum category){
        float result=next::EntityPlaceholder::ScaleHealthBasedOnGameDifficulty(health,category);
        if(spawningVitals){
            auto& trace=trace_for(spawningVitals);
            if(trace.allowChange())health_log(trace.id,std::format("native-scale input={} output={} boss={}",health,result,category==SkullCategory::Boss));
        }
        return result;
    }
    IL2CPP_INTERCEPT(void, Moon::Vitals, SetMaxHealth,app::Vitals* self,float amount){
        const float before=self->fields.m_maxHealth;
        next::Moon::Vitals::SetMaxHealth(self,amount);
        if(self==writingVitals || before==self->fields.m_maxHealth)return;
        auto it=healthTraces.find(self);
        if(it!=healthTraces.end() && it->second.allowChange())
            health_log(it->second.id,std::format("SetMaxHealth duringSpawn={} before={} requested={} after={}",
                spawningVitals==self,before,amount,self->fields.m_maxHealth));
    }
    // Some native resets can write fields directly, bypassing SetMaxHealth.
    template<class Callback>
    void trace_reset(app::Vitals* self,const char* event,Callback original){
        auto it=healthTraces.find(self);
        if(it==healthTraces.end())return original();
        const auto id=it->second.id;
        const auto hp=self->fields.m_health,maxHp=self->fields.m_maxHealth;
        original();
        it=healthTraces.find(self);
        if(it==healthTraces.end() || it->second.id!=id)return;
        if((hp!=self->fields.m_health || maxHp!=self->fields.m_maxHealth) && it->second.allowChange())
            health_log(id,std::format("{} before={}/{} after={}/{}",event,hp,maxHp,self->fields.m_health,self->fields.m_maxHealth));
    }
    IL2CPP_INTERCEPT(void, Moon::Vitals, OnPoolSpawned,app::Vitals* self){
        trace_reset(self,"OnPoolSpawned",[&]{next::Moon::Vitals::OnPoolSpawned(self);});
    }
    IL2CPP_INTERCEPT(void, Moon::Vitals, OnEntityReset,app::Vitals* self){
        trace_reset(self,"OnEntityReset",[&]{next::Moon::Vitals::OnEntityReset(self);});
    }
    IL2CPP_INTERCEPT(void, Moon::Vitals, OnRestoreCheckpoint,app::Vitals* self){
        trace_reset(self,"OnRestoreCheckpoint",[&]{next::Moon::Vitals::OnRestoreCheckpoint(self);});
    }
    IL2CPP_INTERCEPT(void, Moon::Vitals, OnEnable,app::Vitals* self){
        trace_reset(self,"OnEnable",[&]{next::Moon::Vitals::OnEnable(self);});
    }
    IL2CPP_INTERCEPT(void, Moon::Vitals, OnDamageResultReceived,app::Vitals* self,app::DamageResult result){
        auto it=healthTraces.find(self);
        if(it!=healthTraces.end() && it->second.firstDamage(result.AmountReceived))
            health_log(it->second.id,std::format("damage-result received={} atCallback={}/{}",
                result.AmountReceived,self->fields.m_health,self->fields.m_maxHealth));
        next::Moon::Vitals::OnDamageResultReceived(self,result);
    }
    void apply_skull_health(app::Vitals* vitals,bool boss,Trace::Stage stage){
        if(!vitals)return;
        const auto& mods=health_mods();
        const auto factor=mods.factor(boss?Skull::Colossus:Skull::Titan);
        auto& trace=trace_for(vitals);
        const float previous=trace.maximum;
        const bool first=!trace.seen;
        if(trace.sample(stage,vitals->fields.m_maxHealth,factor,health_source())){
            auto name=first?il2cpp::unity::get_object_name(vitals):std::string{};
            health_log(trace.id,std::format("{} hp={}/{} previousMax={} spawnSeen={} boss={} factor={} source={} mask={} {}",
                stage==Trace::Stage::Spawn?"spawn-after":"update",
                vitals->fields.m_health,vitals->fields.m_maxHealth,previous,trace.spawned,boss,factor,
                Trace::label(trace.source),mods.mask,name));
        }
        if(factor<=1)return;
        namespace V=app::classes::Moon::Vitals;
        const float base=V::get_MaxHealth(vitals);
        auto found=skullEncounter.adjusted.find(vitals);
        if(found!=skullEncounter.adjusted.end() && found->second==base)return;
        genesis::SkullEncounter::Health hp{base,V::get_Health(vitals)};
        if(!skullEncounter.scale(vitals,hp,factor))return;
        auto* priorWriter=writingVitals;
        writingVitals=vitals;
        V::SetMaxHealth(vitals,hp.maximum);
        V::SetHealthAndDontNotify(vitals,hp.current);
        auto detail=std::format("skull health bossGroup {} base {} adjusted {} current {}",boss,base,
                                V::get_MaxHealth(vitals),V::get_Health(vitals));
        writingVitals=priorWriter;
        trace.maximum=V::get_MaxHealth(vitals);
        if(trace.allowChange())health_log(trace.id,detail);
        if(review::encounterCheck && review::running)review::note(detail);
    }
    IL2CPP_INTERCEPT(void, EntityPlaceholder, ScaleVitals,app::Transform* transform,app::Vitals* vitals,
                     app::EntityPlaceholderScalingData* data,app::EntityPlaceholder_BaseEntityPlaceholderSettings* settings,int32_t difficulty){
        auto* previous=spawningVitals;
        spawningVitals=enabled?vitals:nullptr;
        if(spawningVitals){
            auto& trace=trace_for(vitals);
            if(trace.allowChange())health_log(trace.id,std::format("spawn-before hp={}/{} nativeBoss={} difficulty={} source={} mask={}",
                vitals->fields.m_health,vitals->fields.m_maxHealth,data && data->fields.Category==SkullCategory::Boss,
                difficulty,Trace::label(health_source()),health_mods().mask));
        }
        next::EntityPlaceholder::ScaleVitals(transform,vitals,data,settings,difficulty);
        spawningVitals=previous;
        if(!enabled || !vitals)return;
        const bool boss=skullEncounter.spawn(vitals,data && data->fields.Category==SkullCategory::Boss,
                                             app::classes::UnityEngine::Time::get_fixedTime());
        apply_skull_health(vitals,boss,Trace::Stage::Spawn);
        if(review::encounterCheck && review::running)
            review::note(std::format("spawn vitals {} nativeBoss {} bossGroup {} max {}",static_cast<void*>(vitals),
                data && data->fields.Category==SkullCategory::Boss,boss,vitals->fields.m_maxHealth));
    }
    IL2CPP_INTERCEPT(void, Moon::Vitals, OnDestroy,app::Vitals* self){
        healthTraces.erase(self);
        stunLimit.starts.erase(self);
        skullEncounter.destroy(self);
        next::Moon::Vitals::OnDestroy(self);
    }
    bool boss_attacker(app::Entity* entity){
        if(!entity || skullEncounter.participants.empty() || !il2cpp::unity::is_valid(entity))return false;
        return skullEncounter.boss(app::classes::Moon::Entity::get_Vitals(entity));
    }
    struct SkullBlast {app::Vector3 at;float age=0;};
    std::vector<SkullBlast> explosions;
    bool ironDeath=false,ironReturn=false;
#ifdef GENESIS_GLADES_TRIAL
    void end_trial();
#endif
    IL2CPP_INTERCEPT(void, SavePedestal, SaveGame,app::SavePedestal* self){
        next::SavePedestal::SaveGame(self);
        auto* p=regen_player();
        if(!enabled || !inWorld || !p || talentFile.empty())return;
        const auto at=app::classes::SeinCharacter::get_Position(p);
        auto& mods=talents.skulls;
        mods.wellSaved=true;mods.x=at.x;mods.y=at.y;mods.z=at.z;
#ifdef GENESIS_GLADES_TRIAL
        auto& quest=forge.glades;
        int found=forge.enabled && !forge.randomized?quest.visit(at.x,at.y):-1;
        if(found>=0){
            if(save_collected())announce(std::format("Memory Wisp    /    {} of 6    /    {}",quest.count(),
                quest.rush()?"Boss Rush available":quest.forgeOpen()?"Return to Twillen":"Visit Twillen in the Glades"));
        }else
#endif
        if(!save_talents())announce("Could not save the Spirit Well location.");
    }
    IL2CPP_INTERCEPT(void, RestoreCheckpointController, FinishLoading,app::RestoreCheckpointController* self){
        next::RestoreCheckpointController::FinishLoading(self);
#ifdef GENESIS_GLADES_TRIAL
        end_trial();
#endif
        combat={};
        if(ironDeath){ironReturn=true;ironDeath=false;}
    }
    void skull_tick(app::GameController* game,float dt){
        using namespace app::classes;
        if(!ironReturn && explosions.empty())return;
        auto* p=regen_player();
        if(!p || GameController::get_InputLocked(game) || SeinCharacter::get_IsSuspended(p) ||
           SeinHealthController::get_Amount(p->fields.Mortality->fields.Health)<=0)return;
        const auto& mods=talents.skulls;
        if(ironReturn){
            if(!mods.has(Skull::Iron) || !mods.wellSaved){ironReturn=false;return;}
            auto* loader=types::InstantLoadScenesController::get_class()->static_fields->Instance;
            auto* scenes=loader?InstantLoadScenesController::get_ScenesManager(loader):nullptr;
            if(!scenes || InstantLoadScenesController::get_IsLoading(loader))return;
            ironReturn=false;
            scenes->fields.m_currentCameraTargetPosition.x=mods.x;
            scenes->fields.m_currentCameraTargetPosition.y=mods.y;
            SeinCharacter::set_Position(p,{mods.x,mods.y,mods.z});
            SeinCharacter::set_Speed(p,{0,0,0});
            InstantLoadScenesController::LoadScenesAtPosition(loader,nullptr,false,false);
            return;
        }
        const auto pos=SeinCharacter::get_Position(p);
        for(auto& blast:explosions){
            const auto before=blast.age;
            blast.age+=dt;
            if(before>=1 || blast.age<1 || std::hypot(pos.x-blast.at.x,pos.y-blast.at.y)>3.f)continue;
            auto* receiver=p->fields.Mortality->fields.DamageReciever;
            if(!receiver)continue;
            auto* damage=types::Damage::create();
            Damage::ctor(damage,10.f,{0,0},blast.at,app::DamageType__Enum::Explosion,app::AbilityType__Enum::None,
                nullptr,Damage::GetNewDamageID(),nullptr,app::SpiritShardType__Enum::None,true,app::DamageWeight__Enum::Light,0.f,false);
            // Damage may synchronously kill Ori and clear the pending blasts.
            SeinDamageReciever::OnRecieveDamage(receiver,damage);
            return;
        }
        std::erase_if(explosions,[](const auto& b){return b.age>1.25f;});
    }
    IL2CPP_INTERCEPT(float, CrabEntity, get_AttackInterval,app::CrabEntity* self){
        return talents.skulls.cooldown(next::CrabEntity::get_AttackInterval(self));
    }
    IL2CPP_INTERCEPT(float, LizardEntity, get_GroupBehaviourBaseAttackCooldown,app::LizardEntity* self){
        return talents.skulls.cooldown(next::LizardEntity::get_GroupBehaviourBaseAttackCooldown(self));
    }
    IL2CPP_INTERCEPT(float, MantisGrayboxEntity, get_JumpAttackCooldown,app::MantisGrayboxEntity* self){
        return talents.skulls.cooldown(next::MantisGrayboxEntity::get_JumpAttackCooldown(self));
    }
    bool hollow(){return enabled && talents.skulls.has(Skull::Hollow);}
    struct LastElement {Affinity kind;float time;};
    std::unordered_map<app::EnemyEntity*,LastElement> lastElement;
    bool resisted(app::EnemyEntity* enemy,Affinity kind,float now){
        if(!talents.skulls.has(Skull::Resistance) || kind==Affinity::Original)return false;
        auto found=lastElement.find(enemy);
        return found!=lastElement.end() && found->second.kind==kind &&
            now>=found->second.time && now-found->second.time<3.f;
    }
    IL2CPP_INTERCEPT(void, HealthBar, ShowBar,app::HealthBar* bar){
        if(enabled && talents.skulls.has(Skull::Eclipse))return app::classes::HealthBar::ForceHideBar(bar);
        next::HealthBar::ShowBar(bar);
    }
    // Only scale the actual gains while picking up a refill. Leave max
    // upgrades, Spirit Wells, talent bonuses and the debugger untouched.
    thread_local bool takingLife=false,takingEnergy=false;
    IL2CPP_INTERCEPT(void, SeinPickupProcessor, OnCollectRestoreHealthPickup,app::SeinPickupProcessor* self,app::RestoreHealthPickup* pickup){
        auto old=takingLife;takingLife=true;
        next::SeinPickupProcessor::OnCollectRestoreHealthPickup(self,pickup);
        takingLife=old;
    }
    IL2CPP_INTERCEPT(void, SeinPickupProcessor, OnCollectEnergyOrbPickup,app::SeinPickupProcessor* self,app::EnergyOrbPickup* pickup){
        auto old=takingEnergy;takingEnergy=true;
        next::SeinPickupProcessor::OnCollectEnergyOrbPickup(self,pickup);
        takingEnergy=old;
    }
    IL2CPP_INTERCEPT(void, SeinHealthController, GainHealth,app::SeinHealthController* self,float amount,float speed,bool stats){
        if(takingLife && enabled && talents.skulls.has(Skull::Famine) && amount>0)amount*=.5f;
        next::SeinHealthController::GainHealth(self,amount,speed,stats);
    }
    IL2CPP_INTERCEPT(void, SeinEnergy, Gain,app::SeinEnergy* self,float amount){
        if(takingEnergy && enabled && talents.skulls.has(Skull::Famine) && amount>0)amount*=.5f;
        next::SeinEnergy::Gain(self,amount);
    }

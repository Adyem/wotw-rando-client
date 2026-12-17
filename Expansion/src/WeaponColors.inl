    void color_accents(app::GameObject* go,app::Color hue,float duration);
    // Color only active runtime objects. Never change a shared prefab or material.
    app::Color weapon_color(Affinity element,float a){
        switch(element){
            case Affinity::Ember:return {1.7f,.13f,.016f,a};
            case Affinity::Storm:return {.04f,.4f,1.9f,a};
            case Affinity::Radiant:return {1.65f,1.42f,.095f,a};
            case Affinity::Umbral:return {1.15f,.17f,1.65f,a};
            case Affinity::Frost:return {.32f,1.35f,1.8f,a};
            case Affinity::Wind:return {.12f,1.6f,.68f,a};
            default:return {1,1,1,a};
        }
    }
    app::Color torch_hue(Affinity element,float alpha){
        switch(element){
            case Affinity::Original:return {.86f,.76f,.48f,alpha};
            case Affinity::Ember:return {1.04f,.058f,.005f,alpha};
            case Affinity::Frost:return {.015f,.58f,1.14f,alpha};
            case Affinity::Radiant:return {1.02f,.81f,.012f,alpha};
            case Affinity::Umbral:return {.38f,.019f,.88f,alpha};
            default:return weapon_color(element,alpha);
        }
    }
    bool color_layer(Weapon w,app::Renderer* r,float until,bool projectile=false){
        auto element=arsenal.get(w).element;
        if(!r || !il2cpp::unity::is_valid(r))return false;
        if(auto it=slashes.find(r);it!=slashes.end()){
            auto& previous=it->second;
            if(previous.weapon==w && previous.element==element){previous.until=until;return false;}
            if(!projectile || !previous.projectile)return false;
            // A pooled renderer can be reused before the previous tint expires.
            auto current=Shader::GetColor_1(r,mainColor);
            if(current.r==previous.applied.r && current.g==previous.applied.g && current.b==previous.applied.b){
                previous.original.a=current.a;
                Shader::SetColor_1(r,mainColor,previous.original);
            }
            il2cpp::gchandle_free(previous.handle);
            slashes.erase(it);
        }
        if(element==Affinity::Original && w!=Weapon::Torch)return false;
        if(slashes.size()>=128)return false;
        auto c=Shader::GetColor_1(r,mainColor);
        auto hue=w==Weapon::Torch?torch_hue(element,c.a):weapon_color(element,c.a);
        if(element==Affinity::Ember && (w==Weapon::Spike || w==Weapon::Sentry))
            hue={1.28f,.22f,0.f,c.a};
        Shader::SetColor_1(r,mainColor,hue);
        slashes.emplace(r,SlashTint{il2cpp::gchandle_new(r),c,hue,until,w,element,projectile});
        return true;
    }
    void visual_event(Weapon w,const char* part,int n){
        if(!review::running || !review::arsenalCheck || review::testWeapon!=w)return;
        if(!review::visuals || n>0)review::note(std::format("visual,{},{},{}",arsenal.get(w).name,part,n));
        ++review::visuals;
        review::layers+=n;
    }
    void color_object(Weapon w,app::GameObject* go,const char* part,float duration){
        using namespace app::classes;
        if(!enabled || !go || !il2cpp::unity::is_valid(go) || !U::GameObject::get_activeInHierarchy(go))return;
        const auto name=std::string_view(part);
        const bool projectile=w==Weapon::Torch || w==Weapon::Star || w==Weapon::Blaze || w==Weapon::Arc || w==Weapon::Burst || (w==Weapon::Spike && name!="charge") ||
            (w==Weapon::Sentry && (name=="sentry shot" || name=="impact"));
        if(w!=Weapon::Torch && arsenal.get(w).element==Affinity::Original && (!projectile || slashes.empty())){visual_event(w,part,0);return;}
        auto list=il2cpp::unity::get_components_in_children<app::Renderer>(go,types::Renderer::get_class());
        if(list.empty() || list.size()>(w==Weapon::Torch?72:32))return;
        float until=U::Time::get_unscaledTime()+duration;
        int n=0;
        for(auto* r:list)n+=color_layer(w,r,until,projectile);
        if(n && w!=Weapon::Edge){
            auto hue=weapon_color(arsenal.get(w).element,1);
            if(arsenal.get(w).element==Affinity::Ember && w!=Weapon::Hammer)hue={1.22f,.33f,0.f,1.f};
            if(w==Weapon::Torch)hue=torch_hue(arsenal.get(w).element,1);
            color_accents(go,hue,duration);
        }
        visual_event(w,part,n);
    }
    template<class T> void color_component(Weapon w,T* component,const char* part,float duration){
        if(!enabled || !component || !il2cpp::unity::is_valid(component))return;
        color_object(w,U::Component::get_gameObject(reinterpret_cast<app::Component_1*>(component)),part,duration);
    }
    IL2CPP_INTERCEPT(void,MeleeWeaponHammer,ShowHammer,app::MeleeWeaponHammer* self,bool fade){
        next::MeleeWeaponHammer::ShowHammer(self,fade);
        if(!enabled)return;
        color_object(Weapon::Hammer,self->fields.Hammer,"hammer",1.5f);
        color_object(Weapon::Hammer,self->fields.Trail,"swing",1.f);
        visual_event(Weapon::Hammer,"head",color_layer(Weapon::Hammer,self->fields.HammerRenderer,U::Time::get_unscaledTime()+1.6f));
    }
    template<class T> void hammer_effects(T* self){
        auto* weapon=self->fields._.m_hammerWeapon;
        if(weapon && il2cpp::unity::is_valid(weapon)){
            color_object(Weapon::Hammer,weapon->fields.Hammer,"hammer",1.f);
            color_object(Weapon::Hammer,weapon->fields.Trail,"swing",1.f);
        }
        color_component(Weapon::Hammer,self->fields.m_currentTrail,"trail",.75f);
    }
    IL2CPP_INTERCEPT(void,MeleeComboMoveHammer,SpawnEffects,app::MeleeComboMoveHammer* self){
        start_wind(Weapon::Hammer);
        next::MeleeComboMoveHammer::SpawnEffects(self);
        hammer_effects(self);
    }
    IL2CPP_INTERCEPT(void,MeleeComboMoveHammerSimple,SpawnEffects,app::MeleeComboMoveHammerSimple* self){
        start_wind(Weapon::Hammer);
        next::MeleeComboMoveHammerSimple::SpawnEffects(self);
        hammer_effects(self);
    }
    IL2CPP_INTERCEPT(void,MeleeComboMoveHammerChargeable,SpawnEffects,app::MeleeComboMoveHammerChargeable* self){
        start_wind(Weapon::Hammer);
        next::MeleeComboMoveHammerChargeable::SpawnEffects(self);
        hammer_effects(self);
    }
    IL2CPP_INTERCEPT(void,ChakramProjectile,Initialize,app::ChakramProjectile* self,app::SeinChakramSpell* owner){
        if(enabled)projectiles.launch(arsenal,Weapon::Star,reinterpret_cast<std::uintptr_t>(self),U::Time::get_time());
        start_wind(Weapon::Star,reinterpret_cast<std::uintptr_t>(self));
        next::ChakramProjectile::Initialize(self,owner);
        color_component(Weapon::Star,self,"star",4.f);
    }
    IL2CPP_INTERCEPT(void,ChakramProjectile,OnTriggerEnter,app::ChakramProjectile* self,app::Collider* other){
        auto flight=projectiles.resolve(arsenal,Weapon::Star,reinterpret_cast<std::uintptr_t>(self),enabled);
        auto prior=windSource;
        windSource=reinterpret_cast<std::uintptr_t>(self);
        next::ChakramProjectile::OnTriggerEnter(self,other);
        windSource=prior;
    }
    IL2CPP_INTERCEPT(void,ChakramProjectile,OnDisable,app::ChakramProjectile* self){
        end_wind(Weapon::Star,reinterpret_cast<std::uintptr_t>(self));
        next::ChakramProjectile::OnDisable(self);
    }
    IL2CPP_INTERCEPT(void,SeinBlazeSpell,DealBlazeDamage,app::SeinBlazeSpell* self,float range,float amount,app::DamageWeight__Enum weight){
        start_wind(Weapon::Blaze,0,0);
        next::SeinBlazeSpell::DealBlazeDamage(self,range,amount,weight);
        if(!enabled)return;
        for(auto* timeline:{self->fields.BlazeReleaseTimelineGround,self->fields.BlazeReleaseTimelineAir,self->fields.BlazeFullTimeline})
            color_component(Weapon::Blaze,timeline,"wave",.85f);
    }
    IL2CPP_INTERCEPT(void,SpiritGrenade,Start,app::SpiritGrenade* self){
        if(enabled)projectiles.launch(arsenal,Weapon::Burst,reinterpret_cast<std::uintptr_t>(self),U::Time::get_time());
        next::SpiritGrenade::Start(self);
        color_component(Weapon::Burst,self,"orb",4.f);
    }
    IL2CPP_INTERCEPT(void,BowArrow,Release,app::BowArrow* self,app::DamageOwner* owner,bool charged){
        next::BowArrow::Release(self,owner,charged);
        arrow_release(self,charged);
        color_component(Weapon::Arc,self,"arrow",1.5f);
        color_object(Weapon::Arc,self->fields.m_trail,"arrow trail",1.5f);
        if(review::running && review::bowTargets && review::holdBow && charged && review::switchedBow<0 && self->fields.m_damage){
            review::switchedBow=(review::index-10+1)%5;
            arsenal.select(Weapon::Arc,review::switchedBow);
            review::note(std::format("switched after release,{}",review::switchedBow));
        }
    }
    // The impact prefab and native damage object can be created independently
    // of the FlyingSpear. Keep the release identity through the impact tick.
    struct SpikeRelease {
        int id=0;
        float until=-1;
        bool charged=false;
        bool active()const{return enabled && until>=U::Time::get_time();}
    } spikeRelease;
    IL2CPP_INTERCEPT(void,SeinSpiritSpearSpell,EnterShootSpear,app::SeinSpiritSpearSpell* self){
        if(review::arsenalCheck && review::running && review::testWeapon==Weapon::Spike){
            auto target=review::home;target.x+=12.f;target.y+=.8f;
            if(review::spikeTalents || review::debugVariantsCheck || review::windCheck)target=review::spikeTarget;
            app::classes::SeinSpiritSpearSpell::set_AttackTargetPosition(self,target);
            if(review::windCheck && review::windMiss){
                self->fields.m_closestAttackTarget=nullptr;
                self->fields.m_closestAttackTargetAsEntity=nullptr;
                self->fields.m_isClosestAttackTargetAnEntityTargetting=false;
            }
            if(review::spikeTalents || review::debugVariantsCheck || (review::windCheck && !review::windMiss))aim_practice_spear(self);
        }
        combat_action();
        arsenal.spikeLanded=false;
        const auto* previous=self->fields.m_spears;
        const int count=previous?previous->fields._size:0;
        const bool held=enabled && app::classes::SeinSpiritSpearSpell::get_IsAttackButtonDown(self);
        next::SeinSpiritSpearSpell::EnterShootSpear(self);
        if(!enabled)return;
        auto* flying=self->fields.m_spears;
        if(flying && flying->fields._items)for(int i=0;i<flying->fields._size;i++){
            const auto& spear=flying->fields._items->vector[i];
            const auto now=U::Time::get_time();
            projectiles.launch(arsenal,Weapon::Spike,spear.DamageID,now,i<count);
            if(i>=count){
                start_wind(Weapon::Spike,spear.DamageID,std::max(.1f,spear.m_duration));
                spikeRelease={spear.DamageID,now+std::max(.25f,spear.m_duration)+.15f,held};
                if(review::running)review::note(std::format("spike release id,{},duration,{}",spear.DamageID,spear.m_duration));
                if(review::running)review::note(std::format("spike target,{} {} {},lock {}",spear.m_target.x,spear.m_target.y,spear.m_target.z,spear.Attackable!=nullptr));
            }
            auto flight=projectiles.resolve(arsenal,Weapon::Spike,spear.DamageID);
            color_component(Weapon::Spike,spear.SpearTransform,"spear",1.f);
        }
        if(review::running && review::spikeTalents && review::switchedSpike<0 && flying && flying->fields._size){
            review::attackUntil=-1;
            review::note(std::format("spike held at release,{}",held));
            review::switchedSpike=(review::index-14)%5;
            arsenal.select(Weapon::Spike,review::switchedSpike);
            review::note(std::format("spear switched after release,{}",review::switchedSpike));
        }
    }
    IL2CPP_INTERCEPT(void,SeinSpiritSpearSpell,UpdateCharge,app::SeinSpiritSpearSpell* self){
        next::SeinSpiritSpearSpell::UpdateCharge(self);
        color_component(Weapon::Spike,self->fields.m_chargeEffect,"charge",.45f);
    }
    IL2CPP_INTERCEPT(void,SpiritTurret,OnEnable,app::SpiritTurret* self){
        combat_action();
        next::SpiritTurret::OnEnable(self);
        if(review::running && review::sentryCheck)review::armedShot=true;
        color_component(Weapon::Sentry,self,"SpiritTurret",10.f);
    }
    IL2CPP_INTERCEPT(void,SpiritSentry,OnEnable,app::SpiritSentry* self){
        next::SpiritSentry::OnEnable(self);
        color_component(Weapon::Sentry,self,"SpiritSentry",10.f);
    }
    // Keep comparisons aimed down the same lane regardless of desktop cursor position.
    IL2CPP_INTERCEPT(void,SeinBowAttack,ReleaseArrow,app::SeinBowAttack* self){
        if(review::arsenalCheck && review::running && review::testWeapon==Weapon::Arc){
            review::note(std::format("aim,{:.2f}",self->fields.m_currentAimAngle));
            self->fields.m_currentAimAngle=self->fields.m_targetAimAngle=review::bowTargets?0.f:review::index==13?2.f:14.f;
        }
        next::SeinBowAttack::ReleaseArrow(self);
    }
    bool turret_shot(app::SpiritFlameProjectile* self){
        return enabled && il2cpp::unity::get_object_name(U::Component::get_gameObject(
            reinterpret_cast<app::Component_1*>(self))).starts_with("spiritTurretProjectile");
    }
    thread_local bool startingShot=false;
    IL2CPP_INTERCEPT(void,SpiritFlameProjectile,Start,app::SpiritFlameProjectile* self){
        auto prior=startingShot;
        startingShot=turret_shot(self);
        next::SpiritFlameProjectile::Start(self);
        startingShot=prior;
    }
    IL2CPP_INTERCEPT(void,SpiritFlameProjectile,Detonate,app::SpiritFlameProjectile* self){
        auto prior=sentryImpact;
        sentryImpact=turret_shot(self);
        auto* shot=sentryImpact?U::Component::get_gameObject(reinterpret_cast<app::Component_1*>(self)):nullptr;
        auto flight=projectiles.resolve(arsenal,Weapon::Sentry,reinterpret_cast<std::uintptr_t>(shot),sentryImpact);
        if(sentryImpact){
            auto& data=self->fields;
            if(review::running && review::sentryCheck)
                review::note(std::format("detonate,{},{} at {:.1f} {:.1f}",int(data.DamageType),int(data.AbilityType),data.m_finalPosition.x,data.m_finalPosition.y));

        }
        auto source=windSource;
        windSource=reinterpret_cast<std::uintptr_t>(shot);
        if(sentryImpact)start_wind(Weapon::Sentry,windSource,0);
        next::SpiritFlameProjectile::Detonate(self);
        windSource=source;
        sentryImpact=prior;
    }
    thread_local app::GameObject* firingProjectile=nullptr;
    IL2CPP_INTERCEPT(void,SpiritTurret,UpdateShooting,app::SpiritTurret* self){
        auto* prior=firingProjectile;
        firingProjectile=self->fields.Projectile;
        next::SpiritTurret::UpdateShooting(self);
        firingProjectile=prior;
    }
    IL2CPP_INTERCEPT(void,InstantiateUtility,HandleInstantiationHooks,app::GameObject* prefab,app::GameObject* instance,bool pooled,double cost,bool fresh){
        next::InstantiateUtility::HandleInstantiationHooks(prefab,instance,pooled,cost,fresh);
        if(!enabled || !instance || instance==prefab || !il2cpp::unity::is_valid(instance))return;
        if(firingProjectile && prefab==firingProjectile){
            projectiles.launch(arsenal,Weapon::Sentry,reinterpret_cast<std::uintptr_t>(instance),U::Time::get_time());
            arsenal.shot(lingering(Weapon::Sentry));
            if(review::arsenalCheck && review::running){if(review::armedShot)++review::shots;review::note("shot,"+il2cpp::unity::get_object_name(instance));}
            color_object(Weapon::Sentry,instance,"sentry shot",2.f);
            return;
        }
        bool tracing=review::arsenalCheck && review::running && review::index%5==1;
        const bool checkArrow=review::running && review::bowTargets && review::issued==2;
        const bool checkSpike=review::running && review::spikeTalents && review::issued==2;
        if(!tracing && !checkArrow && !checkSpike && !arsenal.slot[1] && !arsenal.slot[2] && !arsenal.slot[3] && !arsenal.slot[4] && !arsenal.slot[5] && !arsenal.slot[6] && !arsenal.slot[7] && !permanentStick && !spikeRelease.active())return;
        auto name=il2cpp::unity::get_object_name(instance);
        const bool spikePart=name.starts_with("spiritSpearImpactEffect") || name.starts_with("spiritSpearTrail");
        std::optional<genesis::ProjectileVariants::Impact> visualFlight;
        if(spikePart && spikeRelease.active()){
            const auto& shots=projectiles.shots[int(Weapon::Spike)];
            if(auto it=shots.find(spikeRelease.id);it!=shots.end())
                visualFlight.emplace(arsenal.slot[int(Weapon::Spike)],it->second.variant);
        }
        if(checkSpike && name.starts_with("spiritSpearImpactEffect")){
            const int slot=arsenal.slot[int(Weapon::Spike)];
            if(review::impactVariant==-1 || slot!=review::index-15)review::impactVariant=slot;
            review::note(std::format("spear visual slot,{},expected,{}",slot,review::index-15));
        }
        if(checkArrow && name.starts_with("arrowHitEffect")){
            const int slot=arsenal.slot[int(Weapon::Arc)];
            if(review::impactVariant==-1 || slot!=review::index-10)review::impactVariant=slot;
            review::note(std::format("arrow impact variant,{},expected,{}",slot,review::index-10));
        }
        if(tracing)review::note("spawn,"+name);
        if(permanentStick && using_permanent_torch() && (name.starts_with("torchAttack") || name.starts_with("torchHitEffect") || name.starts_with("torchLightEffect") || name.starts_with("fireShardEffect"))){
            color_object(Weapon::Torch,instance,name.starts_with("torchAttack")?"swing":"impact",.7f);
            return;
        }
        // Some animation tracks spawn detached objects after the weapon has been released.
        if(name.starts_with("spiritSpearImpactEffect") || name.starts_with("hammerHitEffect")){
            auto pos=U::Transform::get_position(U::GameObject::get_transform(instance));
            auto* p=app::classes::types::Characters::get_class()->static_fields->m_sein;
            if(p && il2cpp::unity::is_valid(p)){
                auto here=app::classes::SeinCharacter::get_Position(p);
                if(std::hypot(here.x-pos.x,here.y-pos.y)<40){
                    if(name.starts_with("hammer"))hammer_contact(pos);
                    else spear_contact(pos);
                }
            }
        }
        if(name.starts_with("chakram") || name.starts_with("spiritStar"))
            color_object(Weapon::Star,instance,"star trail",1.5f);
        else if(name.starts_with("blaze") || name.starts_with("spiritBlaze"))
            color_object(Weapon::Blaze,instance,"blaze",1.f);
        else if(burstImpact || name.starts_with("spiritGrenade") || name.starts_with("lightBurst"))
            color_object(Weapon::Burst,instance,burstImpact?"burst":"orb trail",burstImpact?.8f:3.f);
        else if(name.starts_with("hammerAttack") || name.starts_with("hammerHitEffect"))
            color_object(Weapon::Hammer,instance,"slam",.72f);
        else if(spikePart)
            color_object(Weapon::Spike,instance,"spear trail or impact",.9f);
        else if(name.starts_with("arrowHitEffect") || name=="arrowTrail(Clone)")
            color_object(Weapon::Arc,instance,"arrow trail or impact",.7f);
        else if(((startingShot || firingProjectile) && name.starts_with("standardSpiritFlameShotEffect")) ||
                (sentryImpact && name.starts_with("standardSpiritFlameImpact")))
            color_object(Weapon::Sentry,instance,sentryImpact?"impact":"muzzle",.6f);
        else if(name.starts_with("spiritTurretExplosion"))
            color_object(Weapon::Sentry,instance,"sentry burst",.75f);
    }

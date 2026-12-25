    bool lingering(Weapon w){
        const int tree=genesis::weaponTree(w);
        return tree>=0 && talents.has(tree,8) && talent_bound(tree);
    }
    using Field=genesis::Field;
    std::vector<Field> fields;
    // A hit can break a hammer seal while tick_fields is iterating the vector.
    // Emit secondary bursts after the current pass so no iterator is invalidated.
    std::vector<std::pair<app::Vector3,const void*>> sealBursts;
    struct FieldHit {float until; Weapon source;float stun;};
    std::unordered_map<int,FieldHit> fieldDamage;
    bool hammerTempo=false,hammerPlaced=false;
    float sentryIce=0,spikeTime=-1;
    struct Flight {genesis::ArrowRule rule;float expires;};
    std::unordered_map<int,Flight> arrows;
    struct ChillTint {GCHandleId handle;app::Color original,applied;};
    struct Chill {
        app::Vector3 last;
        float remaining=2.f,report=0;
        std::vector<ChillTint> tints;
        void color(bool restore=false){
            for(auto& tint:tints){
                auto* r=reinterpret_cast<app::Renderer*>(il2cpp::gchandle_target(tint.handle));
                if(il2cpp::unity::is_valid(r)){
                    auto c=Shader::GetColor_1(r,mainColor);
                    bool ours=c.r==tint.applied.r && c.g==tint.applied.g && c.b==tint.applied.b;
                    if(restore && ours){
                        tint.original.a=c.a;
                        Shader::SetColor_1(r,mainColor,tint.original);
                    }else if(!restore && !ours){
                        tint.original=c;
                        // Keep the native luminance variation and leave opacity alone.
                        auto blue=genesis::chillColor(c);
                        Shader::SetColor_1(r,mainColor,blue);
                        tint.applied=Shader::GetColor_1(r,mainColor);
                    }
                }
                if(restore)il2cpp::gchandle_free(tint.handle);
            }
            if(restore)tints.clear();
        }
    };
    std::unordered_map<app::EnemyEntity*,Chill> slows;
    void forget_slow(app::EnemyEntity* enemy){
        if(auto it=slows.find(enemy);it!=slows.end()){it->second.color(true);slows.erase(it);}
    }
    void tick_chill(float dt){
        using E=app::Entity;
        namespace entity=app::classes::Moon::Entity;
        for(auto& [key,chill]:slows){
            chill.remaining-=dt;
            if(!il2cpp::unity::is_valid(key)){chill.remaining=0;continue;}
            chill.color();
            auto* target=reinterpret_cast<E*>(key);
            auto pos=entity::get_EntityRootPosition(target);
            auto dx=pos.x-chill.last.x,dy=pos.y-chill.last.y;
            float distance=std::hypot(dx,dy);
            // Only interpolate short steps along the path the game has already resolved.
            if(distance>.0001f && distance<genesis::maxChillStep(dt)){
                pos.x-=dx*.35f;pos.y-=dy*.35f;
                entity::IPortalVisitor_set_Position(target,pos);
                pos=entity::get_EntityRootPosition(target);
                if(review::running && review::sentryCheck && chill.report<=0){
                    review::note(std::format("frost-slow,{:.5f},{:.5f}",distance,std::hypot(pos.x-chill.last.x,pos.y-chill.last.y)));
                    chill.report=.5f;
                }
            }
            chill.report-=dt;chill.last=pos;
        }
        for(auto it=slows.begin();it!=slows.end();){
            if(it->second.remaining>0){++it;continue;}
            it->second.color(true);it=slows.erase(it);
        }
    }
    std::vector<app::DamageReceiver*> fieldTargets;
    void clear_fields(){
        barrier={};testBarrier=false;
        windAttempts.pending.clear();
        projectiles.clear();
        spikeRelease={};
        fieldTargets.clear();fieldDamage.clear();
        for(auto& [_,chill]:slows)chill.color(true);
        fields.clear();sealBursts.clear();arrows.clear();slows.clear();sentryIce=0;spikeTime=-1;
    }
    app::Vector3 enemy_center(app::DamageReceiver* receiver){
        auto* col=app::classes::Moon::DamageReceiver::get_Collider(receiver);
        if(col && il2cpp::unity::is_valid(col))return U::Collider::get_bounds(col).m_Center;
        return U::Transform::get_position(U::Component::get_transform(reinterpret_cast<app::Component_1*>(receiver)));
    }
    #include "WindTarget.inl"
    void emit_field(Weapon w,Affinity a,app::Vector3 at,app::Vector2 dir={1,0},const void* ignore=nullptr){
        if(!enabled || !inWorld || fields.size()>=48)return;
        auto f=Field::make(w,a,at.x,at.y,at.z,dir.x,dir.y,lingering(w));
        f.exclude=ignore;
        if(a==Affinity::Frost)position_crystal(f);
        fields.push_back(f);
        if(review::running && review::testWeapon==w)++review::fieldsSeen;
        if(review::running)review::note(std::format("field,{},{:.2f},{:.2f},{:.1f},{:.1f}",arsenal.get(w).name,at.x,at.y,f.radius,f.delay));
    }
    IL2CPP_INTERCEPT(void,SpiritGrenade,Explode,app::SpiritGrenade* self){
        bool was=burstImpact;
        auto* ori=regen_player();
        burstImpact=enabled && inWorld && ori && self->fields.DamageOwner==app::classes::SeinCharacter::get_DamageOwner(ori);
        auto flight=projectiles.resolve(arsenal,Weapon::Burst,reinterpret_cast<std::uintptr_t>(self),burstImpact);
        if(burstImpact && !self->fields._IsFracturedPiece_k__BackingField && review::running && review::arsenalCheck && review::testWeapon==Weapon::Burst){
            review::burstConfirmed=self->fields.Bashable==bool(review::index%2);
            review::note(self->fields.Bashable?"impact,bashable":"impact,not bashable");
        }
        if(burstImpact && !self->fields._IsFracturedPiece_k__BackingField && arsenal.get(Weapon::Burst).element==Affinity::Frost)
            emit_field(Weapon::Burst,Affinity::Frost,app::classes::SpiritGrenade::get_Position(self));
        auto prior=windSource;
        windSource=reinterpret_cast<std::uintptr_t>(self);
        if(burstImpact && !self->fields._IsFracturedPiece_k__BackingField)start_wind(Weapon::Burst,windSource,0);
        next::SpiritGrenade::Explode(self);
        windSource=prior;
        burstImpact=was;
    }
    void hammer_contact(app::Vector3 at){
        auto a=arsenal.get(Weapon::Hammer).element;
        if(!enabled || hammerPlaced)return;
        if(a==Affinity::Ember || a==Affinity::Frost || (a==Affinity::Storm && arsenal.tempo>=3)){
            hammerPlaced=true;emit_field(Weapon::Hammer,a,at);
        }
    }
    void spear_contact(app::Vector3 at){
        auto a=arsenal.get(Weapon::Spike).element;
        float now=U::Time::get_time();
        if(!enabled || now-spikeTime<.08f)return;
        if(a==Affinity::Ember || a==Affinity::Frost){
            spikeTime=now;emit_field(Weapon::Spike,a,at);
        }
    }
    void arrow_release(app::BowArrow* self,bool charged){
        if(!enabled)return;
        combat_action();
        if(auto* damage=self->fields.m_damage){
            const float now=U::Time::get_time();
            projectiles.launch(arsenal,Weapon::Arc,damage->fields.ID,now);
            start_wind(Weapon::Arc,damage->fields.ID);
            arrows[damage->fields.ID]={{},now+10.f};
        }
        if(review::running){
            if((review::arsenalCheck || review::windCheck) && review::testWeapon==Weapon::Arc)
                review::bowConfirmed=charged==review::holdBow;
            review::note(charged?"bow,charged":"bow,normal");
        }
    }
    genesis::ArrowRule* arrow_rule(app::Damage* hit){
        auto [it,inserted]=arrows.try_emplace(hit->fields.ID,Flight{{},U::Time::get_time()+5.f});
        return &it->second.rule;
    }
    // Enemy triggers can spawn the impact before ResolveDamage and outside OnCollisionEnter.
    IL2CPP_INTERCEPT(void,BowArrow,OnTriggerEnterByRaycast,app::BowArrow* self,app::Collider* col,app::Vector3 n,app::Vector3 point){
        auto* hit=self->fields.m_damage;
        auto flight=projectiles.resolve(arsenal,Weapon::Arc,hit?hit->fields.ID:0,enabled && hit);
        next::BowArrow::OnTriggerEnterByRaycast(self,col,n,point);
    }
    IL2CPP_INTERCEPT(void,BowArrow,Disperse,app::BowArrow* self,app::Vector3 point){
        auto* hit=self->fields.m_damage;
        auto flight=projectiles.resolve(arsenal,Weapon::Arc,hit?hit->fields.ID:0,enabled && hit);
        next::BowArrow::Disperse(self,point);
        if(hit)end_wind(Weapon::Arc,hit->fields.ID);
    }
    IL2CPP_INTERCEPT(void,BowArrow,OnDisable,app::BowArrow* self){
        if(auto* damage=self->fields.m_damage)end_wind(Weapon::Arc,damage->fields.ID);
        next::BowArrow::OnDisable(self);
    }
    IL2CPP_INTERCEPT(void,BowArrow,OnCollisionEnter_2,app::BowArrow* self,app::Collider* col,app::Vector3 n,app::Vector3 point){
        auto* old=collidingArrow;collidingArrow=self;
        auto* hit=self->fields.m_damage;
        auto flight=projectiles.resolve(arsenal,Weapon::Arc,hit?hit->fields.ID:0,enabled && hit);
        if(enabled && hit && arsenal.get(Weapon::Arc).element==Affinity::Frost){
            if(arrow_rule(hit)->contact(Affinity::Frost)==Affinity::Frost)emit_field(Weapon::Arc,Affinity::Frost,point);
        }
        next::BowArrow::OnCollisionEnter_2(self,col,n,point);
        collidingArrow=old;
    }
    void sentry_crystal(app::Vector3 at){
        if(sentryIce>0 || !std::isfinite(at.x) || !std::isfinite(at.y))return;
        auto* player=regen_player();
        if(!player)return;
        auto p=app::classes::SeinCharacter::get_Position(player);
        if(std::hypot(p.x-at.x,p.y-at.y)>35)return;
        sentryIce=1.35f;emit_field(Weapon::Sentry,Affinity::Frost,at);
    }
    void record_contact(Weapon w,Affinity a,app::Vector3 at,app::Vector2 force,app::EnemyEntity* enemy,bool burst){
        if(burst)emit_field(Weapon::Hammer,Affinity::Radiant,at,{},enemy);
        if((w==Weapon::Star || w==Weapon::Blaze || w==Weapon::Torch || w==Weapon::Edge) && a==Affinity::Frost)emit_field(w,a,at);
        if(w==Weapon::Hammer)hammer_contact(at);
        if(w==Weapon::Spike)spear_contact(at);
        if(w==Weapon::Arc && a==Affinity::Frost)emit_field(w,a,at);
        if(w==Weapon::Sentry && a==Affinity::Frost)sentry_crystal(at);
    }
    void affect_target(Field& f,app::DamageReceiver* receiver,app::SeinCharacter* p){
        using namespace app::classes;
        auto* enemy=receiver_enemy(receiver);
        if(!enemy)return;
        if(f.kind==Affinity::Ember){effects.debuff(enemy,f.kind,f.lingering);return;}
        if(f.kind==Affinity::Frost){
            auto [entry,fresh]=slows.try_emplace(enemy);
            auto& slow=entry->second;
            slow.last=Moon::Entity::get_EntityRootPosition(reinterpret_cast<app::Entity*>(enemy));
            slow.remaining=fresh?f.chillDuration():std::max(slow.remaining,f.chillDuration());
            if(fresh){
                auto* go=il2cpp::unity::get_game_object(enemy);
                for(auto* r:il2cpp::unity::get_components_in_children<app::Renderer>(go,types::Renderer::get_class())){
                    if(!il2cpp::unity::is_valid(r) || !(il2cpp::is_assignable(r,"UnityEngine","SkinnedMeshRenderer") ||
                        il2cpp::is_assignable(r,"UnityEngine","MeshRenderer") || il2cpp::is_assignable(r,"UnityEngine","SpriteRenderer")))continue;
                    slow.tints.push_back({il2cpp::gchandle_new(r),{}, {-1,-1,-1,0}});
                }
                slow.color();
            }
            if(review::running)review::note(std::format("slow-applied,{}",f.chillDuration()));
        }
        auto* damage=types::Damage::create();
        auto type=f.kind==Affinity::Wind?app::DamageType__Enum::Sword:app::DamageType__Enum::Hammer;
        Damage::ctor(damage,f.power*float(effects.markFactor(enemy))*talents.skulls.outgoing(false),{f.dx*.06f,f.dy*.06f},{f.x,f.y,f.z},type,
            app::AbilityType__Enum::None,il2cpp::unity::get_game_object(p),Damage::GetNewDamageID(),
            SeinCharacter::get_DamageOwner(p),app::SpiritShardType__Enum::None,true,app::DamageWeight__Enum::Light,0.f,false);
        damage->fields.DamageLayerMask=app::DamageLayerMask__Enum::Enemy;
        const float stun=(f.kind==Affinity::Radiant || f.kind==Affinity::Storm)?.4f:0.f;
        fieldDamage[damage->fields.ID]={U::Time::get_time()+3.f,f.source,stun};
        Damage::DealToComponents_3(damage,reinterpret_cast<app::IDamageReciever*>(receiver));
        if(review::running)review::note(std::format("field-contact,{},{}",int(f.kind),f.power));
    }
    void tick_fields(float dt){
        using namespace app::classes;
        if(dt<=0)return;
        float now=U::Time::get_time();
        std::erase_if(fieldDamage,[now](auto& it){return it.second.until<=now;});
        std::erase_if(arrows,[now](auto& it){return it.second.expires<=now;});
        projectiles.expire(now);
        sentryIce=std::max(0.f,sentryIce-dt);
        tick_chill(dt);
        windAttempts.update(now,wind_miss);
        if(fields.empty() && sealBursts.empty())return;
        auto* p=regen_player();if(!p){clear_fields();return;}
        auto player=SeinCharacter::get_Position(p);

        bool sampledTargets=false;
        for(auto& f:fields){
            if(std::hypot(player.x-f.x,player.y-f.y)>180){f.spent=true;f.age=10;continue;}
            if(f.spent){f.advance(dt);continue;}
            bool gust=f.kind==Affinity::Wind;
            bool fired=f.advance(dt);
            if(!fired)continue;
            if(gust){
                bool struck=false;
                nearby_receivers({f.x,f.y,f.z},f.radius,[&](auto* receiver,int id,auto){
                    if(!struck && id==f.windTarget){struck=true;affect_target(f,receiver,p);}
                });
                continue;
            }
            if(review::running && fired)review::note(std::format("field-end,{},{}",int(f.source),int(f.kind)));
            // Collision shapes and damage receivers can be on separate branches of the enemy.
            // Share the scene query only within this physics tick. Recheck
            // object validity and collider bounds for each individual burst.
            if(!sampledTargets){
                sampledTargets=true;
                fieldTargets.clear();
                auto* receivers=U::Object::FindObjectsOfType_1(il2cpp::get_runtime_type(types::DamageReceiver::get_class()));
                if(receivers)for(size_t i=0;i<receivers->max_length;i++)
                    fieldTargets.push_back(reinterpret_cast<app::DamageReceiver*>(receivers->vector[i]));
                if(review::running && (review::sentryCheck || review::shieldCheck))review::note(std::format("receivers,{}",fieldTargets.size()));
            }
            std::set<const void*> seen;
            for(auto* r:fieldTargets){
                if(!r || !il2cpp::unity::is_valid(r))continue;
                auto* enemy=receiver_enemy(r);
                if(!enemy || enemy==f.exclude || seen.contains(enemy) || !il2cpp::unity::is_valid(enemy))continue;
                auto* col=Moon::DamageReceiver::get_Collider(r);
                if(!col || !il2cpp::unity::is_valid(col))continue;
                auto box=U::Collider::get_bounds(col);
                auto c=box.m_Center,e=box.m_Extents;
                if(review::running && (review::sentryCheck || review::shieldCheck))review::note(std::format("distance,{:.1f}",std::hypot(c.x-f.x,c.y-f.y)));
                if(e.x<=0 || e.y<=0 || !f.touches(c.x,c.y,e.x,e.y))continue;
                seen.insert(enemy);
                affect_target(f,r,p);
            }
        }
        std::erase_if(fields,[](auto& f){return f.expired();});
        for(auto& [center,enemy]:sealBursts)
            emit_field(Weapon::Hammer,Affinity::Radiant,center,{},enemy);
        sealBursts.clear();
    }
    struct HammerClock{app::MoonTimeline* timeline;float base,applied;};
    std::vector<HammerClock> hammerClocks;
    void restore_hammer(){
        for(auto& c:hammerClocks)if(il2cpp::unity::is_valid(c.timeline) && c.timeline->fields._.m_timeScale==c.applied)
            ChargeTimeline::SetTimeScale(c.timeline,c.base);
        hammerClocks.clear();
    }
    void hammer_speed(app::MoonTimeline* timeline,bool prepare){
        if(!timeline || !il2cpp::unity::is_valid(timeline))return;
        auto rate=arsenal.rate(Weapon::Hammer);
        if(prepare && arsenal.get(Weapon::Hammer).element==Affinity::Frost)rate=.78f;
        float base=timeline->fields._.m_timeScale;
        if(rate!=1 && base>0){
            hammerClocks.push_back({timeline,base,base*rate});
            ChargeTimeline::SetTimeScale(timeline,base*rate);
        }
    }
    IL2CPP_INTERCEPT(void,MeleeComboMoveHammer,BeginAttackSegment,app::MeleeComboMoveHammer* self){
        next::MeleeComboMoveHammer::BeginAttackSegment(self);
        strike_wind(Weapon::Hammer);
    }
    IL2CPP_INTERCEPT(void,MeleeComboMoveHammerSimple,BeginAttackSegment,app::MeleeComboMoveHammerSimple* self){
        next::MeleeComboMoveHammerSimple::BeginAttackSegment(self);
        strike_wind(Weapon::Hammer);
    }
    IL2CPP_INTERCEPT(void,MeleeComboMoveHammerChargeable,BeginAttackSegment,app::MeleeComboMoveHammerChargeable* self){
        next::MeleeComboMoveHammerChargeable::BeginAttackSegment(self);
        strike_wind(Weapon::Hammer);
    }
    void begin_hammer(){
        combat_action();hammerTempo=hammerPlaced=false;restore_hammer();
        start_wind(Weapon::Hammer);
    }
    IL2CPP_INTERCEPT(void,MeleeComboMoveHammer,EnterMove,app::MeleeComboMoveHammer* self){
        if(enabled)begin_hammer();
        next::MeleeComboMoveHammer::EnterMove(self);
        if(!enabled)return;
        auto& f=self->fields;
        hammer_speed(f.PrepareTimeline,true);
        hammer_speed(f.AttackTimeline,false);
        hammer_speed(f.GroundHitResolveTimeline,false);
    }
    IL2CPP_INTERCEPT(void,MeleeComboMoveHammer,ExitMove,app::MeleeComboMoveHammer* self){
        restore_hammer();
        next::MeleeComboMoveHammer::ExitMove(self);
    }
    IL2CPP_INTERCEPT(void,MeleeComboMoveHammer,OnGroundCollision,app::MeleeComboMoveHammer* self,app::Vector2 point,app::Vector2 normal,app::Vector3 surface,app::SurfaceMaterialType__Enum material,bool force,bool charged){
        next::MeleeComboMoveHammer::OnGroundCollision(self,point,normal,surface,material,force,charged);
        if(enabled)if(auto* p=regen_player())hammer_contact({point.x,point.y+.15f,app::classes::SeinCharacter::get_Position(p).z});
    }
    IL2CPP_INTERCEPT(void,MeleeComboMoveHammerSimple,EnterMove,app::MeleeComboMoveHammerSimple* self){
        if(enabled)begin_hammer();
        next::MeleeComboMoveHammerSimple::EnterMove(self);
        if(!enabled)return;
        auto& f=self->fields;
        hammer_speed(f.PrepareAttackTimeline,true);
        hammer_speed(f.AttackTimeline,false);
        hammer_speed(f.GroundHitResolveTimeline,false);
    }
    IL2CPP_INTERCEPT(void,MeleeComboMoveHammerSimple,ExitMove,app::MeleeComboMoveHammerSimple* self){
        restore_hammer();
        next::MeleeComboMoveHammerSimple::ExitMove(self);
    }
    IL2CPP_INTERCEPT(void,MeleeComboMoveHammerSimple,OnGroundCollision,app::MeleeComboMoveHammerSimple* self,app::Vector2 point,app::Vector2 normal,app::Vector3 surface,app::SurfaceMaterialType__Enum material,bool force,bool charged){
        next::MeleeComboMoveHammerSimple::OnGroundCollision(self,point,normal,surface,material,force,charged);
        if(enabled)if(auto* p=regen_player())hammer_contact({point.x,point.y+.15f,app::classes::SeinCharacter::get_Position(p).z});
    }
    IL2CPP_INTERCEPT(void,MeleeComboMoveHammerChargeable,EnterMove,app::MeleeComboMoveHammerChargeable* self){
        if(enabled)begin_hammer();
        next::MeleeComboMoveHammerChargeable::EnterMove(self);
        if(!enabled)return;
        auto& f=self->fields;
        hammer_speed(f.PrepareTimeline,true);
        hammer_speed(f.NormalAttackTimeline,false);
        hammer_speed(f.ChargedAttackTimeline,false);
        hammer_speed(f.ChargeHitResolveTimeline,false);
    }
    IL2CPP_INTERCEPT(void,MeleeComboMoveHammerChargeable,ExitMove,app::MeleeComboMoveHammerChargeable* self){
        restore_hammer();
        next::MeleeComboMoveHammerChargeable::ExitMove(self);
    }
    IL2CPP_INTERCEPT(void,SeinSpiritSpearSpell,UpdateCharacterState,app::SeinSpiritSpearSpell* self){
        auto rate=enabled?arsenal.rate(Weapon::Spike):1.f;
        auto& f=self->fields;
        float settle=f.SettleTime,impact=f.ImpactDuration,end=f.EndDuration;
        f.SettleTime/=rate;f.ImpactDuration/=rate;f.EndDuration/=rate;
        next::SeinSpiritSpearSpell::UpdateCharacterState(self);
        if(rate!=1){f.SettleTime=settle;f.ImpactDuration=impact;f.EndDuration=end;}
    }
    IL2CPP_INTERCEPT(void,SeinSpiritSpearSpell,DealAreaDamage,app::SeinSpiritSpearSpell* self,app::SeinSpiritSpearSpell_FlyingSpear flying){
        if(review::running && review::debugVariantsCheck)
            review::note(std::format("spike impact,{},{},{},radius {}",flying.m_target.x,flying.m_target.y,flying.m_target.z,self->fields.DamageArea));
        auto flight=projectiles.resolve(arsenal,Weapon::Spike,flying.DamageID,enabled);
        next::SeinSpiritSpearSpell::DealAreaDamage(self,flying);
        if(enabled)spear_contact(flying.m_target);
    }
    IL2CPP_INTERCEPT(void,MeleeWeaponHammer,OnGroundCollision,app::MeleeWeaponHammer* self,app::Vector3 point,app::Vector3 normal,app::Vector3 surface,app::SurfaceMaterialType__Enum material){
        next::MeleeWeaponHammer::OnGroundCollision(self,point,normal,surface,material);
        if(enabled)hammer_contact(point);
    }
    IL2CPP_INTERCEPT(void,MeleeComboMoveHammerChargeable,OnHammerHitGround,app::MeleeComboMoveHammerChargeable* self,app::RaycastHit hit,float speed,app::Ray ray,bool force){
        next::MeleeComboMoveHammerChargeable::OnHammerHitGround(self,hit,speed,ray,force);
        if(enabled)hammer_contact(hit.m_Point);
    }
    IL2CPP_INTERCEPT(void,SpiritTurret,FixedUpdate,app::SpiritTurret* self){
        bool wind=enabled && arsenal.get(Weapon::Sentry).element==Affinity::Wind;
        float distance=self->fields.AttackDistance;
        if(wind)self->fields.AttackDistance*=genesis::Arsenal::windRange(lingering(Weapon::Sentry));
        next::SpiritTurret::FixedUpdate(self);
        if(wind)self->fields.AttackDistance=distance;
    }

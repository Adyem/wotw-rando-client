    int terrain_mask(app::SeinCharacter* p){
        auto* controller=p?p->fields.Controller:nullptr;
        return controller?controller->fields.RayTestLayerMask.m_Mask:0;
    }
    void position_crystal(Field& f){
        const int mask=terrain_mask(regen_player());
        app::RaycastHit hit{};
        const float reach=.12f*genesis::crystalBase(f.radius)+.75f;
        f.floating=!mask || !U::Physics::Raycast_5({f.x,f.y+1.f,f.z},{0,-1,0},&hit,
            reach+1.f,mask,app::QueryTriggerInteraction__Enum::Ignore);
        if(!f.floating)f.surfaceOffset=1.f-hit.m_Distance;
        if(review::running)review::note(std::format("crystal,{},offset {},mask {}",f.floating?"air":"ground",f.surfaceOffset,mask));
    }

    app::EnemyEntity* receiver_enemy(app::DamageReceiver* receiver){
        if(!receiver)return nullptr;
        auto* cached=receiver->fields.m_enemyEntity;
        if(cached && il2cpp::unity::is_valid(cached))return cached;
        // A newly spawned enemy may not have received its first direct hit.
        return reinterpret_cast<app::EnemyEntity*>(U::Component::GetComponentInParent_1(
            reinterpret_cast<app::Component_1*>(receiver),il2cpp::get_runtime_type(app::classes::types::EnemyEntity::get_class())));
    }
    // One reusable overlap buffer. Only search on a miss and at the gust's endpoint.
    template<class Visitor> void nearby_receivers(app::Vector3 at,float range,Visitor visit){
        using namespace app::classes;
        static auto handle=il2cpp::gchandle_new(il2cpp::array_new<app::Collider__Array>(types::Collider::get_class(),128));
        auto* buffer=reinterpret_cast<app::Collider__Array*>(il2cpp::gchandle_target(handle));
        if(!buffer)return;
        auto count=U::Physics::OverlapSphereNonAlloc_1(at,range,buffer,-1,app::QueryTriggerInteraction__Enum::Collide);
        auto* type=il2cpp::get_runtime_type(types::DamageReceiver::get_class());
        for(int i=0;i<count;++i){
            auto* col=buffer->vector[i];buffer->vector[i]=nullptr;
            if(!col)continue;
            auto* r=reinterpret_cast<app::DamageReceiver*>(U::Component::GetComponentInParent_1(
                reinterpret_cast<app::Component_1*>(col),type));
            auto* enemy=receiver_enemy(r);
            if(!enemy || enemy->fields._.VitalState!=app::Entity_EntityVitalState__Enum::Alive)continue;
            visit(r,U::Object::GetInstanceID(reinterpret_cast<app::Object_1*>(enemy)),U::Collider::get_bounds(col).m_Center);
        }
    }
    void wind_miss(Weapon w){
        auto* p=regen_player();
        int mask=terrain_mask(p);
        if(!p || !mask || fields.size()>=48)return;
        auto at=app::classes::SeinCharacter::get_Position(p);
        at.y+=.75f;
        auto f=Field::make(w,Affinity::Wind,at.x,at.y,at.z,1,0,lingering(w));
        const float range=f.delay*23.f;
        struct Target {int id;float x,y,distance;};
        std::array<Target,genesis::windSightLimit> targets{};
        int n=0;
        nearby_receivers(at,range,[&](auto*,int id,app::Vector3 center){
            float dx=center.x-at.x,dy=center.y-at.y,d=std::hypot(dx,dy);
            if(d<.01f || d>range)return;
            for(int i=0;i<n;++i)if(targets[i].id==id)return;
            int k=n;
            while(k>0 && targets[k-1].distance>d){
                if(k<int(targets.size()))targets[k]=targets[k-1];
                --k;
            }
            if(k<int(targets.size())){targets[k]={id,dx,dy,d};n=std::min(n+1,int(targets.size()));}
        });
        if(review::running)review::note(std::format("wind miss,{},candidates {},mask {}",int(w),n,mask));
        for(int i=0;i<n;++i){
            auto t=targets[i];
            app::Vector3 dir{t.x/t.distance,t.y/t.distance,0};
            if(U::Physics::Raycast_1(at,dir,t.distance,mask,app::QueryTriggerInteraction__Enum::Ignore))continue;
            f.dx=23*dir.x;f.dy=23*dir.y;f.delay=t.distance/23;
            f.windTarget=t.id;
            fields.push_back(f);
            if(review::running){
                if(review::testWeapon==w){++review::fieldsSeen;review::gustAt=U::Time::get_time();}
                review::note(std::format("gust,{},distance {},rays {}",int(w),t.distance,i+1));
            }
            return;
        }
    }

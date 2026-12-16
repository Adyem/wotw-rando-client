    // One temporary scene instance. The source prefab and live encounters are read-only.
    struct TrainingEnemy {
        GCHandleId handle{};
        GCHandleId pendingScene{};
        float requested=-1;
        app::Vector3 anchor{};
        bool queued=false,started=false;
        int hits=0;
        app::EnemyEntity* get()const{
            if(!handle)return nullptr;
            auto* e=reinterpret_cast<app::EnemyEntity*>(il2cpp::gchandle_target(handle));
            return e && il2cpp::unity::is_valid(e)?e:nullptr;
        }
        void dismiss(){
            if(pendingScene){
                using namespace app::classes;
                auto* scene=reinterpret_cast<app::RuntimeSceneMetaData*>(il2cpp::gchandle_target(pendingScene));
                auto* loader=types::InstantLoadScenesController::get_class()->static_fields->Instance;
                auto* scenes=loader?InstantLoadScenesController::get_ScenesManager(loader):nullptr;
                if(scenes && scene && ScenesManager::GetFromCurrentScenes_1(scenes,scene))
                    ScenesManager::UnsetPreventUnloading_2(scenes,scene);
                il2cpp::gchandle_free(pendingScene);
            }
            pendingScene={};requested=-1;
            auto* e=get();
            if(handle)il2cpp::gchandle_free(handle);
            handle={};started=queued=false;
            if(e){
                auto* go=il2cpp::unity::get_game_object(e);
                if(go && il2cpp::unity::is_valid(go))U::Object::Destroy_2(reinterpret_cast<app::Object_1*>(go));
            }
        }
        void preload(){
            using namespace app::classes;
            auto* loader=types::InstantLoadScenesController::get_class()->static_fields->Instance;
            auto* scenes=loader?InstantLoadScenesController::get_ScenesManager(loader):nullptr;
            if(!scenes)return;
            auto* scene=ScenesManager::GetSceneInformation(scenes,il2cpp::string_new("springIntroCavernB"));
            if(!scene || pendingScene || !scene->fields.SceneMoonGuid ||
               ScenesManager::SceneIsLoaded(scenes,scene->fields.SceneMoonGuid) ||
               ScenesManager::SceneIsLoading(scenes,scene->fields.SceneMoonGuid))return;
            pendingScene=il2cpp::gchandle_new(scene);
            ScenesManager::RequestAdditivelyLoadScene(scenes,scene,true,true,true,true,true);
        }
        bool ready(){
            float now=U::Time::get_unscaledTime();
            if(requested<0){preload();requested=now;}
            return now-requested>2;
        }
        bool spawn(app::Vector3 spot){
            using namespace app::classes;
            app::GameObject* source=nullptr;
            auto* all=U::Resources::FindObjectsOfTypeAll_1(il2cpp::get_runtime_type(types::EnemyEntity::get_class()));
            if(all)for(size_t i=0;i<all->max_length;++i){
                auto* m=all->vector[i];
                if(!m || !il2cpp::unity::is_valid(m))continue;
                auto* go=il2cpp::unity::get_game_object(m);
                auto name=il2cpp::unity::get_object_name(go);
                if(name=="shockwaveMantis" || name=="shockwaveMantis(Clone)"){source=go;break;}
            }
            queued=false;requested=-1;
            if(!source){dismiss();modloader::info("Genesis","No loaded practice mantis prefab");return false;}
            auto* go=reinterpret_cast<app::GameObject*>(U::Object::Instantiate_1(reinterpret_cast<app::Object_1*>(source),spot,{0,0,0,1}));
            if(!go || go==source || !il2cpp::unity::is_valid(go)){dismiss();return false;}
            auto* e=il2cpp::unity::get_component<app::EnemyEntity>(go,types::EnemyEntity::get_class());
            if(!e){U::Object::Destroy_2(reinterpret_cast<app::Object_1*>(go));dismiss();return false;}
            auto* entity=reinterpret_cast<app::Entity*>(e);
            entity->fields.SpawnOrbsOnDeath=false;
            entity->fields.CanDrown=false;
            entity->fields.m_disableDeathOutOfBounds=true;
            entity->fields.Placeholder=nullptr;
            Moon::Entity::set_PlaySpawnTask(entity,false);
            handle=il2cpp::gchandle_new(e);anchor=spot;hits=0;
            U::GameObject::SetActive(go,true);
            modloader::info("Genesis","Practice mantis created");
            return true;
        }
        void tick(){
            using namespace app::classes;
            auto* e=get();
            if(!e){if(handle){modloader::info("Genesis","Practice target expired");dismiss();}return;}
            auto* entity=reinterpret_cast<app::Entity*>(e);
            auto* player=regen_player();
            if(!inWorld || !player){dismiss();return;}
            auto p=SeinCharacter::get_Position(player);
            if(std::hypot(p.x-anchor.x,p.y-anchor.y)>45){dismiss();return;}
            if(!Moon::Entity::get_HasStarted(entity))return;
            if(!started){
                auto* root=U::Component::get_transform(reinterpret_cast<app::Component_1*>(entity));
                auto owned=[root](auto* component){
                    if(!component || !il2cpp::unity::is_valid(component))return false;
                    auto* t=U::Component::get_transform(reinterpret_cast<app::Component_1*>(component));
                    return t && (t==root || U::Transform::IsChildOf(t,root));
                };
                Moon::Entity::StopBehaviourTree(entity);
                // Physics runs after FixedUpdate. Stop the copy's movement at
                // its source so gravity and pending knockback cannot move it.
                app::CharacterPlatformMovement* mover=nullptr;
                if(Moon::EnemyEntity::TryGetPlatformMovement(e,&mover) && owned(mover)){
                    CharacterPlatformMovement::RemoveKickbacks(mover);
                    CharacterPlatformMovement::ClearExternalForces(mover);
                    CharacterPlatformMovement::ClearScheduleCurves(mover);
                    auto* platform=reinterpret_cast<app::PlatformMovement*>(mover);
                    PlatformMovement::set_LocalSpeed(platform,{0,0});
                    CharacterPlatformMovement::set_IsSuspended(mover,true);
                    auto* body=platform->fields.m_rigidbody;
                    if(owned(body)){
                        U::Rigidbody::set_useGravity(body,false);
                        U::Rigidbody::set_constraints(body,app::RigidbodyConstraints__Enum::FreezeAll);
                    }
                }
                auto* dealers=Moon::Entity::get_DamageDealers(entity);
                if(dealers)for(size_t n=0;n<dealers->max_length;++n){
                    auto* dealer=dealers->vector[n];
                    if(!owned(dealer))continue;
                    DamageDealer::set_Damage(dealer,0);
                    DamageDealer::set_Activated(dealer,false);
                }
                auto* hp=Moon::Entity::get_Vitals(entity);
                if(!owned(hp)){modloader::info("Genesis","Practice vitals unavailable");dismiss();return;}
                Moon::Vitals::SetMaxHealth(hp,100000);
                Moon::Vitals::SetHealthAndDontNotify(hp,100000);
                started=true;
                modloader::info("Genesis","Practice mantis stationary");
            }
            Moon::Entity::set_IsSuspended(entity,true);
            U::Transform::set_position(U::Component::get_transform(reinterpret_cast<app::Component_1*>(e)),anchor);
        }
    } trainingEnemy;

    IL2CPP_INTERCEPT(app::Vector3,MantisGrayboxEntity,get_CameraTargetPosition,app::MantisGrayboxEntity* self){
        if(reinterpret_cast<app::EnemyEntity*>(self)==trainingEnemy.get())return trainingEnemy.anchor;
        return next::MantisGrayboxEntity::get_CameraTargetPosition(self);
    }

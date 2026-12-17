    namespace review {
    int baselineMoves=0,baselineVfx=0;
    float effectTime=-1;
    bool baselineValid=true,measuringTorch=false;
    bool permanentCheck=false;
    std::string baselineCaption;
    void inspect_stick(app::FireStick* stick){
        using namespace app::classes;
        if(!il2cpp::unity::is_valid(stick))return;
        auto& f=stick->fields;
        auto* go=il2cpp::unity::get_game_object(stick);
        auto at=SeinCharacter::get_Position(regen_player());
        auto where=[&](app::GameObject* obj){
            if(!il2cpp::unity::is_valid(obj))return std::string("missing");
            auto* t=U::GameObject::get_transform(obj);
            auto v=U::Transform::get_position(t),s=U::Transform::get_lossyScale(t);
            return std::format("{} active {} pos {:.2f}/{:.2f}/{:.2f} scale {:.2f}",il2cpp::unity::get_object_name(obj),U::GameObject::get_activeInHierarchy(obj),v.x-at.x,v.y-at.y,v.z-at.z,s.x);
        };
        note(std::format("stick {} lit {} red {} blue {}",where(go),FireStick::get_IsLit(stick),where(f.GraphicsLitRed),where(f.GraphicsLitBlue)));
        auto* renderers=U::GameObject::GetComponentsInChildren_2(go,il2cpp::get_runtime_type(types::Renderer::get_class()),true);
        bool model=false;int liveParticles=0;
        if(renderers)for(unsigned i=0;i<renderers->max_length && i<40;i++){
            auto* r=reinterpret_cast<app::Renderer*>(renderers->vector[i]);
            auto* mat=U::Renderer::get_sharedMaterial(r);
            auto ext=U::Renderer::get_bounds(r).m_Extents;
            if(il2cpp::unity::get_object_name(r)=="Torch_MDL" && U::Renderer::get_isVisible(r) && mat && ext.y>.01f)model=true;
        }
        auto* particles=U::GameObject::GetComponentsInChildren_2(go,il2cpp::get_runtime_type(types::ParticleSystem::get_class()),true);
        if(particles)for(unsigned i=0;i<particles->max_length && i<30;i++){
            auto* ps=reinterpret_cast<app::ParticleSystem*>(particles->vector[i]);
            if(U::ParticleSystem::get_isPlaying(ps))liveParticles+=U::ParticleSystem::get_particleCount(ps);
        }
        note(std::format("baseline model {},live particles {}",model,liveParticles));
        if(!model || !liveParticles || !FireStick::get_IsLit(stick)){
            baselineValid=false;
        }
    }
    void torch_baseline(app::GameController* game){
        using namespace app::classes;
        auto* p=regen_player();
        if(!p){finish("missing player");return;}
        auto shot=[](std::string name){
            U::ScreenCapture::CaptureScreenshot_1(il2cpp::string_new((modloader::base_path()/(name+".png")).wstring()));
        };
        static int step=0,n=0,presses=0,captures=0;
        static float due=0,begin=0;
        static float beforeHit=0;
        static bool jumped=false,twice=false;
        float now=U::Time::get_time();
        if(now<due)return;
        if(!step){
            if(permanentCheck){arsenal.select(Weapon::Torch,0);attackUntil=now+.15f;}
            else grant_practice_skills(game);
            if(!permanentCheck && !holding_story_torch())toggle_practice_torch();
            step=1;due=now+1.6f;return;
        }
        if(permanentCheck?!using_permanent_torch():!holding_story_torch()){note("no native torch in hand");finish("original unavailable");return;}
        if(step==1){
            note(permanentCheck?"permanent held":"original held");inspect_stick(permanentCheck?permanentStick:practiceStick);
            baselineCaption=permanentCheck?"PERMANENT TORCH    /    Idle":"ORIGINAL TORCH    /    Idle";
            step=2;due=now+.65f;return;
        }
        if(step==2){inspect_stick(permanentCheck?permanentStick:practiceStick);shot(permanentCheck?"PermanentIdle":"OriginalIdle");step=3;due=now+.6f;return;}
        const bool aerial=n>=3 && n<6;
        int count=n==6?1:std::array<int,3>{1,2,4}[n%3];
        if(step==3){
            if(n==6 && !trainingEnemy.get()){
                static float deadline=now+14.f;
                if(now>deadline){finish("missing baseline enemy");return;}
                if(trainingEnemy.ready()){
                    auto at=home;at.x+=1.35f;at.y+=.25f;trainingEnemy.spawn(at);
                }
                due=now+.3f;return;
            }
            if(n==6 && !trainingEnemy.started)return;
            if(n==6)trainingEnemy.anchor={home.x+1.35f,home.y+.25f,home.z};
            if(n==6)beforeHit=Moon::Vitals::get_Health(Moon::Entity::get_Vitals(reinterpret_cast<app::Entity*>(trainingEnemy.get())));
            index=n;
            SeinCharacter::set_Position(p,home);SeinCharacter::set_FaceLeft(p,false);
            baselineCaption=std::format("{} TORCH    /    {}    /    {}",permanentCheck?"PERMANENT":"ORIGINAL",n==6?"Impact":aerial?"Air":"Ground",count==1?"Single":count==2?"Two swings":"Full combo");
            note("take "+baselineCaption);
            baselineMoves=baselineVfx=presses=captures=0;
            measuringTorch=true;
            jumped=twice=false;
            begin=now;step=4;return;
        }
        float t=now-begin;
        if(aerial && t>=.25f && !jumped){jumpUntil=now+.23f;jumped=true;}
        if(aerial && t>=.59f && !twice){jumpUntil=now+.2f;twice=true;note("double jump");}
        float swing=t-(aerial?.82f:.46f);
        // Wait for the prior native swing before sending another edge. Capturing a
        // frame can stall rendering long enough to lose fixed-interval presses.
        if(presses<count && swing>=0 && (!presses ||
           (baselineMoves==presses && baselineVfx==presses && now-effectTime>=.165f && now>attackUntil+.07f))){
            attackUntil=now+.09f;++presses;
            note(std::format("input {},ground {},height {:.2f}",presses,SeinCharacter::get_IsOnGround(p),SeinCharacter::get_Position(p).y-home.y));
        }
        if(captures<baselineVfx && now-effectTime>=(n==6?.24f:.17f)){
            shot(std::format("{}-{}-{}",permanentCheck?"Permanent":"Original",n,++captures));
        }
        if(swing<(count-1)*.39f+1.15f)return;
        measuringTorch=false;
        float loss=0;
        if(n==6 && trainingEnemy.get())loss=beforeHit-Moon::Vitals::get_Health(Moon::Entity::get_Vitals(reinterpret_cast<app::Entity*>(trainingEnemy.get())));
        note(std::format("result expected {},moves {},effects {},health lost {}",count,baselineMoves,baselineVfx,loss));
        if(baselineMoves!=count || baselineVfx!=count || captures!=count || (n==6 && loss<=0))baselineValid=false;
        if(++n==7){finish(baselineValid?"arsenal ready":"incomplete torch baseline");return;}
        step=3;due=now+.45f;
    }
    }
    IL2CPP_INTERCEPT(void,MeleeComboMoveTorch,EnterMove,app::MeleeComboMoveTorch* self){
        if(review::running && review::measuringTorch){
            ++review::baselineMoves;
            auto name=il2cpp::unity::get_object_name(self);
            review::note((review::permanentCheck?"permanent combo ":"original move ")+name);
            if(name.empty() || name.front()!='0'+review::baselineMoves)review::baselineValid=false;
            if(self->fields.IsGroundMove==(review::index>=3 && review::index<6))review::baselineValid=false;
        }
        if(using_permanent_torch())queuedTorchStrike=-1;
        next::MeleeComboMoveTorch::EnterMove(self);
    }
    IL2CPP_INTERCEPT(void,MeleeComboMoveTorch,SpawnEffects,app::MeleeComboMoveTorch* self){
        next::MeleeComboMoveTorch::SpawnEffects(self);
        if(using_permanent_torch()){
            color_component(Weapon::Torch,self->fields.m_currentTrail,"swing",.6f);
            if(review::running)review::note("permanent move "+il2cpp::unity::get_object_name(self));
        }
        if(review::running && review::measuringTorch){
            ++review::baselineVfx;
            review::effectTime=U::Time::get_time();
            review::note(std::format("torch effects {},trail {}",il2cpp::unity::get_object_name(self),self->fields.m_currentTrail!=nullptr));
        }
    }

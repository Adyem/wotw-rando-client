    app::Vector3 barrierOrigin{};
    float shieldLift=0,shieldPadding=0;
    app::Vector3 shield_center(app::SeinCharacter* p){
        auto at=app::classes::SeinCharacter::get_Position(p);
        at.y+=.14f;
        return at;
    }
    float contactAngle=0;
    void barrier_sound(app::SeinCharacter* p,BarrierCue cue){
        using namespace app::classes;
        if(!p || !p->fields.Spells)return;
        app::Event_1* sound=nullptr;
        if(cue==BarrierCue::Raise){
            auto* heal=SeinSpells::get_MeditateSpell(p->fields.Spells);
            if(heal && il2cpp::unity::is_valid(heal))sound=heal->fields.ChargingCompleteSoundEvent;
        }else{
            auto* star=SeinSpells::get_ChakramSpell(p->fields.Spells);
            if(star && il2cpp::unity::is_valid(star))
                sound=cue==BarrierCue::Break?star->fields.ThrowSoundEvent:star->fields.CatchSoundEvent;
        }
        auto* events=Moon::Wwise::Wwise::get_Events();
        auto* host=SeinCharacter::get_SoundHost(p);
        if(events && sound && host)
            Moon::Wwise::WwiseEventSystem::FireAndForget_1(events,sound,reinterpret_cast<app::ISoundHost*>(host));
        else if(review::running)review::note(std::format("unavailable barrier sound {}",int(cue)));
    }
    void barrier_contact(app::Damage* hit){
        auto pos=hit->fields.m_position;
        contactAngle=std::atan2(barrierOrigin.y-pos.y,pos.x-barrierOrigin.x);
        if(barrier.active() && barrier.age>=barrier.nextSound){
            barrier_sound(regen_player(),BarrierCue::Contact);
            barrier.nextSound=barrier.age+.16f;
        }
    }
    void release_barrier(app::SeinCharacter* p){
        auto at=barrierOrigin;
        if(barrier.kind==Affinity::Frost){
            for(float offset:{-1.6f,0.f,1.6f})
                emit_field(Weapon::Shield,Affinity::Frost,{at.x+offset,at.y,at.z});
            return;
        }
        if(barrier.kind!=Affinity::Wind && barrier.kind!=Affinity::Ember && barrier.kind!=Affinity::Umbral)return;
        // Finish the overlap query before dispatching damage callbacks.
        std::unordered_map<int,app::DamageReceiver*> targets;
        nearby_receivers(at,genesis::Barrier::radius,[&](auto* r,int id,auto){targets.try_emplace(id,r);});
        if(review::running && review::shieldCheck)review::note(std::format("shield targets {}",targets.size()));
        for(auto [_,r]:targets){
            if(!il2cpp::unity::is_valid(r))continue;
            auto* enemy=receiver_enemy(r);
            if(!enemy)continue;
            if(barrier.kind!=Affinity::Wind){
                effects.debuff(enemy,barrier.kind);
                if(review::running && review::shieldCheck)review::note(std::format("shield mark {:.2f}",effects.markFactor(enemy)));
                continue;
            }
            auto pos=enemy_center(r);
            auto pulse=Field::make(Weapon::Shield,Affinity::Wind,at.x,at.y,at.z);
            pulse.dx=pos.x<at.x?-145.f:145.f;pulse.dy=66.f;pulse.power=6;
            affect_target(pulse,r,p);
        }
    }
    void tick_barrier(app::GameController* game,float dt){
        using namespace app::classes;
        auto* p=regen_player();
        if(!p || !p->fields.PlayerSpells || !p->fields.Energy || !SeinCharacter::get_IsAlive(p)){
            barrier={};testBarrier=false;return;
        }
        auto* menu=Game::UI::get_Menu();
        bool gameplay=!open && !(menu && MenuScreenManager::IsVisible(menu,ScreenId::EquipmentWheel)) &&
            !GameController::get_InputLocked(game);
        int slot=forge.shieldButton;
        auto* input=gameplay && slot>=0 && has_wheel_shield() &&
            SpellInventory::GetBoundEquipmentType(p->fields.PlayerSpells,Slot(slot))==Gear::None?torch_button(slot):nullptr;
        const bool down=input && input->fields.IsPressed;
        const bool pressed=down && !input->fields.WasPressed;
        if(barrier.charging && !gameplay)return;
        const bool grounded=SeinCharacter::get_IsOnGround(p);
        const bool wasActive=barrier.active();
        auto* mp=p->fields.Energy;
        const float energy=SeinEnergy::get_Current(mp);
        const bool debug=gameplay && testBarrier;
        if(gameplay && (debug || pressed)){
            testBarrier=false;
            if(!SeinAbilityRestrictZone::IsInside_3(app::SeinAbilityRestrictZoneMask__Enum::Attack) &&
               barrier.start(arsenal.get(Weapon::Shield).element,debug?genesis::Barrier::cost:energy,grounded)){
                if(debug && barrier.charging)barrier.held=3;
            }
        }
        // Pay on activation so leaving the ground during a charge costs nothing.
        if(barrier.charging && !debug && energy<genesis::Barrier::cost)barrier={};
        if(barrier.active() || barrier.charging || barrier.ending){
            // The landing pose still has upright ears for the first grounded frames.
            if(grounded){
                shieldLift=std::max(0.f,shieldLift-4.5f*dt);
                shieldPadding=std::max(0.f,shieldPadding-.8f*dt);
            }else{
                float vy=SeinCharacter::get_PhysicsSpeed(p).y;
                shieldLift=.31f*std::clamp((4.f-vy)/10.f,0.f,1.f)-.07f*std::clamp(vy/12.f,0.f,1.f);
                shieldPadding=.095f;
            }
            barrierOrigin=shield_center(p);
        }else{
            shieldLift=shieldPadding=0;
        }
        if(barrier.tick(dt,down,grounded)){
            if(barrier.age<genesis::Barrier::duration)barrier_sound(p,BarrierCue::Break);
            release_barrier(p);
        }else if(!wasActive && barrier.active()){
            if(!debug)SeinEnergy::set_Current(mp,energy-genesis::Barrier::cost);
            barrier_sound(p,BarrierCue::Raise);
        }
    }

    // A soft translucent core, limb light and a broken second filament.
    // Each phase is generated once. A single cycle serves every palette.
    static constexpr int shellFrames=48;
    app::Texture* barrier_texture(int frame){
        static GCHandleId frames[shellFrames]{};
        auto& handle=frames[frame];
        if(handle){
            auto* old=reinterpret_cast<app::Texture*>(il2cpp::gchandle_target(handle));
            if(il2cpp::unity::is_valid(old))return old;
            il2cpp::gchandle_free(handle);
        }
        constexpr int n=160;
        const float phase=6.2831853f*frame/shellFrames;
        std::vector<unsigned char> data(n*n*4,255);
        for(int y=0;y<n;y++)for(int x=0;x<n;x++){
            float u=(x+.5f)*2/n-1,v=(y+.5f)*2/n-1,r=std::hypot(u,v),a=std::atan2(v,u);
            auto band=[](float d){return std::exp(-d*d);};
            if(r>1.f){data[4*(y*n+x)+3]=0;continue;}
            float flow=a+.066f*std::sin(3*a+phase)+.022f*std::cos(7*a-phase);
            float wave=.011f*std::sin(5*flow-phase)+.007f*std::cos(9*a+phase)+.003f*std::sin(23*a+7*r+2*phase);
            float d=r-.825f-wave;
            float light=.31f+.69f*band(1.8f*std::sin(1.5f*flow+.56f-phase*.5f));
            float mist=.5f+.5f*std::sin(7*flow-15*d+2*phase+1.6f*std::sin(4*a+11*d-phase));
            // Sphere normals make the silhouette denser than the center.
            float z=std::sqrt(std::max(0.f,1.f-(r*r)/(.825f*.825f)));
            float fresnel=(1-z)*(1-z);
            float spec=band((u+.37f+.045f*std::sin(phase))*4.2f)*band((v-.49f+.65f*d+.18f*u)*10.f);
            float reflection=band((d+.106f+.018f*std::sin(phase))*21)*band((u+.43f)*3.9f)*(v>0?1.f:0.f);
            float inside=std::clamp((.839f-r)*60.f,0.f,1.f);
            float front=band((v-.23f+.29f*u-.25f*z+.042f*std::sin(phase))*4.3f)*band((u+.32f)*1.6f);
            float back=band((v+.48f-.22f*u+.1f*z+.036f*std::cos(phase))*8.f)*band((u-.22f)*2.1f);
            float inner=inside*(.061f+.33f*fresnel+.13f*spec+.18f*reflection+.12f*front+.09f*back);
            inner+=.09f*band((d+.075f)*5.4f)*(.3f+mist);
            float rim=light*(.59f*band(d*64)+.21f*band(d*27)+.16f*band(d*9));
            float thread=.32f*band((d+.038f+.047f*std::sin(4*a+1+phase))*57)*mist;
            thread+=.24f*band((d+.088f+.08f*std::cos(3*flow-phase))*52)*band(2.2f*std::cos(2*flow));
            thread+=.15f*band((d-.04f-.033f*std::sin(6*a+phase))*56)*light*mist;
            data[4*(y*n+x)+3]=static_cast<unsigned char>(255*std::min(1.f,(inner+rim+thread)*std::clamp((1.f-r)*16.f,0.f,1.f)));
        }
        auto* tex=app::classes::types::Texture2D::create();
        U::Texture2D::ctor_4(tex,n,n,app::TextureFormat__Enum::RGBA32,false,false);
        U::Texture2D::LoadRawTextureData_1(tex,data.data(),int(data.size()));
        U::Texture2D::Apply_1(tex,false,true);
        handle=il2cpp::gchandle_new(tex);
        return reinterpret_cast<app::Texture*>(tex);
    }
    void draw_barrier(app::Camera* camera,float height){
        auto at=barrierOrigin;
        if(barrier.active() || barrier.charging)if(auto* p=regen_player())at=shield_center(p);
        at.y+=shieldLift;
        auto pos=U::Camera::WorldToScreenPoint_2(camera,at);
        if(pos.z<=0)return;
        at.x+=1;
        float unit=std::abs(U::Camera::WorldToScreenPoint_2(camera,at).x-pos.x);
        if(unit<1 || unit>height*.5f)return;
        float fade=barrier.fade/.38f;
        float t=barrier.age+barrier.held+(fade>0?.38f-barrier.fade:0.f);
        float release=fade>0?1-fade:0;
        bool pulse=barrier.kind==Affinity::Wind || barrier.kind==Affinity::Ember || barrier.kind==Affinity::Umbral;
        float shell=1.1f*(barrier.charging?.68f+barrier.charge()*.62f:1.13f+.17f*barrier.charge());
        float radius=unit*(shell+shieldPadding+.022f*std::sin(3.14f*t)+.012f*std::sin(6.28f*t+.6f)+
            release*(pulse?genesis::Barrier::radius-shell:.42f));
        float alpha=fade>0?fade*fade:barrier.charging?.45f+.45f*barrier.charge():
            .55f+.26f*barrier.left/std::max(1.f,barrier.capacity)+barrier.flash;
        auto tint=barrier.kind==Affinity::Original?Color{.89f,1.08f,1.27f,alpha}:weapon_color(barrier.kind,alpha);
        float x=pos.x,y=height-pos.y,size=radius/.84f;
        float cycle=std::fmod(t*.25f,1.f)*shellFrames;
        int frame=int(cycle);
        float blend=cycle-frame;
        auto shade=tint;
        // Offset the darkening from compositing two translucent frames.
        shade.a*=(1-blend)/(1-.38f*alpha*blend);
        U::GUI::set_color(shade);
        U::GUI::DrawTexture_1({x-size,y-size,size*2,size*2},barrier_texture(frame));
        shade.a=tint.a*blend;
        U::GUI::set_color(shade);
        U::GUI::DrawTexture_1({x-size,y-size,size*2,size*2},barrier_texture((frame+1)%shellFrames));
        // A broad glancing highlight travels over the near side of the sphere.
        float angle=-2.19f+.16f*std::sin(t*1.57f);
        auto sheen=Color{.72f+.28f*tint.r,.8f+.2f*tint.g,.9f+.1f*tint.b,1};
        for(int i=-7;i<=7;i++){
            float a=angle+i*.036f;
            float d=radius*(.785f+.018f*std::sin(2*t));
            glow(x+std::cos(a)*d,y+std::sin(a)*d,unit*.16f,unit*.13f,sheen,alpha*(.22f-.029f*std::abs(i)));
        }
        if(barrier.left<barrier.capacity && barrier.flash>0){
            float life=barrier.flash/.16f;
            for(int i=-5;i<=5;i++){
                float a=contactAngle+i*(.025f+.1f*(1-life));
                float d=radius*(1+.12f*(1-life));
                glow(x+std::cos(a)*d,y+std::sin(a)*d,unit*.4f,unit*.4f,tint,life*(.7f-.09f*std::abs(i)));
            }
        }
        // Smaller cool reflection on the lower lip, opposite the key light.
        for(int i=-8;i<=8;i++){
            float a=angle+3.1f+i*.042f;
            float d=radius*(.86f+.026f*std::sin(t*1.57f+i*.1f));
            glow(x+std::cos(a)*d,y+std::sin(a)*d,unit*.23f,unit*.19f,sheen,alpha*(.1f-.011f*std::abs(i)));
        }
        // Thin moving wakes pool into three bright points along the shell.
        auto core=Color{.54f+.46f*tint.r,.58f+.42f*tint.g,.63f+.37f*tint.b,1};
        for(int i=0;i<3;i++){
            float head=2.0944f*i+.48f*t+.36f*std::sin(1.6f*t+i*3.f);
            float intensity=alpha*(.65f+.27f*std::sin(2*t+i*4.f));
            for(int j=0;j<11;j++){
                float f=j*.1f,a=head-f*.67f;
                float d=radius*(.984f+.032f*std::sin(a*5+t)+.083f*f*std::sin(a*4-t)+.18f*release);
                float px=x+std::cos(a)*d,py=y+std::sin(a)*d;
                float s=unit*(.36f-.26f*f);
                glow(px,py,s,s,tint,intensity*(.28f-.2f*f));
                if(j==0){
                    glow(px,py,unit*.85f,unit*.68f,tint,.22f*intensity);
                    glow(px,py,unit*.11f,unit*.09f,core,intensity);
                }
            }
        }
        // Dust rises in short staggered paths, then scatters on release.
        for(int i=0;i<15;i++){
            float f=std::fmod(i*.618034f+t*(.45f+.08f*(i%4)),1.f);
            float a=i*2.4f+.19f*std::sin(t+i);
            float d=radius*(.83f+.24f*f+.23f*release);
            float s=unit*(.044f+.022f*(i%3));
            glow(x+std::cos(a)*d,y+std::sin(a)*d-unit*.27f*f,s,s*1.35f,core,alpha*.85f*std::sin(3.14159f*f));
        }
        U::GUI::set_color(white);
    }

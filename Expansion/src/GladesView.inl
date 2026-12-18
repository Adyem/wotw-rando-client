    void draw_keeper(app::Camera* camera,float width,float height){
        if(!frostTrial.active() || !frostKeeper.started || book())return;
        auto project=[&](app::Vector3 at){return U::Camera::WorldToScreenPoint_2(camera,at);};
        auto spot=project(trialHome);
        auto edge=trialHome;edge.x+=1;
        float unit=std::abs(project(edge).x-spot.x);
        if(spot.z<=0 || unit<1 || unit>height*.5f)return;
        constexpr Color ice{.35f,.86f,1,1};
        auto keeper=project(frostKeeper.anchor);
        float y=height-keeper.y-unit;
        float t=frostTrial.elapsed;
        glow(keeper.x,y,unit*4,unit*4,ice,.36f);
        for(int i=0;i<9;i++){
            float a=i*.69813f+t*.65f;
            float x=keeper.x+unit*1.42f*std::cos(a);
            float sy=y+unit*1.48f*std::sin(a);
            glow(x,sy,.43f*unit,.94f*unit,ice,.72f);
            glow(x,sy,.1f*unit,.38f*unit,white,.93f);
        }
        for(const auto& hazard:frostTrial.ice){
            if(hazard.delay<=0)continue;
            auto at=trialHome;at.x+=hazard.x;at.y-=.45f;
            auto center=project(at);
            float x=center.x,base=height-center.y;
            float rise=1-std::min(1.f,hazard.delay/1.3f);
            glow(x,base,unit*3.5f,.54f*unit,ice,.75f);
            for(int j=-1;j<=1;++j){
                float h=unit*(.34f+rise*(j?1.12f:2.1f));
                float sx=x+j*unit*.65f;
                glow(sx,base-h*.45f,.85f*unit,h*1.6f,ice,.7f);
                glow(sx,base-h*.45f,unit*.22f,h,white,.92f);
                glow(sx,base-h,.21f*unit,.21f*unit,white,.9f);
            }
        }
    }

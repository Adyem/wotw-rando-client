    void draw_fields(app::Camera* camera,float height){
        for(const auto& f:fields){
            auto pos=U::Camera::WorldToScreenPoint_2(camera,{f.x,f.y,f.z});
            if(pos.z<=0)continue;
            float x=pos.x,y=height-pos.y;
            float unit=std::abs(U::Camera::WorldToScreenPoint_2(camera,{f.x+1,f.y,f.z}).x-x);
            if(unit<1 || unit>height*.5f)continue;
            Color tint=weapon_color(f.kind,1);
            if(f.kind==Affinity::Wind){
                float a=std::clamp(1-(f.age-f.delay)/.12f,0.f,1.f);
                float dx=f.dx/23,dy=-f.dy/23;
                for(int i=-12;i<=12;i++){
                    float t=i/12.f,v=(.68f+.16f*std::sin(f.age*14))*unit*t,d=-unit*t*t*.54f;
                    float px=x+dx*d-dy*v,py=y+dy*d+dx*v;
                    glow(px,py,unit*.48f,unit*.46f,tint,.24f*a*(1-t*t));
                    glow(px,py,unit*.15f,unit*.14f,{.6f,1,.89f,1},a*(1-t*t));
                    glow(px-dx*unit*.33f,py-dy*unit*.33f,unit*.32f,unit*.21f,tint,.24f*a*(1-t*t));
                }
            }else if(!f.spent){
                float size=unit*genesis::crystalBase(f.radius);
                if(f.floating)y+=size*.08f*std::sin(f.age*4.f);
                else y-=unit*f.surfaceOffset+size*.12f;
                float rise=std::clamp(f.age/.22f,0.f,1.f);
                float charge=std::clamp(1-(f.delay-f.age)/.28f,0.f,1.f);
                glow(x,y,size*2.7f,size*1.9f,tint,(.36f+.38f*charge)*rise);
                for(int j=0;j<3;++j){
                    float h=size*(j==0?.79f:j==1?1.27f:.55f)*std::clamp(rise*1.4f-.18f*j,0.f,1.f);
                    float lean=j==0?-.29f:j==1?.17f:.55f;
                    for(int i=0;i<18;i++){
                        float t=i/17.f,w=h*(.04f+.46f*std::min(.82f+t,1.48f*(1-t)));
                        float px=x+(j-1)*size*.23f+t*h*lean,py=y+size*.12f-t*h;
                        if(f.floating){
                            // A complete, double-ended shard with different facets on each face.
                            float axis=2*t-1;
                            float length=h*.86f;
                            px=x+(j-1)*size*.24f+axis*length*lean;
                            py=y-axis*length+(j==1?0:size*.10f);
                            w=length*(.025f+.53f*std::pow(1.f-std::abs(axis),.76f));
                        }
                        glow(px,py,w*1.65f,h*.23f,tint,.76f);
                        glow(px-w*.22f,py,w*.46f,h*.18f,{.69f,.96f,1,1},.74f);
                        glow(px+w*.21f,py,w*.42f,h*.16f,{.12f,.46f,.92f,1},.52f);
                    }
                }
                glow(x,y-(f.floating?0:size*.43f),size*1.8f,size*2.4f,{.77f,1,1,1},charge*.82f);
            }else if(f.kind==Affinity::Frost){
                float t=std::clamp((f.age-f.delay)/.54f,0.f,1.f);
                float r=unit*f.radius,fade=1-t;
                glow(x,y,r*1.65f,r*1.45f,tint,.73f*fade*fade);
                glow(x,y,r*.76f,r*.76f,{.8f,1,1,1},fade*fade);
                for(int i=0;i<19;++i){
                    float a=2.39996f*i,dx=std::cos(a),dy=std::sin(a);
                    float d=r*(.45f+.55f*std::abs(std::cos(i*4.32f)))*(1-fade*fade);
                    for(int j=0;j<6;++j){
                        float u=j*.2f,p=d*(1-.32f*u);
                        float px=x+dx*p,py=y+dy*p+r*(.29f*t*t-.18f*t);
                        float w=unit*(.25f-.15f*u);
                        glow(px,py,w*1.7f,w*1.7f,tint,fade*.65f);
                        glow(px,py,w,w,{.73f,1,1,1},fade*(1-.8f*u));
                    }
                }
            }else{
                float t=std::clamp((f.age-f.delay)/.42f,0.f,1.f);
                float r=unit*f.radius*(1-(1-t)*(1-t));
                glow(x,y,r*2,r*2,tint,.42f*(1-t));
                for(int i=0;i<32;++i){
                    float angle=i*2.39996f,d=r*(.74f+.08f*(i%4));
                    glow(x+std::cos(angle)*d,y+std::sin(angle)*d,unit*.25f,unit*.39f,tint,(1-t)*.83f);
                }
            }
        }
    }

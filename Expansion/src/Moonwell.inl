    // One cached texture per session. A missing painting leaves a readable dark backdrop.
    app::Texture* moonwell_texture(){
        static GCHandleId handle{};
        static bool failed=false;
        if(failed)return nullptr;
        if(handle){
            auto* old=reinterpret_cast<app::Texture*>(il2cpp::gchandle_target(handle));
            if(old && il2cpp::unity::is_valid(old))return old;
            il2cpp::gchandle_free(handle);handle=0;
        }
        failed=true;
        std::ifstream in(modloader::base_path()/"Moonwell.png",std::ios::binary|std::ios::ate);
        auto n=in.tellg();
        if(n<=0 || n>16000000)return nullptr;
        in.seekg(0);
        auto* bytes=il2cpp::array_new<app::Byte__Array>(app::classes::types::Byte::get_class(),int(n));
        if(!bytes || !in.read(reinterpret_cast<char*>(bytes->vector),n))return nullptr;
        auto* tex=app::classes::types::Texture2D::create();
        U::Texture2D::ctor_4(tex,2,2,app::TextureFormat__Enum::RGBA32,false,false);
        if(!U::ImageConversion::LoadImage_1(tex,bytes,true))return nullptr;
        handle=il2cpp::gchandle_new(tex);
        failed=false;
        if(review::running){
            auto* fonts=U::Resources::FindObjectsOfTypeAll_1(il2cpp::get_runtime_type(app::classes::types::Font::get_class()));
            if(fonts)for(size_t i=0;i<fonts->max_length;i++)
                if(auto* f=fonts->vector[i])modloader::info("Genesis","Menu font "+il2cpp::unity::get_object_name(f));
        }
        return reinterpret_cast<app::Texture*>(tex);
    }
    void moonwell(float width,float height,float scale,bool dense=false){
        float w=width/scale,h=height/scale,x=515-w/2,y=340-h/2;
        if(auto* art=moonwell_texture()){
            float aw=std::max(w,h*1672/941),ah=aw*941/1672;
            U::GUI::set_color({1,1,1,1});
            U::GUI::DrawTexture_1({515-aw/2,340-ah/2,aw,ah},art);
            rect(x,y,w,h,{.005f,.017f,.056f,dense?.52f:.22f});
            glow(515,344,1950,1420,{.001f,.01f,.041f,1},.82f);
            glow(860,345,660,1250,{.001f,.01f,.05f,1},.63f);
        }else rect(x,y,w,h,{.01f,.04f,.09f,1});
        float t=U::Time::get_unscaledTime();
        for(int i=1;i<=38;i++){
            float a=.5f+.45f*std::sin(i*13.7f+t*(.4f+.05f*(i%9)));
            float px=x+w*std::fmod(i*.618034f,1.f)+std::sin(t*.42f+i)*12;
            float py=y+h*std::fmod(i*.41421f,1.f)+std::sin(t*.26f+i)*20;
            if(px>65 && px<960 && py>110 && py<560)continue;
            Color tint=i%3?Color{.34f,.93f,1,1}:Color{1,.75f,.28f,1};
            glow(px,py,22,22,tint,a*.36f);glow(px,py,5,5,tint,a);
        }
    }
    void filament(float x,float y,float width,Color tint){
        glow(x+width/2,y,width*1.35f,3.8f,tint,.86f);
        glow(x+width/2,y,width*.78f,15,tint,.16f);
    }
    void leaf(float x,float y,Color tint,float r=1){
        glow(x,y,54*r,54*r,tint,.48f);
        glow(x,y,9*r,32*r,tint,.93f);
        glow(x,y,27*r,7*r,tint,.95f);
        glow(x,y,8*r,13*r,{1,1,1,1},1);
        for(int sign:{-1,1}){
            glow(x+sign*8*r,y-4*r,8*r,5*r,tint,.8f);
            glow(x+sign*11*r,y-7*r,5*r,5*r,tint,.8f);
        }
    }
    void selection(float x,float y,float w,float h){
        constexpr Color blue{.21f,.85f,1,1},ice{.71f,1,1,1};
        float pulse=.5f+.5f*std::sin(2.6f*U::Time::get_unscaledTime());
        glow(x+w*.39f,y+h*.5f,w*1.4f,h*1.65f,{.02f,.43f,.66f,1},.75f);
        filament(x-10,y+h-2,w*.93f,blue);
        leaf(x-4,y+h*.5f,ice,.87f+.15f*pulse);
    }

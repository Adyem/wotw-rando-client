    // Original line glyphs, rasterized once per session. Grid coordinates run from 0 to 9.
    app::Texture* wheel_glyph(int id){
        static GCHandleId cache[Wheel::skills+1]{};
        // The permanent Torch is the thirteenth skill on a twelve-slot wheel.
        if(id>=0 && id!=Wheel::shield && id<std::ssize(wheelSkills)){
            using namespace app::classes;
            static app::Texture* icons[std::size(wheelSkills)]{};
            if(il2cpp::unity::is_valid(icons[id]))return icons[id];
            auto* settings=types::SpellSettings::get_class()->static_fields->Instance;
            auto item=wheelSkills[id].item;
            if(settings && settings->fields.Icons){
                auto* data=il2cpp::invoke<app::SpellIconsCollection_Icons__Boxed>(settings->fields.Icons,"GetValue",&item);
                if(data && data->fields.InventoryIcon && data->fields.InventoryIcon!=settings->fields.Icons->fields._.Missing.InventoryIcon){
                    if(id==Wheel::torch && review::running)review::note("native Torch inventory icon loaded");
                    return icons[id]=reinterpret_cast<app::Texture*>(data->fields.InventoryIcon);
                }
            }
        }
        auto& handle=cache[id];
        if(handle){
            auto* old=reinterpret_cast<app::Texture*>(il2cpp::gchandle_target(handle));
            if(old && il2cpp::unity::is_valid(old))return old;
            il2cpp::gchandle_free(handle);
        }
        constexpr const char* paths[]={
            "18365581734636 253647 365483", "116283774811 264683 645583", "1844457180465418 2637",
            "27363654 21607182734421 533618", "51438267567538164351 263745", "40132265275788481613 405231",
            "42465455 244564 127287483812 4536", "18726181354618 3556 2748", "1824233641506384785818 475468",
            "415263544536253241 4042 4749 0424 6484 1167 7117", "461434506486685747 4554 2738596776",
            "4841 154175 274467 384658", "35495535 2565 35242233415053626455 4543", "49171440848749 4725456547", ""};
        const int n=112;
        std::array<unsigned char,n*n*4> data{};
        for(int y=0;y<n;y++)for(int x=0;x<n;x++){
            float u=(x+.5f)*10/n-.5f,v=9.5f-(y+.5f)*10/n;
            float d=100;
            if(id==Wheel::shield){
                // Tapered petals form a shield around a four-point glint.
                float h=std::abs(u-4.5f),q=v-.15f;
                float t=std::clamp((q-1.42f)/7.18f,0.f,1.f);
                float edge=3.68f*std::sqrt(std::max(0.f,1-t*t))*(1-.18f*t);
                float side=std::abs(h-edge)*std::max(.38f,1-t*t);
                float crown=std::abs(q-.18f-1.32f*std::sin(.426f*h));
                float a=std::max(crown,h-3.68f);
                float b=std::max({side,1.42f-q,q-8.6f});
                float star=std::sqrt(h/1.76f)+std::sqrt(std::abs(q-3.97f)/2.58f);
                float arc=std::max({std::abs(h-edge+.94f),2.2f-q,q-6.37f});
                d=std::min({a-.04f,b,(star-1.f)*1.6f,arc+.12f});
            }else if(id==Wheel::skills)d=std::abs(std::hypot(u-4.5f,v-4.5f)-4.62f);
            else for(auto p=paths[id];*p;){
                if(*p==' '){++p;continue;}
                float a=p[0]-'0',b=p[1]-'0';p+=2;
                if(!*p || *p==' ')continue;
                float dx=p[0]-'0'-a,dy=p[1]-'0'-b;
                float t=std::clamp(((u-a)*dx+(v-b)*dy)/std::max(.01f,dx*dx+dy*dy),0.f,1.f);
                d=std::min(d,std::hypot(u-a-t*dx,v-b-t*dy));
            }
            int i=4*(y*n+x);data[i]=data[i+1]=data[i+2]=255;
            float opacity=std::clamp(((id==Wheel::skills?.19f:.34f)-d)*7.f,0.f,1.f);
            if(id==Wheel::shield){
                float distance=std::max(0.f,d-.20f);
                opacity=std::max(opacity*(.78f+.22f*std::sin(v*.34f)),.47f*std::exp(-distance*distance*4));
            }
            data[i+3]=static_cast<unsigned char>(255*opacity);
        }
        auto* tex=app::classes::types::Texture2D::create();
        U::Texture2D::ctor_4(tex,n,n,app::TextureFormat__Enum::RGBA32,false,false);
        U::Texture2D::LoadRawTextureData_1(tex,data.data(),int(data.size()));
        U::Texture2D::Apply_1(tex,false,true);handle=il2cpp::gchandle_new(tex);
        return reinterpret_cast<app::Texture*>(tex);
    }
